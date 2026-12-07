#ifndef KINEMATIC_H
#define KINEMATIC_H

#ifdef __cplusplus
extern "C" {
#endif

typedef enum
{
	OK = 0,
	CLAMPED = 1,
	DEADBAND = 2,
	CLAMPED_DEADBAND = 3
} kinematic_status_t;

typedef struct
{
	float right_wheel_rpm;
	float left_wheel_rpm;
	kinematic_status_t status;
} kinematic_t;

void kinematic_calc_inverse(float target_line_speed, float target_ang_speed, kinematic_t * out_params);

#ifdef __cplusplus
}
#endif

#endif  /* BATTERY_H */
