#include <stdint.h>
#include "format.h"
#include "telemetry.h"
#include "app.h"

#define TELEMETRY_PREFIX "T:"

static const char separator = ',';

static bool try_get_drives_data(const telemetry_t * telemetry, char * telemetry_buf, size_t * pos)
{
	for (uint8_t i = 0; i < MOTOR_COUNT; i++)
	{
		bool fields_added = try_add_float_field(telemetry_buf, TELEMETRY_BUF_SIZE, telemetry->drives[i].target_rpm, pos, &separator)
				&& try_add_float_field(telemetry_buf, TELEMETRY_BUF_SIZE, telemetry->drives[i].current_rpm, pos, &separator)
				&& try_add_float_field(telemetry_buf, TELEMETRY_BUF_SIZE, telemetry->drives[i].vel_error, pos, &separator)
				&& try_add_float_field(telemetry_buf, TELEMETRY_BUF_SIZE, telemetry->drives[i].vel_p, pos, &separator)
				&& try_add_float_field(telemetry_buf, TELEMETRY_BUF_SIZE, telemetry->drives[i].vel_i, pos, &separator)
				&& try_add_float_field(telemetry_buf, TELEMETRY_BUF_SIZE, telemetry->drives[i].vel_d, pos, &separator)
				&& try_add_float_field(telemetry_buf, TELEMETRY_BUF_SIZE, telemetry->drives[i].vel_uff, pos, &separator)
				&& try_add_int32_field(telemetry_buf, TELEMETRY_BUF_SIZE, telemetry->drives[i].target_pos, pos, &separator)
				&& try_add_int32_field(telemetry_buf, TELEMETRY_BUF_SIZE, telemetry->drives[i].current_pos, pos, &separator)
				&& try_add_int32_field(telemetry_buf, TELEMETRY_BUF_SIZE, telemetry->drives[i].pos_error, pos, &separator)
				&& try_add_int32_field(telemetry_buf, TELEMETRY_BUF_SIZE, telemetry->drives[i].pwm, pos, &separator);

		if (!fields_added) return false;
	}

	return true;
}

bool try_finalize_string(char * telemetry_buf, size_t * pos)
{
	if (!try_add_char(telemetry_buf + *pos, TELEMETRY_BUF_SIZE - *pos, '\n'))
		return false;

	(*pos)++;
	return true;
}

uint16_t telemetry_get_data(const telemetry_t * telemetry, char * telemetry_buf, uint32_t now)
{
	_Static_assert(TELEMETRY_BUF_SIZE > 150, "TX_BUF_LEN too small for worst case");
	size_t pos = 0;

	bool fields_added = try_copy_str(telemetry_buf, TELEMETRY_BUF_SIZE, TELEMETRY_PREFIX, &pos)
			&& try_add_uint32_field(telemetry_buf, TELEMETRY_BUF_SIZE, now, &pos, &separator)
			&& try_get_drives_data(telemetry, telemetry_buf, &pos)
			&& try_add_float_field(telemetry_buf, TELEMETRY_BUF_SIZE, telemetry->odom_x, &pos, &separator)
			&& try_add_float_field(telemetry_buf, TELEMETRY_BUF_SIZE, telemetry->odom_y, &pos, &separator)
			&& try_add_float_field(telemetry_buf, TELEMETRY_BUF_SIZE, telemetry->odom_theta, &pos, &separator)
			&& try_add_float_field(telemetry_buf, TELEMETRY_BUF_SIZE, telemetry->bat_voltage, &pos, NULL);

	if (!fields_added || !try_finalize_string(telemetry_buf, &pos))
		return 0;

	return (uint16_t)pos;
}
