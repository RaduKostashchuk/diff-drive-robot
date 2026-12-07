#include "robot_config.h"
#include "kinematic.h"
#include <math.h>


static void clamp(float * rpm_left, float * rpm_right, kinematic_inv_t * out_params)
{
	float greatest_rpm = fmaxf(fabsf(*rpm_right), fabsf(*rpm_left));

	if (greatest_rpm > MAX_WHEEL_RPM)
	{
		out_params->status = out_params->status | CLAMPED;
		float rpm_scale = greatest_rpm / MAX_WHEEL_RPM;
		*rpm_right = *rpm_right / rpm_scale;
		*rpm_left = *rpm_left / rpm_scale;
	}

}

static void apply_deadband(float * rpm_left, float * rpm_right, kinematic_inv_t * out_params)
{
	if (*rpm_left != 0 && fabsf(*rpm_left) < MIN_WHEEL_RPM)
	{
		out_params->status = out_params->status | DEADBAND;
		*rpm_left = 0.0f;
	}

	if (*rpm_right != 0 && fabsf(*rpm_right) < MIN_WHEEL_RPM)
	{
		out_params->status = out_params->status | DEADBAND;
		*rpm_right = 0.0f;
	}
}

void kinematic_calc_inverse(float target_line_speed, float target_ang_speed, kinematic_inv_t * out_params)
{
	out_params->status = OK;

	float v_right = target_line_speed + target_ang_speed * HALF_WHEEL_BASE;
	float rpm_right = 60.0f * v_right / (APP_2_PI * WHEEL_R);

	float v_left = target_line_speed - target_ang_speed * HALF_WHEEL_BASE;
	float rpm_left = 60.0f * v_left / (APP_2_PI * WHEEL_R);

	clamp(&rpm_left, &rpm_right, out_params);
	apply_deadband(&rpm_left, &rpm_right, out_params);

	out_params->right_wheel_rpm = rpm_right;
	out_params->left_wheel_rpm = rpm_left;
}

void kinematic_calc_forward(float left_wheel_rpm, float right_wheel_rpm, kinematic_fwd_t * out_params)
{
	float v_left = left_wheel_rpm * APP_2_PI * WHEEL_R / 60.0f;
	float v_right = right_wheel_rpm * APP_2_PI * WHEEL_R / 60.0f;

	out_params->linear_speed = (v_right + v_left) / 2.0f;
	out_params->angular_speed = (v_right - v_left) / WHEEL_BASE;
}
