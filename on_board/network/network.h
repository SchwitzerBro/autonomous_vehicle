#ifndef NETWORK_H
#define NETWORK_H

#include <stdbool.h>
#include <stdint.h>

// Initialisiert den WLAN-Chip und verbindet sich mit dem WLAN.
bool network_init(const char *ssid, const char *password);

// Startet den TCP-Server auf dem angegebenen Port.
bool network_server_start(uint16_t port);

#endif