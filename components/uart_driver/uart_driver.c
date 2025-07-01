#include <stdio.h>
#include <string.h>
#include "uart_driver.h"
#include "driver/uart.h"
#include "freertos/queue.h"
#include "esp_err.h"
const int uartBufferSize = (1024 * 2);
//QueueHandle_t uartQueue;
// uartPin_t uartPin = {
//     .bandRate = 115200,
//     .uartNum = 2,
//     .txPin = 17,
//     .rxPin = 16
// };

void uart_Init(uartPin_t *uartInitConfig){
    uartPin_t *uartInitPin = uartInitConfig;
    uart_config_t uartConfig = {
        .baud_rate = uartInitPin->bandRate,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE
    };
    ESP_ERROR_CHECK(uart_driver_install(uartInitPin->uartNum, uartBufferSize, 0, 0, NULL, 0));
    ESP_ERROR_CHECK(uart_param_config(uartInitPin->uartNum, &uartConfig));
    ESP_ERROR_CHECK(uart_set_pin(uartInitPin->uartNum, uartInitPin->txPin, uartInitPin->rxPin, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));
}

void uart_send_recive_test(void *pvParameters){
    const char *testLen = "Please send massage\n";
    uint8_t rxData[10];
    uart_write_bytes(2, testLen, strlen(testLen));
    while(1){
        int length = 0;
        ESP_ERROR_CHECK(uart_get_buffered_data_len(2, (size_t*)&length));
        if(length > 0){
            int readLength = uart_read_bytes(2, &rxData, length, pdMS_TO_TICKS(100));
            if(readLength > 0){
                uart_write_bytes(2, rxData, 10);
            }
        }
        vTaskDelay(10);
    }
}
