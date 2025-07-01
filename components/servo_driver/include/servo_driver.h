#ifndef _SERVO_DRIVER_H_
#define _SERVO_DRIVER_H_

#include <stdint.h>

#define SERVO_NUMS (8)

#ifdef __cplusplus
extern "C" {
#endif 

typedef struct{
    uint8_t gpioPin; 
    float minAngleDeg;        
    float maxAngleDeg;        
    uint16_t minPulseOfUs;
    uint16_t maxPulseOfUs;
} servoConfig_t;

//错误码
typedef enum {
    SERVO_OK = 0,
    SERVO_ERR_INVALID_ID,   //不存在的舵机号
    SERVO_ERR_ANGLE_OUT_OF_RANGE    //角度超过阈值
} servoErrorCode_t;

/**
 * @brief 初始化舵机
 * @param servoConfig 舵机参数
 * @param servoNums 舵机数量
 */
void servo_init(const servoConfig_t *Config, uint8_t servoNums);

/**
 * @brief 设置单个舵机角度
 * @param servoId 舵机号
 * @param angleDeg 角度
 */
int servo_set_angle(uint8_t servoId, float angleDeg);

/**
 * @brief 批量设置舵机角度
 * @param angles 角度
 * @param servoNums 舵机数
 */
void servo_set_all_angles(const float* angles, uint8_t servoNums);

#ifdef __cplusplus
}
#endif 


#endif
