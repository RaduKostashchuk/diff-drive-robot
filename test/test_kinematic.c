#include "unity.h"
#include "unity_fixture.h"
#include "kinematic.h"
#include "robot_config.h"
#include <stdint.h>

TEST_GROUP(Kinematic);

TEST_SETUP(Kinematic) {}

TEST_TEAR_DOWN(Kinematic) {}

TEST(Kinematic, test_zero_input)
{
	kinematic_inv_t out_params;
	kinematic_calc_inverse(0.0f, 0.0f,  &out_params);
	TEST_ASSERT_EQUAL_FLOAT(0.0f, out_params.right_wheel_rpm);
	TEST_ASSERT_EQUAL_FLOAT(0.0f, out_params.left_wheel_rpm);
	TEST_ASSERT_TRUE(out_params.status == OK);
}

TEST(Kinematic, test_straight_forward)
{
	kinematic_inv_t out_params;
	kinematic_calc_inverse(ROBOT_MAX_LINE_SPEED * 0.8f, 0.0f,  &out_params);
	TEST_ASSERT_EQUAL_FLOAT(out_params.left_wheel_rpm, out_params.right_wheel_rpm);
	TEST_ASSERT_TRUE(out_params.left_wheel_rpm > 0);
	TEST_ASSERT_TRUE(out_params.status == OK);
}

TEST(Kinematic, test_straight_backward)
{
	kinematic_inv_t out_params;
	kinematic_calc_inverse(-ROBOT_MAX_LINE_SPEED * 0.8f, 0.0f,  &out_params);
	TEST_ASSERT_EQUAL_FLOAT(out_params.left_wheel_rpm, out_params.right_wheel_rpm);
	TEST_ASSERT_TRUE(out_params.left_wheel_rpm < 0);
	TEST_ASSERT_TRUE(out_params.status == OK);
}

TEST(Kinematic, test_spin_counter_clockwise)
{
	kinematic_inv_t out_params;
	kinematic_calc_inverse(0.0f, ROBOT_MAX_ANG_SPEED * 0.8f,  &out_params);
	TEST_ASSERT_EQUAL_FLOAT(out_params.left_wheel_rpm, -out_params.right_wheel_rpm);
	TEST_ASSERT_TRUE(out_params.status == OK);
}

TEST(Kinematic, test_spin_clockwise)
{
	kinematic_inv_t out_params;
	kinematic_calc_inverse(0.0f, -ROBOT_MAX_ANG_SPEED * 0.8f,  &out_params);
	TEST_ASSERT_EQUAL_FLOAT(out_params.left_wheel_rpm, -out_params.right_wheel_rpm);
	TEST_ASSERT_TRUE(out_params.status == OK);
}

TEST(Kinematic, test_clamp_straight_move)
{
	kinematic_inv_t out_params;
	kinematic_calc_inverse(ROBOT_MAX_LINE_SPEED + 1.0f, 0.0f,  &out_params);
	TEST_ASSERT_EQUAL_FLOAT(out_params.left_wheel_rpm, out_params.right_wheel_rpm);
	TEST_ASSERT_EQUAL_FLOAT(out_params.left_wheel_rpm, MAX_WHEEL_RPM);
	TEST_ASSERT_TRUE(out_params.status == CLAMPED);
}

TEST(Kinematic, test_clamp_arc_move)
{
	kinematic_inv_t out_params;
	float init_line_speed = ROBOT_MAX_LINE_SPEED + 1.0f;
	float init_ang_speed = ROBOT_MAX_ANG_SPEED * 0.3f;
	float init_scale = init_line_speed / init_ang_speed;
	kinematic_calc_inverse(init_line_speed, init_ang_speed,  &out_params);
	float result_line_speed = (out_params.right_wheel_rpm + out_params.left_wheel_rpm) / 2.0f;
	float result_ang_speed = (out_params.right_wheel_rpm - out_params.left_wheel_rpm) / WHEEL_BASE;
	float result_scale = result_line_speed / result_ang_speed;
	TEST_ASSERT_EQUAL_FLOAT(init_scale, result_scale);
	TEST_ASSERT_EQUAL_FLOAT(MAX_WHEEL_RPM, out_params.right_wheel_rpm);
	TEST_ASSERT_TRUE(out_params.left_wheel_rpm < out_params.right_wheel_rpm);
	TEST_ASSERT_TRUE(out_params.status == CLAMPED);
}

TEST(Kinematic, test_both_wheels_deadband)
{
	kinematic_inv_t out_params;
	kinematic_calc_inverse(ROBOT_MIN_LINE_SPEED - 0.01f, 0.0f,  &out_params);
	TEST_ASSERT_EQUAL_FLOAT(out_params.left_wheel_rpm, out_params.right_wheel_rpm);
	TEST_ASSERT_EQUAL_FLOAT(out_params.left_wheel_rpm, 0.0f);
	TEST_ASSERT_TRUE(out_params.status == DEADBAND);
}

TEST(Kinematic, test_right_wheel_deadband)
{
	kinematic_inv_t out_params;
	kinematic_calc_inverse(ROBOT_MIN_LINE_SPEED, -ROBOT_MAX_ANG_SPEED * 0.01f,  &out_params);
	TEST_ASSERT_TRUE(out_params.left_wheel_rpm > 0.0f);
	TEST_ASSERT_EQUAL_FLOAT(out_params.right_wheel_rpm, 0.0f);
	TEST_ASSERT_TRUE(out_params.status == DEADBAND);
}

TEST(Kinematic, test_min_speed_no_deadband)
{
	kinematic_inv_t out_params;
	kinematic_calc_inverse(ROBOT_MIN_LINE_SPEED, 0,  &out_params);
	TEST_ASSERT_TRUE(out_params.left_wheel_rpm > 0.0f);
	TEST_ASSERT_TRUE(out_params.right_wheel_rpm > 0.0f);
	TEST_ASSERT_TRUE(out_params.status == OK);
}

TEST(Kinematic, test_clamp_deadband)
{
	kinematic_inv_t out_params;
	kinematic_calc_inverse(ROBOT_MAX_LINE_SPEED, ROBOT_MAX_ANG_SPEED - 0.2f,  &out_params);
	TEST_ASSERT_TRUE(out_params.left_wheel_rpm == 0.0f);
	TEST_ASSERT_TRUE(out_params.right_wheel_rpm == MAX_WHEEL_RPM);
	TEST_ASSERT_TRUE(out_params.status == CLAMPED_DEADBAND);
}

TEST(Kinematic, test_roundtrip)
{
	kinematic_inv_t inv_out_params;
	float init_line_speed = ROBOT_MAX_LINE_SPEED * 0.5f;
	float init_ang_speed = ROBOT_MAX_ANG_SPEED * 0.01f;
	kinematic_calc_inverse(init_line_speed, init_ang_speed,  &inv_out_params);
	TEST_ASSERT_TRUE(inv_out_params.status == OK);

	kinematic_fwd_t fwd_out_params;
	kinematic_calc_forward(inv_out_params.left_wheel_rpm, inv_out_params.right_wheel_rpm, &fwd_out_params);

	TEST_ASSERT_EQUAL_FLOAT(init_line_speed, fwd_out_params.linear_speed);
	TEST_ASSERT_EQUAL_FLOAT(init_ang_speed, fwd_out_params.angular_speed);
}

TEST_GROUP_RUNNER(Kinematic)
{
	RUN_TEST_CASE(Kinematic, test_zero_input);
	RUN_TEST_CASE(Kinematic, test_straight_forward);
	RUN_TEST_CASE(Kinematic, test_straight_backward);
	RUN_TEST_CASE(Kinematic, test_spin_counter_clockwise);
	RUN_TEST_CASE(Kinematic, test_spin_clockwise);
	RUN_TEST_CASE(Kinematic, test_clamp_straight_move);
	RUN_TEST_CASE(Kinematic, test_clamp_arc_move);
	RUN_TEST_CASE(Kinematic, test_both_wheels_deadband);
	RUN_TEST_CASE(Kinematic, test_right_wheel_deadband);
	RUN_TEST_CASE(Kinematic, test_min_speed_no_deadband);
	RUN_TEST_CASE(Kinematic, test_clamp_deadband);
	RUN_TEST_CASE(Kinematic, test_roundtrip);
}
