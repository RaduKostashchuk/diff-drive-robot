#ifndef ODOMETRY_H
#define ODOMETRY_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

typedef struct
{
	float x;
	float y;
	float theta;
	int32_t pos_l;
	int32_t pos_r;
} odometry_t;

void odometry_init(odometry_t *state, int32_t init_pos_l, int32_t init_pos_r);
void odometry_reset(odometry_t *state);
void odometry_update(odometry_t *state, int32_t cur_pos_l, int32_t cur_pos_r);

#ifdef __cplusplus
}
#endif

#endif  /* ODOMETRY_H */
