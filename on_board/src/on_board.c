#include <stdio.h>
#include "pico/stdlib.h"
#include "pico/cyw43_arch.h"
#include "network/network.h"
#include "core/state.h"
#include "wlan_config.h"
#include "core/state.h"
#include "sensors/ultrasonic.h"
#include "sensors/temperature.h"

#define SERVER_PORT 80


int main()
{
    stdio_init_all();
    state_init();
    ultrasonic_init(14, 15);
    temperature_init(16);

    if (!network_init(WIFI_SSID, WIFI_PASS)) return -1;
    if (!network_server_start(SERVER_PORT)) return -1;

    while (true) {
        // Platzhalter: spaeter Sensor lesen und Regler ausfuehren
        cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, 1);
        sleep_ms(50);
        cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, 0);
    }
}
