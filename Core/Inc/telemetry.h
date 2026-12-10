#ifndef INC_TELEMETRY_H
#define INC_TELEMETRY_H

#include <stdint.h>
#include "app.h"

typedef struct
{
	float target_rpm;
	float current_rpm;
	float vel_error;
	float vel_p;
	float vel_i;
	float vel_d;
	float vel_uff;
	int32_t target_pos;
	int32_t current_pos;
	int32_t pos_error;
	int16_t pwm;
} drive_t;

typedef struct
{
	drive_t drives[MOTOR_COUNT];
	float odom_x;
	float odom_y;
	float odom_theta;
	float bat_voltage;
} telemetry_t;

uint16_t telemetry_get_data(const telemetry_t * telemetry, char * telemetry_buf, uint32_t now);

#endif /* INC_TELEMETRY_H */
