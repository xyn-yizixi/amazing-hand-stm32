#include "stm32f1xx_hal_tim.h"
#include "servo.h"

void servo_setDegree(TIM_HandleTypeDef *tim,uint32_t channel,double degree){
    __HAL_TIM_SET_COMPARE(tim,channel,_servoCalcDegree(degree));
}

void servo_init(TIM_HandleTypeDef *tim){
    for(uint32_t channelID=0;channelID<=0x0C;channelID+=4){
        __HAL_TIM_SET_COMPARE(tim,channelID,0);
        HAL_TIM_PWM_Start(tim,channelID);
    }
}

uint16_t _servoCalcDegree(double degree){
    return (uint16_t)(((SERVO_PULSE_MAXTIM-SERVO_PULSE_MINTIM)/SERVO_DEGREES)*degree+SERVO_PULSE_MINTIM);
}
