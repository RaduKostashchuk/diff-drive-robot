#include "app.h"
#include "motor.h"
#include "reader.h"
#include "parser.h"
#include "encoder.h"
#include "estimator.h"
#include "telemetry.h"
#include "format.h"
#include <string.h>
#include "vel_controller.h"
#include "pos_controller.h"
#include "capture_diag.h"
#include "robot_config.h"
#include "kinematic.h"
#include "odometry.h"
#include <cmsis_gcc.h>

#define READER_CMD_TOO_LONG "READER ERROR: COMMAND TOO LONG\n"
#define READER_RING_OVERFLOW "READER ERROR: COMMAND RING OVERFLOW\n"
#define SUCCESS "OK\n"
#define SUCCESS_CLAMPED "OK CLAMPED\n"
#define SUCCESS_DEADBAND "OK DEADBAND\n"
#define SUCCESS_CLAMPED_DEADBAND "OK CLAMPED DEADBAND\n"
#define INVALID_DRIVE "ERROR USAGE DRIVE <robot linear speed> <robot angular speed>\n"
#define INVALID_PWM "ERROR USAGE PWM <motor_number> <pwm>\n"
#define INVALID_VEL "ERROR USAGE VEL <motor_number> <velocity_rpm>\n"
#define INVALID_POS "ERROR USAGE POS <motor_number> <position>\n"
#define INVALID_STOP "ERROR USAGE STOP <motor_number> OR STOP\n"
#define INVALID_STATUS "ERROR USAGE STATUS\n"
#define INVALID_ODOM_RESET "ERROR USAGE ODOM_RESET\n"
#define UNKNOWN "ERROR UNKNOWN COMMAND\n"
#define APP_REPLY_PREFIX "R:"
#define NONE "None\n"
#define CMD_BUF_SIZE 200

static char cmd_buf[CMD_BUF_SIZE] = {0};
static const char group_separator = '|';
static const char item_separator = ';';
static char * app_mode_desc = "None";
static app_state_t state;

static void set_app_mode(app_mode_t app_mode)
{
	state.app_mode = app_mode;
	switch (state.app_mode)
	{
		case APP_MODE_MANUAL:
			app_mode_desc = "Manual";
			break;

		case APP_MODE_VELOCITY:
			app_mode_desc = "Velocity control";
			break;

		case APP_MODE_POSITION:
			app_mode_desc = "Position control";
			break;

		default:
			app_mode_desc = "None";
	}
}

static uint16_t write_reply(char *reply_buf, const char * reply)
{
	size_t reply_pos = 0;
	return (uint16_t)(try_add_str_field(reply_buf, APP_REPLY_BUF_SIZE, reply, &reply_pos, NULL) ? reply_pos : 0);
}

static uint16_t execute_drive_cmd(command_t *command, char *reply_buf)
{
	set_app_mode(APP_MODE_VELOCITY);

	kinematic_inv_t kinematic;
	kinematic_calc_inverse(command->r_line_speed, command->r_ang_speed, &kinematic);
	state.vel_controllers[MOTOR_LEFT].target_rpm = kinematic.left_wheel_rpm;
	state.vel_controllers[MOTOR_RIGHT].target_rpm = kinematic.right_wheel_rpm;

	uint16_t reply_len = 0;
	switch (kinematic.status)
	{
		case OK:
			reply_len =  write_reply(reply_buf, SUCCESS);
			break;

		case CLAMPED:
			reply_len =  write_reply(reply_buf, SUCCESS_CLAMPED);
			break;

		case DEADBAND:
			reply_len =  write_reply(reply_buf, SUCCESS_DEADBAND);
			break;

		case CLAMPED_DEADBAND:
			reply_len =  write_reply(reply_buf, SUCCESS_CLAMPED_DEADBAND);
	}
	return reply_len;
}

static uint16_t execute_pwm_cmd(command_t *command, char *reply_buf)
{
	bool invalidParams = (command->m_number != MOTOR_RIGHT_PROTO_ID && command->m_number != MOTOR_LEFT_PROTO_ID)
			|| command->m_pwm > MAX_PWM || command->m_pwm < MIN_PWM;

	if (invalidParams)
		return write_reply(reply_buf, INVALID_PWM);

	set_app_mode(APP_MODE_MANUAL);
	if (command->m_number == MOTOR_LEFT_PROTO_ID)
	{
		state.motors[MOTOR_LEFT].pwm = (int16_t)command->m_pwm;
		motor_set_pwm(&state.motors[MOTOR_LEFT]);
	}
	else
	{
		state.motors[MOTOR_RIGHT].pwm = (int16_t)command->m_pwm;
		motor_set_pwm(&state.motors[MOTOR_RIGHT]);
	}

	return write_reply(reply_buf, SUCCESS);
}

static uint16_t execute_vel_cmd(command_t *command, char *reply_buf)
{
	bool invalidParams = (command->m_number != MOTOR_RIGHT_PROTO_ID && command->m_number != MOTOR_LEFT_PROTO_ID)
					|| command->m_velocity > MAX_RPM || command->m_velocity < MIN_RPM;

	if (invalidParams)
		return write_reply(reply_buf, INVALID_VEL);

	set_app_mode(APP_MODE_VELOCITY);
	if (command->m_number == MOTOR_LEFT_PROTO_ID)
		state.vel_controllers[MOTOR_LEFT].target_rpm = (float)(command->m_velocity);
	else
		state.vel_controllers[MOTOR_RIGHT].target_rpm = (float)(command->m_velocity);

	return write_reply(reply_buf, SUCCESS);
}

static uint16_t execute_pos_cmd(command_t *command, char *reply_buf)
{
	bool invalidParams = command->m_number != MOTOR_RIGHT_PROTO_ID && command->m_number != MOTOR_LEFT_PROTO_ID;

	if (invalidParams)
		return write_reply(reply_buf, INVALID_POS);

	set_app_mode(APP_MODE_POSITION);
	if (command->m_number == MOTOR_LEFT_PROTO_ID)
		state.pos_controllers[MOTOR_LEFT].target_pos = command->m_position;
	else if (command->m_number == MOTOR_RIGHT_PROTO_ID)
		state.pos_controllers[MOTOR_RIGHT].target_pos = command->m_position;

	return write_reply(reply_buf, SUCCESS);
}

static void stop_motor(motor_id_t motor_id)
{
	motor_init(&state.motors[motor_id]);
	vel_controller_reset(&state.vel_controllers[motor_id]);
	state.motors[motor_id].pwm = 0;
}

static uint16_t execute_stop_cmd(command_t *command, char *reply_buf)
{
	switch (command->m_number)
	{
		case MOTOR_BOTH_PROTO_ID:
			stop_motor(MOTOR_LEFT);
			stop_motor(MOTOR_RIGHT);
			break;

		case MOTOR_LEFT_PROTO_ID:
			stop_motor(MOTOR_LEFT);
			break;

		case MOTOR_RIGHT_PROTO_ID:
			stop_motor(MOTOR_RIGHT);
			break;

		default:
			return write_reply(reply_buf, INVALID_STOP);
	}

	return write_reply(reply_buf, SUCCESS);
}

static uint16_t app_get_status(char *reply_buf)
{
	size_t pos = 0;
	bool fields_added = try_add_str_field(reply_buf, CMD_BUF_SIZE, "App mode: ", &pos, NULL)
			&& try_add_str_field(reply_buf, CMD_BUF_SIZE, app_mode_desc, &pos, &group_separator);

	for (uint8_t i = 0; i < MOTOR_COUNT; i++)
	{
		fields_added = fields_added && try_add_str_field(reply_buf, CMD_BUF_SIZE, state.motors[i].desc, &pos, NULL);

		switch (state.app_mode)
		{
			case APP_MODE_VELOCITY:
				fields_added = fields_added
					&& try_add_str_field(reply_buf, CMD_BUF_SIZE, " Target rpm: ", &pos, NULL)
					&& try_add_float_field(reply_buf, CMD_BUF_SIZE, state.vel_controllers[i].target_rpm, &pos, &item_separator);

				break;

			case APP_MODE_POSITION:
				fields_added = fields_added
					&& try_add_str_field(reply_buf, CMD_BUF_SIZE, " Target pos: ", &pos, NULL)
					&& try_add_int32_field(reply_buf, CMD_BUF_SIZE, state.pos_controllers[i].target_pos, &pos, &item_separator);

				break;

			case APP_MODE_MANUAL:
				fields_added = fields_added
					&& try_add_str_field(reply_buf, CMD_BUF_SIZE, " Pwm: ", &pos, NULL)
					&& try_add_int32_field(reply_buf, CMD_BUF_SIZE, state.motors[i].pwm, &pos, &item_separator);
		}

		fields_added = fields_added
			&& try_add_str_field(reply_buf, CMD_BUF_SIZE, " Current pos: ", &pos, NULL)
			&& try_add_int32_field(reply_buf, CMD_BUF_SIZE, state.pos_controllers[i].current_pos, &pos, &item_separator)
			&& try_add_str_field(reply_buf, CMD_BUF_SIZE, " RPM: ", &pos, NULL)
			&& try_add_float_field(reply_buf, CMD_BUF_SIZE, state.vel_controllers[i].current_rpm, &pos, &group_separator);
	}
	fields_added = fields_added && try_add_str_field(reply_buf, CMD_BUF_SIZE, "\n", &pos, NULL);

	return fields_added ? (uint16_t)pos : 0;
}

static uint16_t app_execute_command(command_t *command, char *reply_buf)
{
	uint16_t size = 0;
	switch (command->type)
	{
		case COMMAND_DRIVE:
			size = execute_drive_cmd(command, reply_buf);
			break;

		case COMMAND_INVALID_DRIVE:
			size = write_reply(reply_buf, INVALID_DRIVE);
			break;

		case COMMAND_PWM:
			size = execute_pwm_cmd(command, reply_buf);
			break;

		case COMMAND_INVALID_PWM:
			size = write_reply(reply_buf, INVALID_PWM);
			break;

		case COMMAND_VEL:
			size = execute_vel_cmd(command, reply_buf);
			break;

		case COMMAND_INVALID_VEL:
			size = write_reply(reply_buf, INVALID_VEL);
			break;

		case COMMAND_POS:
			size = execute_pos_cmd(command, reply_buf);
			break;

		case COMMAND_INVALID_POS:
			size = write_reply(reply_buf, INVALID_POS);
			break;

		case COMMAND_STOP:
			size = execute_stop_cmd(command, reply_buf);
			break;

		case COMMAND_INVALID_STOP:
			size = write_reply(reply_buf, INVALID_STOP);
			break;

		case COMMAND_STATUS:
			size = app_get_status(reply_buf);
			break;

		case COMMAND_INVALID_STATUS:
			size = write_reply(reply_buf, INVALID_STATUS);
			break;

		case COMMAND_ODOM_RESET:
			odometry_reset(&state.odometry);
			size = write_reply(reply_buf, SUCCESS);
			break;

		case COMMAND_INVALID_ODOM_RESET:
			size = write_reply(reply_buf, INVALID_ODOM_RESET);
			break;

		case COMMAND_UNKNOWN:
			size = write_reply(reply_buf, UNKNOWN);
			break;

		case COMMAND_NONE:
			size = write_reply(reply_buf, NONE);
			break;
	}
	return size;
}

uint16_t app_process_command(const char *read_buf, uint16_t received_len, char *reply_buf)
{
	_Static_assert(APP_REPLY_BUF_SIZE >= 400, "APP_REPLY_BUF_SIZE too small for worst case");
	_Static_assert(CMD_BUF_SIZE >= 128, "CMD_BUF_SIZE too small for STATUS reply");

	if (reply_buf == NULL || read_buf == NULL)
		return 0;

	uint16_t entire_reply_len = write_reply(reply_buf, APP_REPLY_PREFIX); // Reply prefix

	reader_status status = reader_read(read_buf, received_len);
	if (status == READER_ERR_CMD_TOO_LONG)
	{
		entire_reply_len += write_reply(reply_buf + entire_reply_len, READER_CMD_TOO_LONG);
	}
	else if (status == READER_ERR_RING_OVERFLOW)
	{
		entire_reply_len += write_reply(reply_buf + entire_reply_len, READER_RING_OVERFLOW);
	}
	else
	{
		entire_reply_len = 0;
		reader_raw_cmd raw_cmd;
		while(reader_try_get_command(&raw_cmd))
		{
			command_t command = parse(raw_cmd.cmd);
			uint16_t cmd_reply_len = app_execute_command(&command, cmd_buf);

			// Discard oversized reply. Extra 3 bytes for prefix and \0
			if (cmd_reply_len == 0 || entire_reply_len + cmd_reply_len + 3 > APP_REPLY_BUF_SIZE)
				break;

			entire_reply_len += write_reply(reply_buf + entire_reply_len, APP_REPLY_PREFIX);
			entire_reply_len += write_reply(reply_buf + entire_reply_len, cmd_buf);
		}
	}

	return entire_reply_len;
}

void app_init(const motor_t * left_motor, const motor_t * right_motor, const enc_t * left_enc, const enc_t * right_enc)
{
	state.motors[MOTOR_LEFT] = *left_motor;
	state.motors[MOTOR_RIGHT] = *right_motor;
	state.encoders[MOTOR_LEFT] = *left_enc;
	state.encoders[MOTOR_RIGHT] = *right_enc;

	for (uint8_t i = 0; i < MOTOR_COUNT; i++)
	{
		encoder_init(&state.encoders[i]);
		motor_init(&state.motors[i]);

		estimator_init(&state.estimators[i], encoder_get_position(&state.encoders[i]));
		vel_controller_init(&state.vel_controllers[i]);
		pos_controller_init(&state.pos_controllers[i]);
	}

	odometry_init(&state.odometry, encoder_get_position(&state.encoders[MOTOR_LEFT]), encoder_get_position(&state.encoders[MOTOR_RIGHT]));
}

void app_do_control_action(void) // ISR context
{
	for (uint8_t i = 0; i < MOTOR_COUNT; i++)
	{
		state.pos_controllers[i].current_pos = encoder_get_position(&state.encoders[i]);
		state.vel_controllers[i].current_rpm = state.estimators[i].rpm_t;

	    if (state.app_mode == APP_MODE_VELOCITY)
	    {
	        state.motors[i].pwm = vel_controller_calc_control_value(&state.vel_controllers[i]);
	        motor_set_pwm(&state.motors[i]);
	    }
	    else if (state.app_mode == APP_MODE_POSITION)
	    {
	    	state.vel_controllers[i].target_rpm = pos_controller_calc_control_value(&state.pos_controllers[i]);
	    	state.motors[i].pwm = vel_controller_calc_control_value(&state.vel_controllers[i]);
	        motor_set_pwm(&state.motors[i]);
	    }
	}
}

void app_run_t_method(motor_id_t motor_id, uint32_t cpu_cycles, uint32_t now) // ISR context
{
	estimator_update_t(&state.estimators[motor_id], cpu_cycles, encoder_get_position(&state.encoders[motor_id]), now);
}

void app_reader_reset(void)
{
	reader_reset();
}

void app_try_reset_t_method(motor_id_t motor_id, uint32_t now) // ISR context
{
	estimator_try_reset_t_method(&state.estimators[motor_id], now, encoder_get_position(&state.encoders[motor_id]));
}

uint16_t app_get_telemetry(char *telemetry_buf, uint32_t now)
{
	__disable_irq();
	telemetry_t telemetry = {
			.odom_x = state.odometry.x,
			.odom_y = state.odometry.y,
			.odom_theta = state.odometry.theta,
			.bat_voltage = state.bat_voltage
	};
	for (uint8_t i = 0; i < MOTOR_COUNT; i++)
	{
		telemetry.drives[i].target_rpm = state.vel_controllers[i].target_rpm;
		telemetry.drives[i].current_rpm = state.vel_controllers[i].current_rpm;
		telemetry.drives[i].vel_error = state.vel_controllers[i].error;
		telemetry.drives[i].vel_p = state.vel_controllers[i].p;
		telemetry.drives[i].vel_i = state.vel_controllers[i].i;
		telemetry.drives[i].vel_d = state.vel_controllers[i].d;
		telemetry.drives[i].vel_uff = state.vel_controllers[i].uff;
		telemetry.drives[i].target_pos = state.pos_controllers[i].target_pos;
		telemetry.drives[i].current_pos = state.pos_controllers[i].current_pos;
		telemetry.drives[i].pos_error = state.pos_controllers[i].error;
		telemetry.drives[i].pwm = state.motors[i].pwm;
	}
	__enable_irq();

	return telemetry_get_data(&telemetry, telemetry_buf, now);
}

void app_do_silence_action()
{
	for (uint8_t i = 0; i < MOTOR_COUNT; i++)
	{
		vel_controller_reset(&state.vel_controllers[i]);
		pos_controller_init(&state.pos_controllers[i]);
		motor_init(&state.motors[i]);
	}
	set_app_mode(APP_MODE_MANUAL); // Safety
}

void app_calc_v_bat(const battery_t *b)
{
	state.bat_voltage = battery_calc_v(b);
}

void app_calc_odometry()
{
	odometry_update(&state.odometry, encoder_get_position(&state.encoders[MOTOR_LEFT]),  encoder_get_position(&state.encoders[MOTOR_RIGHT]));
}

