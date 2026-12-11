#include <stdio.h>
#include "pico/stdlib.h"
#include "core/state.h"
#include "sensors/ultrasonic.h"

int main() {
    stdio_init_all();

    absolute_time_t ende = make_timeout_time_ms(10000);
    while (!stdio_usb_connected() && !time_reached(ende)) {
        sleep_ms(100);                       // auf das Terminal warten
    }

    state_init();                            // wird von ultrasonic.c (Sperre) gebraucht
    ultrasonic_init(14, 15);                 // Trig = GP14, Echo = GP15
    printf("Test gestartet\n");

    absolute_time_t naechster = get_absolute_time();
    while (true) {
        ultrasonic_result_t u = ultrasonic_update();
        printf("ready=%d  lead=%d  fault=%d  d=%u mm\n",
               u.ready, u.lead_present, u.sensor_fault, u.dist_mm);

        naechster = delayed_by_ms(naechster, 100);
        sleep_until(naechster);
    }
}