#include "unity.h"
#include "unity_fixture.h"
#include "pos_controller.h"
#include <stdint.h>

TEST_GROUP(PosController);

TEST_SETUP(PosController)
{
	pos_controller_t state;
	pos_controller_init(&state);
}

TEST_TEAR_DOWN(PosController) {}

TEST(PosController, test_init_clears_target)
{
	pos_controller_t state;
	state.target_pos = 1000;
	state.current_pos = 100;

	pos_controller_calc_control_value(&state);
	pos_controller_init(&state);

	TEST_ASSERT_EQUAL_FLOAT(0, pos_controller_calc_control_value(&state));
	TEST_ASSERT_EQUAL_INT32(0, state.error);
}

TEST(PosController, test_set_target_pos)
{
	pos_controller_t state;
	state.target_pos = 1000;
	state.current_pos = 0;

	pos_controller_calc_control_value(&state);
	TEST_ASSERT_EQUAL_INT32(1000, state.error);
}

TEST(PosController, test_deadband_no_output)
{
	pos_controller_t state;
	state.target_pos = 1000;
	state.current_pos = 1000 - POS_DEADBAND + 1;
	TEST_ASSERT_EQUAL_FLOAT(0, pos_controller_calc_control_value(&state));
}

TEST(PosController, test_proportional_positive)
{
	pos_controller_t state;
	state.target_pos = 1000;
	state.current_pos = 900;
	float expected = POS_KP * 100;
	TEST_ASSERT_EQUAL_INT32(expected, pos_controller_calc_control_value(&state));
}

TEST(PosController, test_proportional_negative)
{
	pos_controller_t state;
	state.target_pos = 1000;
	state.current_pos = 1100;
	float expected = -POS_KP * 100;
	TEST_ASSERT_EQUAL_INT32(expected, pos_controller_calc_control_value(&state));
}

TEST(PosController, test_clamp_positive)
{
	pos_controller_t state;
	state.target_pos = 100000;
	state.current_pos = 0;
	TEST_ASSERT_EQUAL_INT32(POS_CONTROL_MAX_RPM, pos_controller_calc_control_value(&state));
}

TEST(PosController, test_clamp_negative)
{
	pos_controller_t state;
	state.target_pos = 0;
	state.current_pos = 100000;
	TEST_ASSERT_EQUAL_INT32(POS_CONTROL_MIN_RPM, pos_controller_calc_control_value(&state));
}

TEST(PosController, test_direction_reverse)
{
	pos_controller_t state;
	state.target_pos = 100;
	state.current_pos = 0;
	pos_controller_calc_control_value(&state);
	TEST_ASSERT_TRUE(pos_controller_calc_control_value(&state) > 0);

	state.target_pos = 100;
	state.current_pos = 110;
	TEST_ASSERT_TRUE(pos_controller_calc_control_value(&state) < 0);
}

TEST_GROUP_RUNNER(PosController)
{
	RUN_TEST_CASE(PosController, test_init_clears_target);
	RUN_TEST_CASE(PosController, test_set_target_pos);
	RUN_TEST_CASE(PosController, test_deadband_no_output);
	RUN_TEST_CASE(PosController, test_proportional_positive);
	RUN_TEST_CASE(PosController, test_proportional_negative);
	RUN_TEST_CASE(PosController, test_clamp_positive);
	RUN_TEST_CASE(PosController, test_clamp_negative);
	RUN_TEST_CASE(PosController, test_direction_reverse);
}
