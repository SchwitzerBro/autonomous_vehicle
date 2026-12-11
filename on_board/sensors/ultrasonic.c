#include "sensors/ultrasonic.h"

#include "pico/stdlib.h"
#include "hardware/gpio.h"
#include "core/state.h"

#define PERIOD_MS         60        // Abstand zwischen zwei Messungen (HC-SR04: >= 60 ms)
#define TRIGGER_US        10
#define MIN_DT_US         100       // darunter: Stoerimpuls
#define MAX_DT_US         23200     // ca. 4 m, darueber: nichts im Messbereich
#define FAULT_TIMEOUT_US  500000    // so lange ohne Messung = Sensorfehler
#define LOST_AFTER        3         // Fehlmessungen in Folge bis "kein Vordermann"

static uint32_t s_trig, s_echo;
static repeating_timer_t s_timer;

// Vom Interrupt geschrieben
static volatile bool     s_armed;       // steigende Flanke gesehen
static volatile uint32_t s_t_rise_us;
static volatile uint32_t s_dt_us;
static volatile bool     s_new;

// Nur von ultrasonic_update() benutzt
static uint16_t s_hist[3];
static uint8_t  s_n;                    // Anzahl gueltiger Werte in s_hist
static uint8_t  s_lost = 0;
static uint32_t s_last_sample_us;
static ultrasonic_result_t s_res;

static float s_v_sound = 343.0f; // m/s, wird per Temperatur angepasst

void ultrasonic_set_temperature(float celsius) {
    s_v_sound = 331.3f + 0.606f * celsius;
}

static void echo_irq(uint gpio, uint32_t events) {
    uint32_t now = time_us_32();
    if (events & GPIO_IRQ_EDGE_RISE) {
        s_t_rise_us = now;
        s_armed = true;
    }
    if ((events & GPIO_IRQ_EDGE_FALL) && s_armed) {
        s_armed = false;
        s_dt_us = now - s_t_rise_us;     // unsigned: Ueberlauf von time_us_32 ist unkritisch
        s_new = true;
    }
}


static bool trigger_cb(repeating_timer_t *t) {
    gpio_put(s_trig, 1);
    busy_wait_us_32(TRIGGER_US);
    gpio_put(s_trig, 0);
    return true;                          // weiter wiederholen
}

void ultrasonic_init(uint32_t trig_pin, uint32_t echo_pin) {
    s_trig = trig_pin;
    s_echo = echo_pin;

    gpio_init(s_trig);
    gpio_set_dir(s_trig, GPIO_OUT);
    gpio_put(s_trig, 0);

    gpio_init(s_echo);
    gpio_set_dir(s_echo, GPIO_IN);
    gpio_pull_down(s_echo);

    s_last_sample_us = time_us_32();
    s_res = (ultrasonic_result_t){0};

    gpio_set_irq_enabled_with_callback(s_echo,
        GPIO_IRQ_EDGE_RISE | GPIO_IRQ_EDGE_FALL, true, &echo_irq);

    add_repeating_timer_ms(-PERIOD_MS, trigger_cb, NULL, &s_timer);   // negativ: fester Takt
}

static uint16_t median3(uint16_t a, uint16_t b, uint16_t c) {
    if (a > b) { uint16_t t = a; a = b; b = t; }   // a <= b
    if (b > c) b = c;                              // b = min(b, c)
    return a > b ? a : b;                          // max(a, min(b, c))
}

ultrasonic_result_t ultrasonic_update(void) {
    if (s_new) {
        s_new = false;                    // erst loeschen, dann lesen
        uint32_t dt = s_dt_us;
        s_last_sample_us = time_us_32();

        if (dt >= MIN_DT_US && dt <= MAX_DT_US) {
            uint16_t mm = (uint16_t)(dt * s_v_sound / 2000.0f);

            s_hist[0] = s_hist[1];
            s_hist[1] = s_hist[2];
            s_hist[2] = mm;
            if (s_n < 3) s_n++;

            s_lost = 0;
            s_res.dist_mm = (s_n >= 3) ? median3(s_hist[0], s_hist[1], s_hist[2]) : mm;
            s_res.lead_present = true;
            s_res.ready = true;
            state_set_distance(s_res.dist_mm);
        } else if (dt > MAX_DT_US) {
            // Echo-Impuls zu lang: nichts im Messbereich
            if (s_lost < LOST_AFTER) s_lost++;
            if (s_lost >= LOST_AFTER) {
                s_res.lead_present = false;
                s_res.ready = true;
                s_n = 0;
            }
        }
        // dt < MIN_DT_US: Stoerimpuls, wird ignoriert
    }

    s_res.sensor_fault = (uint32_t)(time_us_32() - s_last_sample_us) > FAULT_TIMEOUT_US;
    return s_res;
    
}