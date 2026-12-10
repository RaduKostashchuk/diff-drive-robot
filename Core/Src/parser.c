#include <string.h>
#include <stdlib.h>
#include <stdbool.h>
#include <math.h>
#include "app.h"
#include <errno.h>
#define MAX_CMD_PARTS 3
#define DRIVE "DRIVE"
#define DRIVE_LEN (sizeof(DRIVE) - 1)
#define PWM "PWM"
#define PWM_LEN (sizeof(PWM) - 1)
#define VEL "VEL"
#define VEL_LEN (sizeof(VEL) - 1)
#define POS "POS"
#define POS_LEN (sizeof(POS) - 1)
#define STOP "STOP"
#define STOP_LEN (sizeof(STOP) - 1)
#define STATUS "STATUS"
#define STATUS_LEN (sizeof(STATUS) - 1)
#define ODOM_RESET "ODOM_RESET"
#define ODOM_RESET_LEN (sizeof(ODOM_RESET) - 1)

typedef struct
{
  char content[MAX_CMD_LENGTH];
  size_t length;
} Token;

static void tokenize(Token *tokens, size_t *tokenCount, const char *raw_cmd);
static void parse_drive_cmd(Token *tokens, size_t tokenCount, command_t *command);
static void parse_pwm_cmd(Token *tokens, size_t tokenCount, command_t *command);
static void parse_vel_cmd(Token *tokens, size_t tokenCount, command_t *command);
static void parse_pos_cmd(Token *tokens, size_t tokenCount, command_t *command);
static void parse_stop_cmd(Token *tokens, size_t tokenCount, command_t *command);
static bool try_get_second_third_int_args(uint8_t cmd_len, Token *tokens, size_t tokenCount, int32_t *second, int32_t *third);
static bool try_get_second_third_float_args(uint8_t cmd_len, Token *tokens, size_t token_count, float *second, float *third);
static bool try_get_int32(const char *arg, int32_t *number);
static bool try_get_float(const char *arg, float *number);

command_t parse(const char *raw_cmd)
{
  Token tokens[MAX_CMD_PARTS] = {0};
  size_t token_count = 0;
  tokenize(tokens, &token_count, raw_cmd);

  command_t command = {
		.type = COMMAND_UNKNOWN,
		.m_number = 0,
		.m_pwm = 0,
		.m_velocity = 0,
		.m_position = 0,
		.r_line_speed = 0.0f,
		.r_ang_speed = 0.0f,
  };

  if (strcmp((const char *)tokens[0].content, DRIVE) == 0)
	parse_drive_cmd(tokens, token_count, &command);
  if (strcmp((const char *)tokens[0].content, PWM) == 0)
	parse_pwm_cmd(tokens, token_count, &command);
  else if (strcmp((const char *)tokens[0].content, VEL) == 0)
	parse_vel_cmd(tokens, token_count, &command);
  else if (strcmp((const char *)tokens[0].content, POS) == 0)
	parse_pos_cmd(tokens, token_count, &command);
  else if (strcmp((const char *)tokens[0].content, STOP) == 0)
	parse_stop_cmd(tokens, token_count, &command);
  else if (strcmp((const char *)tokens[0].content, STATUS) == 0)
	command.type = token_count == 1 && tokens[0].length == STATUS_LEN ? COMMAND_STATUS : COMMAND_INVALID_STATUS;
  else if (strcmp((const char *)tokens[0].content, ODOM_RESET) == 0)
	command.type = token_count == 1 && tokens[0].length == ODOM_RESET_LEN ? COMMAND_ODOM_RESET : COMMAND_INVALID_ODOM_RESET;

  return command;
}

static void tokenize(Token *tokens, size_t *token_count, const char *raw_cmd)
{
	size_t i = 0;
	*token_count = 0;
	bool is_prev_space = false;

	while (*raw_cmd == ' ')
		raw_cmd++;

	while (*raw_cmd != '\0')
	{
		if (*raw_cmd == ' ' && !is_prev_space)
		{
			(*tokens).content[i] = '\0';
			tokens++;
			i = 0;
			is_prev_space = true;
		}
		else if (*raw_cmd != ' ')
		{
			if (i == 0)
			  (*token_count)++;

			if (*token_count > MAX_CMD_PARTS)
				return;

			if (i < MAX_CMD_LENGTH - 1)
			{
				(*tokens).content[i++] = *raw_cmd;
				(*tokens).length = i;
			}
			is_prev_space = false;
		}
		raw_cmd++;
	}

	if (*token_count != 0 && !is_prev_space)
		(*tokens).content[i] = '\0';
}

static void parse_drive_cmd(Token *tokens, size_t token_count, command_t *command)
{
	command->type = COMMAND_INVALID_DRIVE;

	float line_speed = 0;
	float ang_speed = 0;
	if (!try_get_second_third_float_args(DRIVE_LEN, tokens, token_count, &line_speed, &ang_speed))
		return;

	command->r_line_speed = line_speed;
	command->r_ang_speed = ang_speed;
	command->type = COMMAND_DRIVE;
}

static void parse_pwm_cmd(Token *tokens, size_t token_count, command_t *command)
{
	command->type = COMMAND_INVALID_PWM;

	int32_t motor_number = 0;
	int32_t pwm = 0;
	if (!try_get_second_third_int_args(PWM_LEN, tokens, token_count, &motor_number, &pwm))
		return;

	command->m_number = motor_number;
	command->type = COMMAND_PWM;
	command->m_pwm = pwm;
}

static void parse_vel_cmd(Token *tokens, size_t token_count, command_t *command)
{
	command->type = COMMAND_INVALID_VEL;

	int32_t motor_number = 0;
	int32_t velocity = 0;
	if (!try_get_second_third_int_args(VEL_LEN, tokens, token_count, &motor_number, &velocity))
		return;

	command->m_number = motor_number;
	command->type = COMMAND_VEL;
	command->m_velocity = velocity;
}

static void parse_pos_cmd(Token *tokens, size_t token_count, command_t *command)
{
	command->type = COMMAND_INVALID_POS;

	int32_t motor_number = 0;
	int32_t position = 0;
	if (!try_get_second_third_int_args(POS_LEN, tokens, token_count, &motor_number, &position))
		return;

	command->m_number = motor_number;
	command->type = COMMAND_POS;
	command->m_position = position;
}

static void parse_stop_cmd(Token *tokens, size_t token_count, command_t *command)
{
  command->type = COMMAND_INVALID_STOP;
  if (token_count > 2 || (*tokens).length != STOP_LEN)
	return;

  Token * secondArg = tokens + 1;
  int32_t motor_number = 0;
  if ((*secondArg).length == 0)
  {
	command->type = COMMAND_STOP;
  }
  else if (try_get_int32((*secondArg).content, &motor_number) && motor_number > 0)
  {
	command->type = COMMAND_STOP;
	command->m_number = (uint8_t)motor_number;
  }
}

static bool try_get_second_third_int_args(uint8_t cmd_len, Token *tokens, size_t token_count, int32_t *second, int32_t *third)
{
	if (token_count != 3 || (*tokens).length != cmd_len || (*(tokens + 2)).length == 0)
		return false;

	if (!try_get_int32(tokens[1].content, second))
		return false;

	return try_get_int32(tokens[2].content, third);
}

static bool try_get_int32(const char *arg, int32_t *number)
{
	if (arg == NULL || number == NULL)
		return false;

	char *end;
	errno = 0;

	long value = strtol(arg, &end, 10);

	if (end == arg || *end != '\0') // no numbers
		return false;

	if (errno == ERANGE) // overflow
		return false;

	if (value < INT32_MIN || value > INT32_MAX)
		return false;

	*number = (int32_t)value;
	return true;
}

static bool try_get_second_third_float_args(uint8_t cmd_len, Token *tokens, size_t token_count, float *second, float *third)
{
	if (token_count != 3 || (*tokens).length != cmd_len || (*(tokens + 2)).length == 0)
		return false;

	if (!try_get_float(tokens[1].content, second))
		return false;

	return try_get_float(tokens[2].content, third);
}

static bool try_get_float(const char *arg, float *number)
{
	if (arg == NULL || number == NULL)
		return false;

	char *end;
	errno = 0;

	*number = strtof(arg, &end);

	if (end == arg || *end != '\0') // no numbers or trailing garbage
		return false;

    if (!isfinite(*number)) // NaN or ±inf
    {
        return false;
    }

	return true;
}
