#ifndef APP_H
#define APP_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include "battery.h"
#include "motor.h"
#include "encoder.h"
#include "estimator.h"
#include "vel_controller.h"
#include "pos_controller.h"
#include "odometry.h"

#define RX_BUF_SIZE 64 // Must be several MAX_CMD_LENGTH
#define MAX_CMD_LENGTH 18 // "POS 1 -2147483648" plus '\0' char
#define TELEMETRY_BUF_SIZE 160
#define APP_REPLY_BUF_SIZE 400
#define UART_MAX_SILENCE_DURATION_MS 60000
#define TELEMETRY_INTERVAL_MS 50
#define BATTERY_CHECK_INTERVAL_MS 500
#define DELTA_TIME_SEC 0.01f // controller and estimator freq
#define MIN_MOTOR_RPM 9.0f
#define MAX_PWM 255
#define MIN_PWM -255
#define MAX_RPM 95
#define MIN_RPM -95

typedef enum
{
	MOTOR_LEFT = 0,
	MOTOR_RIGHT = 1,
	MOTOR_COUNT = 2
} motor_id_t;

typedef enum
{
	MOTOR_BOTH_PROTO_ID = 0,
	MOTOR_LEFT_PROTO_ID = 1,
	MOTOR_RIGHT_PROTO_ID = 2
} motor_proto_id_t;

typedef enum
{
	COMMAND_DRIVE,
    COMMAND_PWM,
	COMMAND_VEL,
	COMMAND_POS,
    COMMAND_STOP,
    COMMAND_STATUS,
	COMMAND_ODOM_RESET,
	COMMAND_INVALID_DRIVE,
    COMMAND_INVALID_PWM,
	COMMAND_INVALID_VEL,
	COMMAND_INVALID_POS,
    COMMAND_INVALID_STOP,
    COMMAND_INVALID_STATUS,
	COMMAND_INVALID_ODOM_RESET,
    COMMAND_UNKNOWN,
    COMMAND_NONE
} command_type_t;

typedef struct
{
	command_type_t type;
	int32_t m_number;
	int32_t m_pwm;
	int32_t m_velocity;
	int32_t m_position;
	float r_line_speed;
	float r_ang_speed;
} command_t;

typedef enum
{
	APP_MODE_VELOCITY,
	APP_MODE_POSITION,
	APP_MODE_MANUAL,
} app_mode_t;

typedef struct
{
	app_mode_t app_mode;
	estimator_t estimators[MOTOR_COUNT];
	vel_controller_t vel_controllers[MOTOR_COUNT];
	pos_controller_t pos_controllers[MOTOR_COUNT];
	motor_t motors[MOTOR_COUNT];
	enc_t encoders[MOTOR_COUNT];
	odometry_t odometry;
	float bat_voltage;
} app_state_t;

uint16_t app_process_command(const char *read_buf, uint16_t received_len, char *reply_buf);
void app_init(const motor_t * mot1, const motor_t * mot2, const enc_t * enc1, const enc_t * enc2);
void app_do_control_action(void);
uint16_t app_get_telemetry(char *telemetry_buf, uint32_t now);
void app_do_silence_action();
void app_run_t_method(motor_id_t motor_id, uint32_t cpu_cycles, uint32_t now);
void app_reader_reset(void);
void app_try_reset_t_method(motor_id_t motor_id, uint32_t now);
void app_calc_v_bat(const battery_t *b);
void app_calc_odometry(void);


#ifdef __cplusplus
}
#endif

#endif
