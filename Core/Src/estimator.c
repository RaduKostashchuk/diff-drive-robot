#include <stdint.h>
#include <estimator.h>
#include "capture_diag.h"
#include "format.h"
#include "critical.h"
#include "app.h"

#define MAX_RPM 95
#define MAX_DELTA_POS ((int32_t)(MAX_RPM * TICKS_PER_REV / 60.0f * DELTA_TIME_SEC * 3))

static void clear_cycle_hist(estimator_t * self)
{
	self->cycle_ind = 0;
	self->actual_avg_win_size = 0;
	self->rpm_t = 0;
	self->sliding_sum = 0;
	for (uint8_t i = 0; i < AVG_WINDOW; i++)
		self->cycle_hist[i] = 0;
}

void estimator_init(estimator_t * self, int32_t init_pos)
{
	self->prev_pos = init_pos;
	self->rpm_m = 0;
	self->sign = 1;
	self->sign_candidate = 1;
	self->sign_stable_ind = 1;
	self->tick_absense_start = 0;
	clear_cycle_hist(self);
}

void estimator_run_m(estimator_t * self, int32_t current_pos)
{
	int32_t delta = current_pos - self->prev_pos;

	if (delta > MAX_DELTA_POS || delta < -MAX_DELTA_POS)
	{
		self->prev_pos = current_pos;
		self->rpm_m = 0;
		return;
	}

    float ticks_per_sec = (float)(delta) / DELTA_TIME_SEC;
    self->rpm_m = 60.0f * ticks_per_sec / TICKS_PER_REV;
    self->prev_pos = current_pos;
}

static void debounce_sign(estimator_t * self, int32_t delta)
{
	if ((delta < 0 && self->sign_candidate < 0) || (delta > 0 && self->sign_candidate > 0))
	{
		self->sign_stable_ind++;
	}
	else if (delta > 0 && self->sign_candidate < 0)
	{
		self->sign_candidate = 1;
		self->sign_stable_ind = 1;
	}
	else if (delta < 0 && self->sign_candidate > 0)
	{
		self->sign_candidate = -1;
		self->sign_stable_ind = 1;
	}

	if (self->sign_stable_ind >= SIGN_STABLE_THRESHOLD)
	{
		self->sign = self->sign_candidate;
		self->sign_stable_ind = 1;
	}
}

void estimator_update_t(estimator_t * self, uint32_t cpu_cycles, int32_t cur_pos, uint32_t now)
{
	if (cpu_cycles >= UPPER_CYCLES_BOUND || cpu_cycles == 0)
		return;

	self->tick_absense_start = now;
	uint32_t primask = enter_critical();

    debounce_sign(self, cur_pos - self->prev_pos);
    self->prev_pos = cur_pos;

	self->sliding_sum += cpu_cycles - self->cycle_hist[self->cycle_ind];
	self->cycle_hist[self->cycle_ind] = cpu_cycles;
	self->cycle_ind = (uint8_t)((self->cycle_ind + 1) % AVG_WINDOW);

	if (self->actual_avg_win_size < AVG_WINDOW)
		self->actual_avg_win_size++;

	float cycles_per_tick = (float)self->sliding_sum / self->actual_avg_win_size;
	self->rpm_t = (float)self->sign * RPMT_T_COEF * 60.0f / cycles_per_tick;

	exit_critical(primask);
}

void estimator_try_reset_t_method(estimator_t * self, uint32_t now, int32_t cur_pos)
{
	uint32_t primask = enter_critical();

	if (now - self->tick_absense_start >= T_METHOD_TIMEOUT_MS)
	{
		self->prev_pos = cur_pos;
		self->tick_absense_start = now;
		self->sign_candidate = 1;
		self->sign_stable_ind = 0;
		clear_cycle_hist(self);
	}

	exit_critical(primask);
}
