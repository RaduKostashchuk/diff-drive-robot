#include "unity.h"
#include "unity_fixture.h"
#include "vel_controller.h"
#include "app.h"
#include <stdint.h>

TEST_GROUP(VelController);

TEST_SETUP(VelController)
{
	vel_controller_t state;
	vel_controller_init(&state);
}

TEST_TEAR_DOWN(VelController) {}

TEST(VelController, test_target_zero)
{
	vel_controller_t state;
	state.target_rpm = 0.0f;
	TEST_ASSERT_EQUAL_INT16(0, vel_controller_calc_control_value(&state));
}

TEST(VelController, test_target_zero_reset_values)
{
	vel_controller_t state;
	state.target_rpm = 20.0f;
	state.current_rpm = 5.0f;
	vel_controller_calc_control_value(&state);

	TEST_ASSERT_NOT_EQUAL_FLOAT(state.i, 0.0f);

	state.target_rpm = 0.0f;
	vel_controller_calc_control_value(&state);

	TEST_ASSERT_EQUAL_FLOAT(state.i, 0.0f);
}

TEST(VelController, test_proportional_positive)
{
	vel_controller_t state;
	state.target_rpm = 20.0f;
	state.current_rpm = 0.0f;

	float error = 20.0f;
	float expected = VEL_KP * error;
	vel_controller_calc_control_value(&state);

	TEST_ASSERT_EQUAL_FLOAT(expected, state.p);
}

TEST(VelController, test_proportional_negative)
{
	vel_controller_t state;
	state.target_rpm = -20.0f;
	state.current_rpm = 0.0f;

	float error = -20.0f;
	float expected = VEL_KP * error;
	vel_controller_calc_control_value(&state);

	TEST_ASSERT_EQUAL_FLOAT(expected, state.p);
}

TEST(VelController, test_saturation_positive)
{
	vel_controller_t state;
	state.target_rpm = MAX_RPM;
	TEST_ASSERT_EQUAL_INT16(MAX_PWM, vel_controller_calc_control_value(&state));
}

TEST(VelController, test_saturation_negative)
{
	vel_controller_t state;
	state.target_rpm = MIN_RPM;
	TEST_ASSERT_EQUAL_INT16(MIN_PWM, vel_controller_calc_control_value(&state));
}

TEST(VelController, test_i_anti_windup_after_accumulation)
{
	vel_controller_t state;
	state.target_rpm = 20.0f;
	state.current_rpm = 5.0f;
	vel_controller_calc_control_value(&state);

	for (int i = 0; i < 10; i++)
	{
		state.current_rpm = 5.0f + i;
		vel_controller_calc_control_value(&state);
	}

	float i_accumulated = state.i;
	TEST_ASSERT_GREATER_THAN_FLOAT(0.0f, i_accumulated);

	state.target_rpm = MAX_RPM; //saturation
	state.current_rpm = 0.0f;
	for (int i = 0; i < 10; i++)
	{
		vel_controller_calc_control_value(&state);
		TEST_ASSERT_EQUAL_FLOAT(i_accumulated, state.i);
	}
}

TEST(VelController, test_i_deadband)
{
	vel_controller_t state;
	state.target_rpm = 80.0f;
	state.current_rpm = 79.0f;
	vel_controller_calc_control_value(&state);

	float i_prev = state.i;

	for (int i = 0; i < 10; i++)
	{
		state.current_rpm = 80.0f + 0.01f * i;
		vel_controller_calc_control_value(&state);
		float i_curr = state.i;
		TEST_ASSERT_EQUAL_FLOAT(i_prev, i_curr);
		i_prev = i_curr;
	}
}

TEST(VelController, test_steady_state_with_accumulated_i)
{
	vel_controller_t state;
	state.target_rpm = 80.0f;
	state.current_rpm = 50.0f;

	for (int i = 0; i < 10; i++)
		vel_controller_calc_control_value(&state);

	TEST_ASSERT_GREATER_THAN_FLOAT(0.0f, state.i);

	state.current_rpm = 80.0f;
	TEST_ASSERT_FLOAT_WITHIN(0.5f, (int)(state.uff + state.i), vel_controller_calc_control_value(&state));
}

TEST(VelController, test_i_normal_accumulation)
{
	vel_controller_t state;
	state.target_rpm = 80.0f;
	state.current_rpm = 70.0f;

	float i_expected = 0.0f;
	for (int8_t i = 0; i < 10; i++)
		i_expected += VEL_KI * 10.0f * DELTA_TIME_SEC;

	for (int8_t i = 0; i < 10; i++)
		vel_controller_calc_control_value(&state);

	TEST_ASSERT_EQUAL_FLOAT(i_expected, state.i);
}

TEST(VelController, test_i_normal_negative_accumulation)
{
	vel_controller_t state;
	state.target_rpm = -80.0f;
	state.current_rpm = -70.0f;

	float i_expected = 0.0f;
	for (int8_t i = 0; i < 10; i++)
		i_expected += VEL_KI * -10.0f * DELTA_TIME_SEC;

	for (int8_t i = 0; i < 10; i++)
		vel_controller_calc_control_value(&state);

	TEST_ASSERT_EQUAL_FLOAT(i_expected, state.i);
}

TEST(VelController, test_floor_positive)
{
	vel_controller_t state;
	state.target_rpm = MIN_MOTOR_RPM;
	TEST_ASSERT_EQUAL_FLOAT(MIN_MOTOR_PWM, vel_controller_calc_control_value(&state));
}

TEST(VelController, test_floor_negative)
{
	vel_controller_t state;
	state.target_rpm = -MIN_MOTOR_RPM;
	TEST_ASSERT_EQUAL_FLOAT(-MIN_MOTOR_PWM, vel_controller_calc_control_value(&state));
}

TEST_GROUP_RUNNER(VelController)
{
	RUN_TEST_CASE(VelController, test_target_zero);
	RUN_TEST_CASE(VelController, test_target_zero_reset_values);
	RUN_TEST_CASE(VelController, test_proportional_positive);
	RUN_TEST_CASE(VelController, test_proportional_negative);
	RUN_TEST_CASE(VelController, test_saturation_positive);
	RUN_TEST_CASE(VelController, test_saturation_negative);
	RUN_TEST_CASE(VelController, test_i_anti_windup_after_accumulation);
	RUN_TEST_CASE(VelController, test_i_deadband);
	RUN_TEST_CASE(VelController, test_steady_state_with_accumulated_i);
	RUN_TEST_CASE(VelController, test_i_normal_accumulation);
	RUN_TEST_CASE(VelController, test_i_normal_negative_accumulation);
	RUN_TEST_CASE(VelController, test_floor_positive);
	RUN_TEST_CASE(VelController, test_floor_negative);
}
