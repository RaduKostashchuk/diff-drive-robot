#ifndef VEL_CONTROLLER_H
#define VEL_CONTROLLER_H

#include <stdint.h>

#define VEL_KP 0.25f
#define VEL_KI 16.0f
#define VEL_KD 0.0f
#define MIN_MOTOR_PWM 30

typedef struct
{
	float target_rpm;
	float error;
	float p;
	float i;
	float d;
	float raw_derivative;
	float previous_rpm;
	float current_rpm;
	float uff;
	float i_sum;
} vel_controller_t;

void vel_controller_init(vel_controller_t * self);
int16_t vel_controller_calc_control_value(vel_controller_t * self);
void vel_controller_reset(vel_controller_t * self);

#endif /* VEL_CONTROLLER_H */
