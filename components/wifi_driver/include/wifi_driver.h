#ifndef _WIFI_DRIVER_H
#define _WIFI_DRIVER_H

#include <stdint.h>
#include <stdbool.h>
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
typedef struct {
    char ssid[32];
    char password[64];
    // char ip[16];
    // char gw[16];
    // char netmask[16];
} wifi_info_config_t;

extern char sta_ip[16];
extern bool sta_connected;
extern bool ap_active;
extern SemaphoreHandle_t wifiStaConnectedHandle;
#ifdef __cplusplus
extern "C" {
#endif
    void wifi_init(void);
    void wifi_config_ap(void);
    void wifi_config_sta(wifi_info_config_t *config);
    bool wifi_has_saved_config(void);
    void wifi_save_config(wifi_info_config_t *config);
    void wifi_load_config(wifi_info_config_t *config);
    void wifi_clear_config(void);
    void wifi_close_ap(void);

#ifdef _cplusplus
}
#endif

#endif
