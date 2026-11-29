#ifndef INC_MOTOR_H
#define INC_MOTOR_H

#include <stdint.h>

typedef struct
{
	void (*set_dir_forward)(const void *ctx);
	void (*set_dir_backward)(const void *ctx);
	void (*stop)(const void *ctx);
	void (*set_pwm)(const void *ctx, int16_t pwm);
} motor_func_t;

typedef struct
{
	const motor_func_t * functions;
	const void * context;
	char desc[20];
	int16_t pwm;
} motor_t;

void motor_init(motor_t * motor);
void motor_set_pwm(motor_t * motor);

#endif /* INC_MOTOR_H */
