#include "network/network.h"

#include <stdio.h>
#include <string.h>
#include "pico/stdlib.h"
#include "pico/cyw43_arch.h"
#include "lwip/tcp.h"
#include "lwip/netif.h"
#include "lwip/ip4_addr.h"
#include "core/state.h"

static err_t on_recv(void *arg, struct tcp_pcb *pcb, struct pbuf *p, err_t err) {
    if (p == NULL) {
        tcp_close(pcb);
        return ERR_OK;
    }

    char req[64] = {0};
    pbuf_copy_partial(p, req, sizeof(req) - 1, 0);
    tcp_recved(pcb, p->tot_len);
    pbuf_free(p);

    char json[128];

    const char *body = "unbekannter Befehl";
    const char *cmd = cmd_name(cmd_take());
    if (strncmp(req, "GET /start", 10) == 0) {
        cmd_post(CMD_START);
        body = "gestartet";
    } else if (strncmp(req, "GET /stop", 9) == 0) {
        cmd_post(CMD_STOP);
        body = "gestoppt";
    } else if (strncmp(req, "GET /status", 11) == 0) {
        struct distance d = state_get_distance();
        struct speed v = state_get_speed();

        snprintf(json, sizeof(json),
            "{\"state\":\"%s\",\"run\":%d,\"distance_mm\":%ld,\"speed_mm_s\":%ld, \"age_ms\":%ld}",
            state_name(g_state), cmd, (unsigned)d.distance_mm, (long)v.speed_mm_s, (long)d.timestamp);
        body = json;
    }

    char resp[192];
    int n = snprintf(resp, sizeof(resp),
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: text/plain\r\n"
        "Content-Length: %d\r\n"
        "Connection: close\r\n\r\n%s",
        (int)strlen(body), body);

    tcp_write(pcb, resp, n, TCP_WRITE_FLAG_COPY);
    tcp_output(pcb);
    tcp_close(pcb);
    return ERR_OK;
}

static err_t on_accept(void *arg, struct tcp_pcb *newpcb, err_t err) {
    if (err != ERR_OK || newpcb == NULL) {
        return ERR_VAL;
    }
    tcp_recv(newpcb, on_recv);
    return ERR_OK;
}

bool network_init(const char *ssid, const char *password) {
    if (cyw43_arch_init()) {
        printf("CYW43 Init fehlgeschlagen\n");
        return false;
    }
    cyw43_arch_enable_sta_mode();

    printf("Verbinde mit %s ...\n", ssid);
    if (cyw43_arch_wifi_connect_timeout_ms(ssid, password,
                                           CYW43_AUTH_WPA2_AES_PSK, 30000)) {
        printf("WLAN-Verbindung fehlgeschlagen\n");
        return false;
    }
    printf("Verbunden. IP: %s\n", ip4addr_ntoa(netif_ip4_addr(netif_list)));
    return true;
}

bool network_server_start(uint16_t port) {
    bool ok = false;

    cyw43_arch_lwip_begin();
    struct tcp_pcb *pcb = tcp_new_ip_type(IPADDR_TYPE_ANY);
    if (pcb && tcp_bind(pcb, NULL, port) == ERR_OK) {
        pcb = tcp_listen_with_backlog(pcb, 2);
        if (pcb) {
            tcp_accept(pcb, on_accept);
            ok = true;
        }
    }
    cyw43_arch_lwip_end();

    if (ok) {
        printf("Server laeuft auf Port %u\n", port);
    } else {
        printf("Server konnte nicht gestartet werden\n");
    }
    return ok;
}