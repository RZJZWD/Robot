#ifndef _UART_DRIVER_H_
#define _UART_DRIVER_H_
#define UART_TEST
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct 
{
    int bandRate;   //波特率
    int uartNum;    //串口号
    int txPin;
    int rxPin;

}uartPin_t;

/**
 * @brief 初始化串口
 * @param uartInitConfig 初始化数据结构体，波特率，串口号，tx，rx引脚
 */
void uart_Init(uartPin_t *uartInitConfig);



void uart_send_recive_test(void *pvParameters);

#ifdef __cplusplus
}
#endif


#endif