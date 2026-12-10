#include "unity.h"
#include "unity_fixture.h"
#include "odometry.h"
#include "estimator.h"
#include "robot_config.h"
#include <stdint.h>
#include <math.h>

TEST_GROUP(Odometry);

static odometry_t state;

TEST_SETUP(Odometry)
{
	odometry_init(&state, 0, 0);
}

TEST_TEAR_DOWN(Odometry) {}

TEST(Odometry, test_straight_positive)
{
	odometry_update(&state, 1000, 1000);
	TEST_ASSERT_TRUE(state.x > 0.0f);
	TEST_ASSERT_EQUAL_FLOAT(0.0f, state.y);
	TEST_ASSERT_EQUAL_FLOAT(0.0f, state.theta);
}

TEST(Odometry, test_straight_negative)
{
	odometry_update(&state, -1000, -1000);
	TEST_ASSERT_TRUE(state.x < 0.0f);
	TEST_ASSERT_EQUAL_FLOAT(0.0f, state.y);
	TEST_ASSERT_EQUAL_FLOAT(0.0f, state.theta);
}

TEST(Odometry, test_spin_only)
{
	odometry_update(&state, -10, 10);
	TEST_ASSERT_TRUE(state.theta > 0.0f);
	TEST_ASSERT_EQUAL_FLOAT(0.0f, state.x);
	TEST_ASSERT_EQUAL_FLOAT(0.0f, state.y);
}

TEST(Odometry, test_zero_dpos)
{
	odometry_update(&state, 0, 0);
	TEST_ASSERT_EQUAL_FLOAT(0.0f, state.theta);
	TEST_ASSERT_EQUAL_FLOAT(0.0f, state.x);
	TEST_ASSERT_EQUAL_FLOAT(0.0f, state.y);
}

TEST(Odometry, test_odometry_init)
{
	odometry_init(&state, 0, 0);
	TEST_ASSERT_EQUAL_FLOAT(0.0f, state.theta);
	TEST_ASSERT_EQUAL_FLOAT(0.0f, state.x);
	TEST_ASSERT_EQUAL_FLOAT(0.0f, state.y);
	TEST_ASSERT_EQUAL_INT32(0, state.pos_l);
	TEST_ASSERT_EQUAL_INT32(0, state.pos_r);
}

TEST(Odometry, test_odometry_reset)
{
	odometry_update(&state, 1000, 1000);
	odometry_reset(&state);
	TEST_ASSERT_EQUAL_FLOAT(0.0f, state.theta);
	TEST_ASSERT_EQUAL_FLOAT(0.0f, state.x);
	TEST_ASSERT_EQUAL_FLOAT(0.0f, state.y);
	TEST_ASSERT_EQUAL_INT32(1000, state.pos_l);
	TEST_ASSERT_EQUAL_INT32(1000, state.pos_r);
}

TEST(Odometry, test_scale)
{
	odometry_update(&state, 1000, 1000);
	float expected = 1000 * WHEEL_LEN / TICKS_PER_REV;
	TEST_ASSERT_EQUAL_FLOAT(expected, state.x);
}

TEST(Odometry, test_theta_normalizing)
{
	odometry_update(&state, 0, 4 * TICKS_PER_REV * WHEEL_BASE / WHEEL_LEN);
	TEST_ASSERT_TRUE(state.theta < 0.0f);
	TEST_ASSERT_FLOAT_WITHIN(0.01f, -(2 * APP_PI - 4), state.theta);
}

TEST(Odometry, test_arc)
{
	int32_t delta_pos_l = 100;
	int32_t delta_pos_r = 200;
	float delta_l = WHEEL_LEN * (float)delta_pos_l / (float)TICKS_PER_REV;
	float delta_r = WHEEL_LEN * (float)delta_pos_r / (float)TICKS_PER_REV;
	float exp_theta = (delta_r - delta_l) / WHEEL_BASE;
	float delta_s = (delta_r + delta_l) / 2;
	float exp_delta_x = delta_s * cos(exp_theta / 2);
	float exp_delta_y = delta_s * sin(exp_theta / 2);

	odometry_update(&state, delta_pos_l, delta_pos_r);

	TEST_ASSERT_EQUAL_FLOAT(exp_theta, state.theta);
	TEST_ASSERT_EQUAL_FLOAT(exp_delta_x, state.x);
	TEST_ASSERT_EQUAL_FLOAT(exp_delta_y, state.y);
}

TEST_GROUP_RUNNER(Odometry)
{
	RUN_TEST_CASE(Odometry, test_straight_positive);
	RUN_TEST_CASE(Odometry, test_straight_negative);
	RUN_TEST_CASE(Odometry, test_spin_only);
	RUN_TEST_CASE(Odometry, test_zero_dpos);
	RUN_TEST_CASE(Odometry, test_odometry_init);
	RUN_TEST_CASE(Odometry, test_odometry_reset);
	RUN_TEST_CASE(Odometry, test_scale);
	RUN_TEST_CASE(Odometry, test_theta_normalizing);
	RUN_TEST_CASE(Odometry, test_arc);
}

