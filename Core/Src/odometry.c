#include <stdint.h>
#include <math.h>
#include "odometry.h"
#include "estimator.h"
#include "robot_config.h"

void odometry_init(odometry_t *state, int32_t init_pos_l, int32_t init_pos_r)
{
	state->x = 0.0f;
	state->y = 0.0f;
	state->theta = 0.0f;
	state->pos_l = init_pos_l;
	state->pos_r = init_pos_r;
}

void odometry_reset(odometry_t *state)
{
	state->x = 0.0f;
	state->y = 0.0f;
	state->theta = 0.0f;
}

void odometry_update(odometry_t *state, int32_t cur_pos_l, int32_t cur_pos_r)
{
	float delta_dist_l = (float)(cur_pos_l - state->pos_l) * WHEEL_LEN / (float)TICKS_PER_REV;
	float delta_dist_r = (float)(cur_pos_r - state->pos_r) * WHEEL_LEN / (float)TICKS_PER_REV;
	float delta_s = (delta_dist_r + delta_dist_l) / 2;
	float delta_theta = (delta_dist_r - delta_dist_l) / WHEEL_BASE;
	float theta_mid = state->theta + delta_theta / 2;
	float delta_x = delta_s * (float)cos(theta_mid);
	float delta_y = delta_s * (float)sin(theta_mid);

	state->x += delta_x;
	state->y += delta_y;

	state->theta += delta_theta;
	if (state->theta > APP_PI)
		state->theta -= APP_2_PI;
	else if (state->theta < -APP_PI)
		state->theta += APP_2_PI;

	state->pos_l = cur_pos_l;
	state->pos_r = cur_pos_r;
}
