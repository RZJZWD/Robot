#include <stdio.h>
#include <string.h>
#include "wifi_driver.h"

#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_check.h"
#include "esp_netif.h"
#include "lwip/ip_addr.h"
#include "nvs_flash.h"
#include "nvs.h"

//wifi事件组位
#define WIFI_CONNECTED_BIT BIT0
#define WIFI_FAIL_BIT      BIT1
#define EXAMPLE_ESP_MAXIMUM_RETRY 5

//AP模式信息
#define EXAMPLE_ESP_WIFI_AP_SSID            "ESP_WIFI_AP"
#define EXAMPLE_ESP_WIFI_AP_PASSWD          "12345678"
#define EXAMPLE_ESP_WIFI_CHANNEL            6
#define EXAMPLE_MAX_STA_CONN                4

//nvs保存wifi配置
static const char *NVS_NAMESPACE = "wifi_config";
static const char *NVS_KEY = "sta_config";

//连接模式信息
char sta_ip[16] = "0.0.0.0";
bool sta_connected = false;
bool ap_active = true;

//日志信息
static const char *TAG_AP = "WiFi SoftAP";
static const char *TAG_STA = "WiFi Sta";
static int s_retry_num = 0;
// 声明网络接口指针
static esp_netif_t *sta_netif = NULL;
static esp_netif_t *ap_netif = NULL;
//创建事件组句柄
static EventGroupHandle_t s_wifi_event_group;   
//创建sta连接成功信号量
SemaphoreHandle_t wifiStaConnectedHandle = NULL;


static void wifi_event_handler(void* arg, esp_event_base_t event_base,
                                int32_t event_id, void* event_data){
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_AP_STACONNECTED) 
    {
        //wifi_event_ap_staconnected_t *event = (wifi_event_ap_staconnected_t *) event_data;
        ESP_LOGI(TAG_AP, "Station connected to AP");
    } 
    else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_AP_STADISCONNECTED) 
    {
        //wifi_event_ap_stadisconnected_t *event = (wifi_event_ap_stadisconnected_t *) event_data;
        ESP_LOGI(TAG_AP, "Station disconnected to AP");
    } 
    else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) 
    {
        esp_wifi_connect();
        s_retry_num = 0;
        ESP_LOGI(TAG_STA, "Station started");
    }
    else if(event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) 
    {
        if (s_retry_num < EXAMPLE_ESP_MAXIMUM_RETRY) {//尝试5次连接不上就打印错误信息
            esp_wifi_connect();
            s_retry_num++;
            ESP_LOGI(TAG_STA, "retry to connect to the AP");
        } else {
            //sta连接失败
            xEventGroupSetBits(s_wifi_event_group, WIFI_FAIL_BIT);//给wifi事件组的失败位置位
            sta_connected = false;
            xSemaphoreGive(wifiStaConnectedHandle);
            ESP_LOGE(TAG_STA, "超过最大重连次数,连接失败");

            // 启用 AP 模式允许重新配置
            if (!ap_active) {
                wifi_config_ap(); 
            }
        }
    }
    else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) 
    {//ip事件
        ip_event_got_ip_t *event = (ip_event_got_ip_t *) event_data;
        ESP_LOGI(TAG_STA, "Got IP:" IPSTR, IP2STR(&event->ip_info.ip));
        sprintf(sta_ip, IPSTR, IP2STR(&event->ip_info.ip));
        s_retry_num = 0;
        //连接成功
        sta_connected = true;
        xSemaphoreGive(wifiStaConnectedHandle);
        xEventGroupSetBits(s_wifi_event_group, WIFI_CONNECTED_BIT);
    }
}

void wifi_init(void){
    //创建二值信号量
    wifiStaConnectedHandle = xSemaphoreCreateBinary();
    //初始化时间组
    s_wifi_event_group = xEventGroupCreate();
    //初始化TCP/IP协议栈
    ESP_ERROR_CHECK(esp_netif_init());
    //创建默认事件循环
    ESP_ERROR_CHECK(esp_event_loop_create_default()); 
    // 创建默认网络接口
    if (sta_netif == NULL) {
        sta_netif = esp_netif_create_default_wifi_sta();
        assert(sta_netif != NULL);
    }
    // WiFi默认配置
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg)); 

    //wifi_config_sta(const char *ssid, const char *password);
    esp_event_handler_instance_t instance_any_id;
    esp_event_handler_instance_t instance_got_ip;

    ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT,
                                                        ESP_EVENT_ANY_ID,
                                                        &wifi_event_handler,
                                                        NULL,
                                                        &instance_any_id));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(IP_EVENT,
                                                        IP_EVENT_STA_GOT_IP,
                                                        &wifi_event_handler,
                                                        NULL,
                                                        &instance_got_ip));
    // 检查是否有保存的配置
    if (wifi_has_saved_config()) {
        wifi_info_config_t config;
        wifi_load_config(&config);
        
        // 只开启STA模式
        ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
        wifi_config_sta(&config);
        ap_active = false;
        ESP_LOGI(TAG_STA, "使用保存的配置连接WiFi: %s", config.ssid);
    } else {
        // 开启AP+STA模式
        wifi_config_ap(); 
    }
    
    // 启动WiFi
    ESP_ERROR_CHECK(esp_wifi_start());

}
void wifi_config_ap(void){
    ESP_LOGI(TAG_AP, "Starting AP mode...");

    // 创建AP网络接口
    if (ap_netif == NULL) {
        ap_netif = esp_netif_create_default_wifi_ap();
        assert(ap_netif != NULL);
    }
    

    wifi_config_t wifi_ap_config = {
        .ap = {
            .ssid = EXAMPLE_ESP_WIFI_AP_SSID,
            .ssid_len = strlen(EXAMPLE_ESP_WIFI_AP_SSID),
            .channel = EXAMPLE_ESP_WIFI_CHANNEL,
            .password = EXAMPLE_ESP_WIFI_AP_PASSWD,
            .max_connection = EXAMPLE_MAX_STA_CONN,
            .authmode = WIFI_AUTH_WPA2_PSK,
            .pmf_cfg = {
                .required = false,
            },
        },
    };
    if (strlen(EXAMPLE_ESP_WIFI_AP_PASSWD) == 0) {
        wifi_ap_config.ap.authmode = WIFI_AUTH_OPEN;
    }
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_APSTA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &wifi_ap_config));

    ap_active = true;
    ESP_LOGI(TAG_AP, "AP+STA模式启动. AP SSID: %s", EXAMPLE_ESP_WIFI_AP_SSID);
    // ESP_LOGI(TAG_AP, "wifi_init_softap finished. SSID:%s password:%s channel:%d",
    //          EXAMPLE_ESP_WIFI_AP_SSID, EXAMPLE_ESP_WIFI_AP_PASSWD, EXAMPLE_ESP_WIFI_CHANNEL);

}
void wifi_config_sta(wifi_info_config_t *config){
    ESP_LOGI(TAG_STA, "Connecting to WiFi: %s", config->ssid);

    // 创建STA网络接口
    if (sta_netif == NULL) {
        sta_netif = esp_netif_create_default_wifi_sta();
        assert(sta_netif != NULL);
    }

    wifi_config_t wifi_sta_config = {
        .sta = {
            .ssid = "NULL",
            .password = "NULL",
            /* Authmode threshold resets to WPA2 as default if password matches WPA2 standards (password len => 8).
             * If you want to connect the device to deprecated WEP/WPA networks, Please set the threshold value
             * to WIFI_AUTH_WEP/WIFI_AUTH_WPA_PSK and set the password with length and format matching to
             * WIFI_AUTH_WEP/WIFI_AUTH_WPA_PSK standards.
             */
            .threshold.authmode = WIFI_AUTH_WPA2_PSK,
            // .sae_pwe_h2e = ESP_WIFI_SAE_MODE,
            // .sae_h2e_identifier = EXAMPLE_H2E_IDENTIFIER,
        },
    };
    strncpy((char*)wifi_sta_config.sta.ssid, config->ssid, sizeof(wifi_sta_config.sta.ssid));
    strncpy((char*)wifi_sta_config.sta.password, config->password, sizeof(wifi_sta_config.sta.password));

    //ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_sta_config));

    // // 设置静态IP
    // if (strlen(config->ip) > 0 && strlen(config->gw) > 0 && strlen(config->netmask) > 0) {
    //     esp_netif_ip_info_t ip_info;
    //     memset(&ip_info, 0, sizeof(ip_info));
        
    //     ip_info.ip.addr = ipaddr_addr(config->ip);
    //     ip_info.gw.addr = ipaddr_addr(config->gw);
    //     ip_info.netmask.addr = ipaddr_addr(config->netmask);
        
    //     esp_netif_dhcp_status_t dhcp_status;
    //     esp_netif_t* netif = esp_netif_get_handle_from_ifkey("WIFI_STA_DEF");
        
    //     if (esp_netif_dhcpc_get_status(netif, &dhcp_status) == ESP_OK) {
    //         if (dhcp_status == ESP_NETIF_DHCP_STARTED) {
    //             ESP_ERROR_CHECK(esp_netif_dhcpc_stop(netif));
    //         }
    //         ESP_ERROR_CHECK(esp_netif_set_ip_info(netif, &ip_info));
    //     }
    // }
    ESP_LOGI(TAG_STA, "wifi_init_sta finished.");

    // 重置重连计数器
    s_retry_num = 0;
    ESP_ERROR_CHECK(esp_wifi_connect());
    
    

    // /* Waiting until either the connection is established (WIFI_CONNECTED_BIT) or connection failed for the maximum
    //  * number of re-tries (WIFI_FAIL_BIT). The bits are set by event_handler() (see above) */
    // //等待连接事件建立起来，或者尝试最大连接数后失败，由wifi_event_handler()设置，以下代码可以注释
    // EventBits_t bits = xEventGroupWaitBits(s_wifi_event_group,
    //         WIFI_CONNECTED_BIT | WIFI_FAIL_BIT,
    //         pdFALSE,
    //         pdFALSE,
    //         portMAX_DELAY);

    // /* xEventGroupWaitBits() returns the bits before the call returned, hence we can test which event actually
    //  * happened. */
    // //根据事件位来测试事件是否发生
    // if (bits & WIFI_CONNECTED_BIT) {
    //     ESP_LOGI(TAG_STA, "connected to ap SSID:%s password:%s",ssid, password);
    // } else if (bits & WIFI_FAIL_BIT) {
    //     ESP_LOGI(TAG_STA, "Failed to connect to SSID:%s, password:%s",ssid, password);
    // } else {
    //     ESP_LOGE(TAG_STA, "UNEXPECTED EVENT");
    // }
}

bool wifi_has_saved_config(){
    nvs_handle_t nvs;
    //读命名空间
    esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READONLY, &nvs);
    if (err != ESP_OK) {
        return false;
    }
    
    wifi_info_config_t config;
    size_t required_size = sizeof(config);
    //读取对应的数据
    err = nvs_get_blob(nvs, NVS_KEY, &config, &required_size);
    nvs_close(nvs);
    //任意为false则返回false
    return (err == ESP_OK && required_size == sizeof(config) && strlen(config.ssid) > 0);
}

void wifi_save_config(wifi_info_config_t *config)
{
    nvs_handle_t nvs;
    esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &nvs);
    if (err != ESP_OK) {
        ESP_LOGE("WIFI", "无法打开NVS命名空间");
        return;
    }
    
    err = nvs_set_blob(nvs, NVS_KEY, config, sizeof(wifi_info_config_t));
    if (err != ESP_OK) {
        ESP_LOGE("WIFI", "保存配置失败");
        nvs_close(nvs);
        return;
    }
    
    nvs_commit(nvs);
    nvs_close(nvs);
    ESP_LOGI("WIFI", "WiFi配置已保存");
}

void wifi_load_config(wifi_info_config_t *config)
{
    nvs_handle_t nvs;
    esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READONLY, &nvs);
    if (err != ESP_OK) {
        return;
    }
    
    size_t required_size = sizeof(wifi_info_config_t);
    err = nvs_get_blob(nvs, NVS_KEY, config, &required_size);
    nvs_close(nvs);
    
    if (err != ESP_OK || required_size != sizeof(wifi_info_config_t)) {
        memset(config, 0, sizeof(wifi_info_config_t));
    }
}

void wifi_clear_config(void){
    // 清除保存的WiFi配置
    nvs_handle_t nvs;
    if (nvs_open(NVS_NAMESPACE, NVS_READWRITE, &nvs) == ESP_OK) {
        nvs_erase_key(nvs, NVS_KEY);
        nvs_commit(nvs);
        nvs_close(nvs);
        ESP_LOGI(TAG_STA, "已清除保存的WiFi配置");
    }
    
}

void wifi_close_ap()
{
    if (ap_active && sta_connected) {
        ap_active = false;
        esp_wifi_set_mode(WIFI_MODE_STA);
        ESP_LOGI(TAG_AP, "AP模式已关闭");
        
        // 销毁AP网络接口
        if (ap_netif != NULL) {
            esp_netif_destroy(ap_netif);
            ap_netif = NULL;
        }
    }
}