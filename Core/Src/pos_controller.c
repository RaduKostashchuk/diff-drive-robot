#include "pos_controller.h"
#include "app.h"
#include <stdint.h>
#include <stdlib.h>

void pos_controller_init(pos_controller_t * self)
{
	self->error = 0;
	self->target_pos = self->current_pos;
}

float pos_controller_calc_control_value(pos_controller_t * self)
{
	self->error = self->target_pos - self->current_pos;
	float rpm = 0.0f;
	if (labs(self->error) <= POS_DEADBAND)
		return rpm;

	rpm = POS_KP * (float)self->error;

	if (rpm > POS_CONTROL_MAX_RPM)
		rpm = POS_CONTROL_MAX_RPM;
	else if (rpm < POS_CONTROL_MIN_RPM)
		rpm = POS_CONTROL_MIN_RPM;

	if (rpm > 0 && rpm < MIN_MOTOR_RPM)
		rpm = MIN_MOTOR_RPM;
	else if (rpm < 0 && rpm > -MIN_MOTOR_RPM)
		rpm = -MIN_MOTOR_RPM;

	return rpm;
}
