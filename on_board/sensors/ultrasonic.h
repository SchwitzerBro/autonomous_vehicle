#ifndef ULTRASONIC_H
#define ULTRASONIC_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    bool ready; // mindestens eine Entscheidung (Vordermann ja/nein) liegt vor
    bool lead_present; // gefiltert: Vordermann im Messbereich
    bool sensor_fault; // länger eine Messung mehr
    uint16_t dist_mm; // gefiltert, nur gültig bei lead_present
} ultrasonic_result_t;

void ultrasonic_set_temperature(float celsius);

void ultrasonic_init(uint32_t trig_pin, uint32_t echo_pin);

ultrasonic_result_t ultrasonic_update();

#endif