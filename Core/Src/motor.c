#include <stdint.h>
#include "app.h"

void motor_set_pwm(motor_t * motor)
{
	if (motor->pwm > MAX_PWM)
		motor->pwm = MAX_PWM;
	else if (motor->pwm < MIN_PWM)
		motor->pwm = MIN_PWM;

	if (motor->pwm > 0)
		motor->functions->set_dir_forward(motor->context);
	else if (motor->pwm < 0)
		motor->functions->set_dir_backward(motor->context);
	else
		motor->functions->stop(motor->context);

	motor->functions->set_pwm(motor->context, motor->pwm);
}

void motor_init(motor_t * motor)
{
	motor->pwm = 0;
	motor_set_pwm(motor);
}
