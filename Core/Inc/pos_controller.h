#ifndef POS_CONTROLLER_H
#define POS_CONTROLLER_H

#include <stdint.h>

#define POS_CONTROL_MAX_RPM 50
#define POS_CONTROL_MIN_RPM -50
#define POS_KP (float)0.1f
#define POS_DEADBAND 5 // 1 mm for d = 67mm wheel

typedef struct
{
	int32_t target_pos;
	int32_t current_pos;
	int32_t error;
} pos_controller_t;

void pos_controller_init(pos_controller_t * self);
float pos_controller_calc_control_value(pos_controller_t * self);

#endif /* POS_CONTROLLER_H */
