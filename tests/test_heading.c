// Unit tests for src/app/heading.c, run on PC (gcc), no hardware needed.

#include "heading.h"
#include "unity/unity.h"

static heading_t h;

void setUp(void)
{
    heading_init(&h);
}

void tearDown(void)
{
}

static void test_bias_is_average_of_samples(void)
{
    heading_cal_add(&h, 10);
    heading_cal_add(&h, 20);
    heading_cal_add(&h, 30);
    heading_cal_finish(&h);

    TEST_ASSERT_FLOAT_WITHIN(0.001f, 20.0f, h.bias);
}

static void test_standing_still_gives_no_angle(void)
{
    // bias 20: a reading of 20 means "not turning"
    heading_cal_add(&h, 20);
    heading_cal_finish(&h);

    for (int i = 0; i < 1000; i++) {
        heading_update(&h, 20, 0.01f);
    }
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, heading_get_deg(&h));
}

static void test_90_deg_per_s_for_1_s_gives_90_deg(void)
{
    heading_cal_finish(&h); // bias 0

    // 90 deg/s = 90 * 131 = 11790 raw units, 100 steps of 10 ms = 1 s
    for (int i = 0; i < 100; i++) {
        heading_update(&h, 11790, 0.01f);
    }
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 90.0f, heading_get_deg(&h));
}

static void test_bias_is_removed_while_turning(void)
{
    heading_cal_add(&h, 50); // bias 50
    heading_cal_finish(&h);

    // 11790 + 50: the same 90 deg/s, plus the bias
    for (int i = 0; i < 100; i++) {
        heading_update(&h, 11840, 0.01f);
    }
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 90.0f, heading_get_deg(&h));
}

static void test_turning_right_gives_negative_angle(void)
{
    heading_cal_finish(&h);
    for (int i = 0; i < 100; i++) {
        heading_update(&h, -11790, 0.01f);
    }
    TEST_ASSERT_FLOAT_WITHIN(0.1f, -90.0f, heading_get_deg(&h));
}

static void test_reset_sets_angle_to_zero_and_keeps_bias(void)
{
    heading_cal_add(&h, 40);
    heading_cal_finish(&h);
    heading_update(&h, 3000, 0.1f);

    heading_reset(&h);

    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, heading_get_deg(&h));
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 40.0f, h.bias);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_bias_is_average_of_samples);
    RUN_TEST(test_standing_still_gives_no_angle);
    RUN_TEST(test_90_deg_per_s_for_1_s_gives_90_deg);
    RUN_TEST(test_bias_is_removed_while_turning);
    RUN_TEST(test_turning_right_gives_negative_angle);
    RUN_TEST(test_reset_sets_angle_to_zero_and_keeps_bias);
    return UNITY_END();
}