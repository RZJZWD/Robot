#ifndef _CMD_PASER_H
#define _CMD_PASER_H

#include <stdint.h>
#include <stdbool.h>
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#ifdef __cplusplus
extern "C" {
#endif

#define speedDefault 50
// 指令类型枚举
typedef enum {
    CMD_UNKNOWN = 0,     // 未知指令
    CMD_FORWARD,         // 前进
    CMD_BACKWARD,        // 后退
    CMD_LEFT,            // 原地左转
    CMD_RIGHT,           // 原地右转
    CMD_STOP,            // 停止
    CMD_GREET,           // 打招呼
    CMD_SLEEP,           // 睡觉
    // 在此添加新指令...
    CMD_TOTAL            // 指令总数
} command_type_t;

// 指令参数结构体
typedef struct {
    command_type_t type;  // 指令类型
    uint8_t speed;        // 执行速度 (0-100%)
    bool is_continuous;   // 是否为连续动作
    uint32_t timestamp;   // 指令时间戳
} command_params_t;

/**
 * @brief 初始化解析指令的数据
 * @param null
 */
void command_init(void);

/**
 * @brief 解析HTTP请求中的指令
 * 
 * @param uri HTTP请求URI (e.g. "/command?cmd=forward"&"speed=70")
 * @return command_type_t 解析出的指令类型
 */
int command_parse_http_get(const char *uri);

int command_get_current_command(command_params_t *params);

const char *command_get_current_command_name(command_type_t cmd);

#ifdef __cplusplus
}
#endif

#endif
