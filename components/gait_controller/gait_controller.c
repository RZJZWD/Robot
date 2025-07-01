#include <stdio.h>
#include <string.h>
#include <math.h>

#include "gait_controller.h"
#include "servo_driver.h"
#include "cmd_parser.h"

#define KNEE_UP 1       //膝关节抬升/下压
#define KNEE_DOWN 0
#define HIP_OUT 1       //髋关节外扩/内收
#define HIP_IN 0

gait_leg_t RF = {
    .hip = 0,
    .knee = 1,
};
gait_leg_t RB = {
    .hip = 2,
    .knee = 3,
};
gait_leg_t LB = {
    .hip = 4,
    .knee = 5,
};
gait_leg_t LF = {
    .hip = 6,
    .knee = 7,
};

void gait_test(uint8_t isSwopLge,float T,float t,float *angles){
    float progress = (2 * t) / T;
    //前半相位
    if(isSwopLge==0){
        gait_support(RF, progress, angles);
        gait_support(LB, progress, angles);
        //gait_swing(LF, progress, angles);
        //gait_swing(RB, progress, angles);
    }else if(isSwopLge==1){
        gait_swing(RF, progress, angles);
        gait_swing(LB, progress, angles);
        //gait_support(LF, progress, angles);
        //gait_support(RB, progress, angles);
    }  
}

void gait_support(gait_leg_t legGroup,float progress,float *angles){
    angles[legGroup.hip] = gait_hip(HIP_IN, 25, 2,progress);
    angles[legGroup.knee] = gait_knee(KNEE_DOWN, 70, 30,progress);
}
void gait_swing(gait_leg_t legGroup,float progress,float *angles){
    angles[legGroup.hip] = gait_hip(HIP_OUT, 2, 25, progress);
    angles[legGroup.knee] = gait_knee(KNEE_UP, 30, 70, progress);
}
float gait_knee(uint8_t ctrl, float startAngle, float endAngle,float progress){
    float diffAngle = fabs(startAngle - endAngle);
    float ret;
    if(ctrl == KNEE_UP)
        ret = startAngle + (diffAngle * progress);
    else
        ret = startAngle - (diffAngle * progress);
    return ret;
}
float gait_hip(uint8_t ctrl, float startAngle, float endAngle, float progress){
    float diffAngle = fabs(startAngle - endAngle);
    float ret;
    if(ctrl == HIP_OUT)
        ret = startAngle + (diffAngle * progress);
    else
        ret = startAngle - (diffAngle * progress);
    return ret;
}
