#ifndef STM_MOTOR_DRV_H
#define STM_MOTOR_DRV_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include "tim.h"

typedef struct
{
	GPIO_TypeDef * dir1_port;
	GPIO_TypeDef * dir2_port;
	uint16_t dir1_pin;
	uint16_t dir2_pin;
	TIM_HandleTypeDef * tim;
	unsigned int tim_channel;
} motor_drv_ctx_t;

void stm_motor_drv_set_dir_forward(const void * ctx);
void stm_motor_drv_set_dir_backward(const void * ctx);
void stm_motor_drv_stop(const void * ctx);
void stm_motor_drv_set_pwm(const void * ctx, int16_t pwm);

#ifdef __cplusplus
}
#endif

#endif  /* STM_MOTOR_DRV_H */
