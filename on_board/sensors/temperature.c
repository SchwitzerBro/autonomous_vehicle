#include "sensors/temperature.h"

#include "pico/stdlib.h"
#include "onewire_library.h"
#include "ow_rom.h"
#include "ds18b20.h"

#define CONVERT_MS   800      // 12 Bit: max. 750 ms
#define PERIOD_MS    2000     // Temperatur aendert sich langsam
#define T_MIN_C      (-20.0f)
#define T_MAX_C      (60.0f)
#define RAW_POWER_ON 1360     // 85 Grad: Startwert des Sensors, keine echte Messung

static OW ow;
static bool s_ready = false;
static bool s_converting = false;
static bool s_valid = false;
static float s_temp_c = 20.0f;
static absolute_time_t s_next;

static uint8_t crc8(const uint8_t *data, int len) {
    uint8_t crc = 0;
    while (len--) {
        uint8_t b = *data++;
        for (int i = 0; i < 8; i++) {
            uint8_t mix = (crc ^ b) & 0x01;
            crc >>= 1;
            if (mix) crc ^= 0x8C;
            b >>= 1;
        }
    }
    return crc;
}

static bool start_conversion(void) {
    if (!ow_reset(&ow)) return false;          // kein Sensor antwortet
    ow_send(&ow, OW_SKIP_ROM);                 // nur bei genau 1 Sensor am Bus
    ow_send(&ow, DS18B20_CONVERT_T);
    return true;
}

static bool read_result(float *out_c) {
    if (!ow_reset(&ow)) return false;
    ow_send(&ow, OW_SKIP_ROM);
    ow_send(&ow, DS18B20_READ_SCRATCHPAD);

    uint8_t sp[9];
    for (int i = 0; i < 9; i++) sp[i] = ow_read(&ow);

    if (crc8(sp, 8) != sp[8]) return false;    // Uebertragungsfehler
    if ((sp[4] & 0x9F) != 0x1F) return false;   // Konfigurationsbyte eines echten DS18B20

    int16_t raw = (int16_t)((sp[1] << 8) | sp[0]);
    if (raw == RAW_POWER_ON) return false;     // Umwandlung noch nicht fertig

    float c = raw / 16.0f;                     // 12 Bit: 1/16 Grad pro Schritt
    if (c < T_MIN_C || c > T_MAX_C) return false;

    *out_c = c;
    return true;
}

bool temperature_init(uint32_t pin) {
    if (!pio_can_add_program(pio0, &onewire_program)) return false;
    uint offset = pio_add_program(pio0, &onewire_program);
    if (!ow_init(&ow, pio0, offset, pin)) return false;

    s_ready = true;
    s_next = get_absolute_time();              // sofort erste Messung starten
    return true;
}

void temperature_update(void) {
    if (!s_ready || !time_reached(s_next)) return;

    if (!s_converting) {
        if (start_conversion()) {
            s_converting = true;
            s_next = make_timeout_time_ms(CONVERT_MS);
        } else {
            s_valid = false;
            s_next = make_timeout_time_ms(PERIOD_MS);
        }
    } else {
        float c;
        if (read_result(&c)) {
            s_temp_c = c;
            s_valid = true;
        } else {
            s_valid = false;                   // alten Wert behalten
        }
        s_converting = false;
        s_next = make_timeout_time_ms(PERIOD_MS);
    }
}

float temperature_get_c(void)     { return s_temp_c; }
bool  temperature_is_valid(void)  { return s_valid; }