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
    void wifi_init(void);       //初始化
    void wifi_config_ap(void);  //设置ap模式
    void wifi_config_sta(wifi_info_config_t *config);   //设置sta模式
    bool wifi_has_saved_config(void);                   //查看是否有保存的配置
    void wifi_save_config(wifi_info_config_t *config);  //保存wifi配置
    void wifi_load_config(wifi_info_config_t *config);  //加载配置
    void wifi_clear_config(void);                       //清除配置
    void wifi_close_ap(void);                           //关闭ap模式

#ifdef _cplusplus
}
#endif

#endif
