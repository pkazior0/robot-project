// Unit tests for src/app/steer.c, run on PC (gcc)
#include "steer.h"
#include "unity/unity.h"

void setUp(void)
{
}

void tearDown(void)
{
}

static void test_no_error_gives_no_correction(void)
{
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, steer_correction(30.0f, 30.0f));
}

static void test_drifted_left_corrects_right(void)
{
    // robot turned 3 deg to the left (+): correction must turn right (-)
    TEST_ASSERT_FLOAT_WITHIN(0.001f, -3.0f * STEER_KP, steer_correction(0.0f, 3.0f));
}

static void test_drifted_right_corrects_left(void)
{
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 3.0f * STEER_KP, steer_correction(0.0f, -3.0f));
}

static void test_correction_is_limited(void)
{
    TEST_ASSERT_FLOAT_WITHIN(0.001f, STEER_MAX_RPM, steer_correction(90.0f, 0.0f));
    TEST_ASSERT_FLOAT_WITHIN(0.001f, -STEER_MAX_RPM, steer_correction(-90.0f, 0.0f));
}

static void test_works_for_any_hold_angle(void)
{
    // holding 45 deg, robot at 47 deg: the same as holding 0 and being at 2
    TEST_ASSERT_FLOAT_WITHIN(0.001f, steer_correction(0.0f, 2.0f), steer_correction(45.0f, 47.0f));
}

// turning steering
static void test_turn_far_left_is_max_speed(void)
{
    TEST_ASSERT_FLOAT_WITHIN(0.001f, TURN_MAX_RPM, turn_speed(90.0f, 0.0f));
}

static void test_turn_far_right_is_max_speed_backwards(void)
{
    TEST_ASSERT_FLOAT_WITHIN(0.001f, -TURN_MAX_RPM, turn_speed(-90.0f, 0.0f));
}

static void test_turn_middle_is_proportional(void)
{
    // pick an angle that gives a speed halfway between MIN and MAX,
    // so the test works for any tuning of TURN_KP / MIN / MAX
    const float middle_rpm = (TURN_MIN_RPM + TURN_MAX_RPM) / 2.0f;
    const float angle = middle_rpm / TURN_KP;

    TEST_ASSERT_FLOAT_WITHIN(0.01f, TURN_KP * angle, turn_speed(angle, 0.0f));
}

static void test_turn_close_is_min_speed(void)
{
    TEST_ASSERT_FLOAT_WITHIN(0.001f, TURN_MIN_RPM, turn_speed(5.0f, 0.0f));
    TEST_ASSERT_FLOAT_WITHIN(0.001f, -TURN_MIN_RPM, turn_speed(-5.0f, 0.0f));
}

static void test_turn_done_left(void)
{
    TEST_ASSERT_FALSE(turn_done(90.0f, 80.0f, true)); // 10 deg left to go
    TEST_ASSERT_TRUE(turn_done(90.0f, 89.0f, true)); // close enough
    TEST_ASSERT_TRUE(turn_done(90.0f, 95.0f, true)); // already past
}

static void test_turn_done_right(void)
{
    TEST_ASSERT_FALSE(turn_done(-90.0f, -80.0f, false));
    TEST_ASSERT_TRUE(turn_done(-90.0f, -89.0f, false));
    TEST_ASSERT_TRUE(turn_done(-90.0f, -95.0f, false));
}

int main(void)
{
    UNITY_BEGIN();

    RUN_TEST(test_no_error_gives_no_correction);
    RUN_TEST(test_drifted_left_corrects_right);
    RUN_TEST(test_drifted_right_corrects_left);
    RUN_TEST(test_correction_is_limited);
    RUN_TEST(test_works_for_any_hold_angle);
    RUN_TEST(test_turn_far_left_is_max_speed);
    RUN_TEST(test_turn_far_right_is_max_speed_backwards);
    RUN_TEST(test_turn_middle_is_proportional);
    RUN_TEST(test_turn_close_is_min_speed);
    RUN_TEST(test_turn_done_left);
    RUN_TEST(test_turn_done_right);
    
    return UNITY_END();
}