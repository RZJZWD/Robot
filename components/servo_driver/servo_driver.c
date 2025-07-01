#include "servo_driver.h"
#include "driver/ledc.h"
#include "esp_log.h"

#define TAG "SERVO_DRIVE"

typedef struct {
    const servoConfig_t *servoConfigs;
    uint8_t servoNums;
    ledc_channel_config_t *servoChannels;
} servoDriverCtx_t;

static servoDriverCtx_t servoDriverCtx;

/**
 * @brief 角度转占空比
 * @param servoId 舵机号
 * @param angleDeg 角度
 * @return 占空比
 */
static uint32_t angle2duty(uint8_t servoId, float angleDeg){
    //取舵机号对应参数的指针给a2dConfig
    const servoConfig_t *a2dConfig = &servoDriverCtx.servoConfigs[servoId];
    //角度限制
    if(angleDeg < a2dConfig->minAngleDeg){
        angleDeg = a2dConfig->minAngleDeg;
    }else if(angleDeg >a2dConfig->maxAngleDeg){
        angleDeg = a2dConfig->maxAngleDeg;
    }else
        angleDeg = angleDeg;

    //计算脉冲
    float pluseOfUs = a2dConfig->minPulseOfUs +
                      (angleDeg - a2dConfig->minAngleDeg) *
                          (a2dConfig->maxPulseOfUs - a2dConfig->minPulseOfUs) /
                          (a2dConfig->maxAngleDeg - a2dConfig->minAngleDeg);

    //pluseOfUs * 1e-6,把us转换为s
    //定时器总计数值2^13 * 信号频率（50hz）
    //以上两个相乘得占空比
    return (uint32_t)((pluseOfUs * 1e-6) * ((1 << LEDC_TIMER_13_BIT) - 1) * 50);
}



void servo_init (const servoConfig_t *Config, uint8_t servoNums){
    servoDriverCtx.servoConfigs = Config;
    servoDriverCtx.servoNums = servoNums;

    //初始化LEDC定时器
    ledc_timer_config_t servoTimerCig = {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .duty_resolution = LEDC_TIMER_13_BIT,
        .timer_num = LEDC_TIMER_0,
        .freq_hz = 50,
        .clk_cfg = LEDC_AUTO_CLK
    };
    ledc_timer_config(&servoTimerCig);

    //配置通道
    servoDriverCtx.servoChannels = malloc(servoNums * sizeof(ledc_channel_config_t));    //按舵机数量，通道结构体大小申请内存
    for (int i = 0; i < servoNums; i++){
        //按数组访问方式写入
        servoDriverCtx.servoChannels[i] = (ledc_channel_config_t){
            .gpio_num = Config[i].gpioPin,
            .speed_mode = LEDC_LOW_SPEED_MODE,
            .channel = i,
            .timer_sel = LEDC_TIMER_0,
            .duty = 0
        };
        ledc_channel_config(&servoDriverCtx.servoChannels[i]);
    }

}

int servo_set_angle (uint8_t servoId, float angleDeg){
    static servoErrorCode_t servoErrorCode;
    
    //检查舵机号合法性
    if(servoId >=servoDriverCtx.servoNums){
        ESP_LOGE(TAG, "Invalid servo ID: %d", servoId);
        servoErrorCode = SERVO_ERR_INVALID_ID;
        return servoErrorCode;
    }

    //检查角度合法性
    const servoConfig_t *Config = &servoDriverCtx.servoConfigs[servoId];
    if(angleDeg < Config->minAngleDeg || angleDeg > Config->maxAngleDeg){
        ESP_LOGE(TAG, "Servo %d angle %.1f out of range [%.1f, %.1f]",
                 servoId, angleDeg, Config->minAngleDeg, Config->maxAngleDeg);
        servoErrorCode = SERVO_ERR_ANGLE_OUT_OF_RANGE;
        return servoErrorCode;
    }

    uint32_t duty = angle2duty(servoId, angleDeg);
    ledc_set_duty(LEDC_LOW_SPEED_MODE, servoId, duty);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, servoId);
    servoErrorCode = SERVO_OK;
    return servoErrorCode;
}

void servo_set_all_angles(const float* angles, uint8_t servoNums){
    for (int i = 0; i < servoNums; i++){
        servo_set_angle(i, angles[i]);
    }
    
}