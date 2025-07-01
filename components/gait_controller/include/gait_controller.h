#ifndef _GAIT_CTRL_H
#define _GAIT_CTRL_H

#include <stdint.h>
#include "servo_driver.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

typedef struct{
    uint8_t knee;
    uint8_t hip;
} gait_leg_t;


#ifdef __cplusplus
extern "C" {
#endif

    void gait_test(uint8_t isSwopLge, float T, float t, float *angles);
    void gait_support(gait_leg_t legGroup, float progress, float *angles);
    void gait_swing(gait_leg_t legGroup,float progress,float *angles);
    float gait_knee(uint8_t ctrl, float startAngle, float endAngle, float progress);
    float gait_hip(uint8_t ctrl, float startAngle, float endAngle, float progress);

#ifdef __cplusplus
}
#endif 


#endif
