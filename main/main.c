#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_log.h"
#include "sdkconfig.h"
#include "esp_err.h"
#include "nvs_flash.h"
#include "wifi_driver.h"
#include "http_server.h"
#include "cmd_parser.h"
#include "gait_controller.h"
#include "servo_driver.h"

QueueHandle_t cmdParserQueue_handle;
QueueHandle_t servoangle_handle;

servoConfig_t servoConfigse[SERVO_NUMS] = {
    {18, 0, 90, 500, 2500},
    {19, 0, 180, 500, 2500},
    {16, 90, 180, 500, 2500},
    {17, 0, 180, 500, 2500},
    {26, 0, 90, 500, 2500},
    {27, 0, 180, 500, 2500},
    {33, 90, 180, 500, 2500},
    {32, 0, 180, 500, 2500},
};

void cmd_parser_task(void *pvParams);
void gait_task(void *pvParams);

void app_main(void)
{
    //Initialize NVS
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
      ESP_ERROR_CHECK(nvs_flash_erase());
      ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);
    wifi_clear_config();
    // wifiStaConnectedHandle = xSemaphoreCreateBinary();
    wifi_init();
    start_webserver();
    command_init();
    //servo_init(servoConfigse, SERVO_NUMS);

    cmdParserQueue_handle = xQueueCreate(5, sizeof(command_params_t));
    servoangle_handle = xQueueCreate(5, sizeof(float *));
    //float angle_test[SERVO_NUMS] = {45,0,180-45,180-0,45,0,180-45,180-0};
    //servo_set_all_angles(angle_test, SERVO_NUMS);
    //xTaskCreate(gait_test, "gait_test", 2048, NULL, 10, NULL);
    // xTaskCreate(cmd_parser_task, "cmd_parser_task", 2048, NULL, 8, NULL);
    // xTaskCreate(gait_task, "gait_task", 4096, NULL, 10, NULL);
    
}

void cmd_parser_task(void *pvParams){
    command_params_t cmd_current;
    while (1)
    {
        if(command_get_current_command(&cmd_current) == 0){
            xQueueSend(cmdParserQueue_handle, &cmd_current, pdMS_TO_TICKS(5));
        }
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}
void gait_task(void *pvParams){
    command_params_t gait_cmd;
    float angle_test[8] = {0};
    float t=0, T = 2, dt = 0.02;
    uint8_t swopLeg = 0;
    while (1)
    {
        t += dt;
        xQueueReceive(cmdParserQueue_handle, &gait_cmd, pdMS_TO_TICKS(5));
        if(t>=T/2){
            swopLeg = !swopLeg;
            t = 0;
        }

        gait_test(swopLeg, T, t, angle_test);
        servo_set_all_angles(angle_test, SERVO_NUMS);
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}
