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

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_no_error_gives_no_correction);
    RUN_TEST(test_drifted_left_corrects_right);
    RUN_TEST(test_drifted_right_corrects_left);
    RUN_TEST(test_correction_is_limited);
    RUN_TEST(test_works_for_any_hold_angle);
    return UNITY_END();
}