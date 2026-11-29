#include <stdbool.h>
#include <math.h>
#include <vel_controller.h>
#include "app.h"

#define I_DEADBAND 0.3f
#define D_DEADBAND 3.0f
#define MAX_RAW_DERIVATIVE 30 //d clamp
#define FF_CF_1 2.64f
#define FF_CF_2 -1.0f
#define I_DISCHARGE 2.0f

void calcI(vel_controller_t * self)
{
	float current_i = self->error * DELTA_TIME_SEC;
	float rawOutput = self->uff + self->p + (self->i_sum + current_i) * VEL_KI + self->d;

	if ((rawOutput > MAX_PWM && self->error > 0) || (rawOutput < MIN_PWM && self->error < 0)) //anti windup
		return;

	if (fabsf(self->error) <= I_DEADBAND)
		return;

	if (fabsf(self->target_rpm) - fabsf(self->current_rpm) < 0)
		self->i_sum += current_i * I_DISCHARGE;
	else
		self->i_sum += current_i;

	self->i = self->i_sum * VEL_KI;
}

void calcD(vel_controller_t * self)
{
	if (VEL_KD == 0)
	{
		self->d = 0;
		self->previous_rpm = self->current_rpm;
		return;
	}

	if (fabsf(self->error) <= D_DEADBAND)
	{
		self->d = 0;
		self->previous_rpm = self->current_rpm;
		return;
	}

	self->raw_derivative = (self->current_rpm - self->previous_rpm) / DELTA_TIME_SEC;

	// d clamping
	if (self->raw_derivative > MAX_RAW_DERIVATIVE)
		self->raw_derivative = MAX_RAW_DERIVATIVE;
	else if (self->raw_derivative < -MAX_RAW_DERIVATIVE)
		self->raw_derivative = -MAX_RAW_DERIVATIVE;

	self->d = VEL_KD * self->raw_derivative;
	self->previous_rpm = self->current_rpm;
}

void vel_controller_init(vel_controller_t * self)
{
	self->target_rpm = 0;
	self->error = 0;
	self->p = 0;
	self->i = 0;
	self->d = 0;
	self->raw_derivative = 0;
	self->previous_rpm = 0;
	self->current_rpm = 0;
	self->uff = 0;
	self->i_sum = 0;
}

int16_t vel_controller_calc_control_value(vel_controller_t * self)
{
	if (self->target_rpm == 0)
	{
		vel_controller_reset(self);
		return 0;
	}

	self->error = self->target_rpm - self->current_rpm;
	self->p = self->error * VEL_KP;
	self->uff = FF_CF_1 * self->target_rpm + FF_CF_2;

	calcD(self);
	calcI(self);

	float output = self->uff + self->p + self->i + self->d;

	// control value clamping
	if (output > MAX_PWM)
	  output = MAX_PWM;
	else if (output < MIN_PWM)
	  output = MIN_PWM;

	if (!isfinite(output)) // Nan protection
		return 0;

	// control value floor
	if ((self->target_rpm > 0 && self->target_rpm <= MIN_MOTOR_RPM) || (output > 0 && output < MIN_MOTOR_PWM))
		output = MIN_MOTOR_PWM;
	else if ((self->target_rpm < 0 && self->target_rpm >= -MIN_MOTOR_RPM) || (output < 0 && output > -MIN_MOTOR_PWM))
		output = -MIN_MOTOR_PWM;

	return (int16_t)output;
}

void vel_controller_reset(vel_controller_t * self)
{
	self->target_rpm = 0;
	self->error = 0;
	self->p = 0;
	self->i = 0;
	self->d = 0;
	self->raw_derivative = 0;
	self->previous_rpm = 0;
	self->uff = 0;
	self->i_sum = 0;
	self->current_rpm = 0;
}
