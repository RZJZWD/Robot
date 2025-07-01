#include <stdio.h>
#include <string.h>
#include "esp_check.h"
#include "esp_timer.h"
#include "cmd_parser.h"



static const char *TAG = "CommandParser";

// 指令字符串映射表
static const char *cmd_strings[CMD_TOTAL] = {
    [CMD_FORWARD]  = "forward",
    [CMD_BACKWARD] = "backward",
    [CMD_LEFT]     = "left",
    [CMD_RIGHT]    = "right",
    [CMD_STOP]     = "stop",
    [CMD_GREET]    = "greet",
    [CMD_SLEEP]    = "sleep"
};

// 当前指令状态
static command_params_t current_command = {
    .type = CMD_STOP,
    .speed = speedDefault,
    .is_continuous = false,
    .timestamp = 0
};
static SemaphoreHandle_t command_mutex = NULL;      //互斥锁保护临界区资源

void command_init(void){
    // 创建互斥锁
    command_mutex = xSemaphoreCreateMutex();
    if (!command_mutex) {
        ESP_LOGE(TAG, "Failed to create mutex");
    }
    
    // 初始化默认指令
    current_command.type = CMD_STOP;
    current_command.speed = speedDefault;
    current_command.is_continuous = false;
    current_command.timestamp = esp_timer_get_time() / 1000;
    
    ESP_LOGI(TAG, "Command layer initialized");


}
int command_parse_http_get(const char *uri){
    //如果任意一个指针为空则返回-1
    if (!uri) return -1;
    
    // 默认值
    command_params_t new_command = {
        .type = CMD_UNKNOWN,
        .speed = 50,
        .is_continuous = false,
        .timestamp = esp_timer_get_time() / 1000
    };

    // 查找指令参数
    // /command?cmd=forward&speed=70
    // │         │    │       │   │
    // │         │    │       │   └── 速度值 (70)
    // │         │    │       └────── 速度参数键 (speed)
    // │         │    └───────────── 指令值 (forward)
    // │         └────────────────── 指令参数键 (cmd)
    // └──────────────────────────── 请求路径 (command)
    const char *cmd_ptr = strstr(uri, "cmd=");  //查找字符串第一次出现的位置
    if (!cmd_ptr) return -1;
    cmd_ptr += 4;  // 跳过"cmd="
    
    // 提取指令字符串
    char cmd_str[32] = {0};
    const char *cmd_end = strchr(cmd_ptr, '&'); //查找字符第一次出现的位置
    if (cmd_end) {
        strncpy(cmd_str, cmd_ptr, cmd_end - cmd_ptr);
    } else {
        strncpy(cmd_str, cmd_ptr, sizeof(cmd_str) - 1);
    }
    
    // 查找匹配的指令
    for (int i = 1; i < CMD_TOTAL; i++) {
        if (strcasecmp(cmd_str, cmd_strings[i]) == 0) {
            new_command.type = (command_type_t)i;
            break;
        }
    }
    
    // 解析速度参数
    const char *speed_ptr = strstr(uri, "speed=");
    if (speed_ptr) {
        speed_ptr += 6;  // 跳过"speed="
        char *endptr;
        long speed_val = strtol(speed_ptr, &endptr, 10);
        if (endptr != speed_ptr && speed_val >= 0 && speed_val <= 100) {
            new_command.speed = (uint8_t)speed_val;
        }
    }
    
    // 设置是否为连续动作
    new_command.is_continuous = (new_command.type == CMD_FORWARD || 
                             new_command.type == CMD_BACKWARD || 
                             new_command.type == CMD_LEFT || 
                             new_command.type == CMD_RIGHT);
    
    if (new_command.type == CMD_UNKNOWN) {
        ESP_LOGW(TAG, "Unknown command: %s", cmd_str);
        return -1;
    }
    
    // 使用互斥锁保护共享数据
    if (xSemaphoreTake(command_mutex, portMAX_DELAY) == pdTRUE) {
        // 更新指令
        current_command = new_command;
        xSemaphoreGive(command_mutex);
        
        ESP_LOGI(TAG, "Command set: %s, Speed: %d%%, Continuous: %d", 
                cmd_strings[new_command.type], new_command.speed, new_command.is_continuous);
        return 0;
    }
    
    return -1;
}

int command_get_current_command(command_params_t *params){
    if(!params) return -1;
        
    if(xSemaphoreTake(command_mutex,portMAX_DELAY)==pdTRUE){
        // 检查指令是否过期 (超过5秒)
        uint32_t now = esp_timer_get_time() / 1000;
        if (current_command.type != CMD_STOP && 
            (now - current_command.timestamp) > 5000) {
            // 自动切换到停止状态
            current_command.type = CMD_STOP;
            current_command.speed = 0;
            current_command.is_continuous = false;
            current_command.timestamp = now;
        }
        // 复制指令
        *params = current_command;
        xSemaphoreGive(command_mutex);
        return 0;     
    }
    return -1;
}

const char *command_get_current_command_name(command_type_t cmd){
    if(cmd>=CMD_FORWARD && cmd<=CMD_TOTAL){
        return cmd_strings[cmd];
    }

    return "unknow";
}
