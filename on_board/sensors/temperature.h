#ifndef TEMPERATURE_H
#define TEMPERATURE_H

#include <stdbool.h>
#include <stdint.h>

bool temperature_init(uint32_t pin);

// Regelmaessig aus der Hauptschleife aufrufen, blockiert nur ca. 3 ms
void temperature_update(void);

// Letzter gueltiger Wert, vor der ersten Messung 20.0
float temperature_get_c(void);
bool temperature_is_valid(void);

#endif