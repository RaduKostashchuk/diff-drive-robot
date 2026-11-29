#ifndef INC_ESTIMATOR_H
#define INC_ESTIMATOR_H

#include <stdint.h>

#define TICKS_PER_REV 990
#define CPU_FREQ 170000000
#define PSC 99 // 16-bit counter doesnt overflow in rpm range 5 - 95
#define RPMT_T_COEF (float)CPU_FREQ / (float)((PSC + 1) * TICKS_PER_REV) // 1717
#define UPPER_CYCLES_BOUND 60000 // ~2 Rpm
#define AVG_WINDOW 22
#define SIGN_STABLE_THRESHOLD 3
#define T_METHOD_TIMEOUT_MS 100

typedef struct
{
	volatile float rpm_m;
	volatile float rpm_t;
	volatile uint32_t cycle_hist[AVG_WINDOW];
	volatile uint8_t cycle_ind;
	volatile uint8_t actual_avg_win_size;
	volatile uint32_t sliding_sum;
	volatile int32_t prev_pos;
	volatile int8_t sign;
	volatile int8_t sign_candidate;
	volatile int8_t sign_stable_ind;
	volatile uint32_t tick_absense_start;
} estimator_t;

void estimator_init(estimator_t * self, int32_t initialPosition);
void estimator_run_m(estimator_t * self, int32_t currentPosition);
void estimator_update_t(estimator_t * self, uint32_t cpu_cycles, int32_t cur_pos, uint32_t now);
void estimator_try_reset_t_method(estimator_t * self, uint32_t now, int32_t cur_pos);

#endif /* INC_ESTIMATOR_H */
