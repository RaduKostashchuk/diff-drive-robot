#include "stm_motor_drv.h"
#include <stdlib.h>


void stm_motor_drv_set_dir_forward(const void * ctx)
{
	motor_drv_ctx_t * context = (motor_drv_ctx_t *)ctx;
	HAL_GPIO_WritePin(context->dir1_port, context->dir1_pin, GPIO_PIN_RESET);
	HAL_GPIO_WritePin(context->dir2_port, context->dir2_pin, GPIO_PIN_SET);
}

void stm_motor_drv_set_dir_backward(const void * ctx)
{
	motor_drv_ctx_t * context = (motor_drv_ctx_t *)ctx;
	HAL_GPIO_WritePin(context->dir1_port, context->dir1_pin, GPIO_PIN_SET);
	HAL_GPIO_WritePin(context->dir2_port, context->dir2_pin, GPIO_PIN_RESET);
}

void stm_motor_drv_stop(const void * ctx)
{
	motor_drv_ctx_t * context = (motor_drv_ctx_t *)ctx;
	HAL_GPIO_WritePin(context->dir1_port, context->dir1_pin, GPIO_PIN_RESET);
	HAL_GPIO_WritePin(context->dir2_port, context->dir2_pin, GPIO_PIN_RESET);
}

void stm_motor_drv_set_pwm(const void * ctx, int16_t pwm)
{
	motor_drv_ctx_t * context = (motor_drv_ctx_t *)ctx;
	__HAL_TIM_SET_COMPARE(context->tim, context->tim_channel, labs(pwm));
}
