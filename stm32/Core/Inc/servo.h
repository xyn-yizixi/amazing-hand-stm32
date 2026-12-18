#define SERVO_PULSE_MINTIM 500.0f
#define SERVO_PULSE_MAXTIM 2500.0f
#define SERVO_DEGREES 270.0f

void servo_setDegree(TIM_HandleTypeDef *tim,uint32_t channel,double degree);
void servo_init(TIM_HandleTypeDef *tim);
uint16_t _servoCalcDegree(double degree);