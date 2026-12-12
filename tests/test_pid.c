// Unit tests for src/drivers/pid.c, run on PC (gcc)
// make test

#include "pid.h"
#include "unity/unity.h"

static pid_ctrl_t pid;

// Runs before every test: a fresh controller with known settings
void setUp(void)
{
    pid.kp = 2.0f;
    pid.ki = 0.0f;
    pid.ff = 300.0f;
    pid.out_min = 0.0f;
    pid.out_max = 900.0f;
    pid.integral = 0.0f;
}

// Runs after every test (unity internal)
void tearDown(void)
{
}

// P part

static void test_no_error_gives_feedforward(void)
{
    float out = pid_update(&pid, 120.0f, 120.0f, 0.05f);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 300.0f, out);
}

static void test_positive_error_adds_kp_times_error(void)
{
    // error = 10 rpm -> 300 + 2 * 10 = 320
    float out = pid_update(&pid, 120.0f, 110.0f, 0.05f);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 320.0f, out);
}

static void test_negative_error_subtracts(void)
{
    // error = -10 rpm -> 300 - 20 = 280
    float out = pid_update(&pid, 120.0f, 130.0f, 0.05f);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 280.0f, out);
}

// output limits

static void test_output_clamped_to_max(void)
{
    // 300 + 2 * 1000 = 2300 -> limited to 900
    float out = pid_update(&pid, 1000.0f, 0.0f, 0.05f);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 900.0f, out);
}

static void test_output_clamped_to_min(void)
{
    // 300 + 2 * (-1000) = -1700 -> limited to 0
    float out = pid_update(&pid, 0.0f, 1000.0f, 0.05f);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, out);
}

// I part

static void test_integral_sums_error_times_dt(void)
{
    pid.ki = 10.0f;

    // error = 2 rpm, dt = 0.1 s, 5 calls -> integral = 5 * 2 * 0.1 = 1.0
    float out = 0.0f;
    for (int i = 0; i < 5; i++) {
        out = pid_update(&pid, 100.0f, 98.0f, 0.1f);
    }

    TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.0f, pid.integral);
    // out = ff + kp * e + ki * integral = 300 + 4 + 10 = 314
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 314.0f, out);
}

static void test_integral_removes_need_for_error(void)
{
    // After integrating, the output stays above ff even when the error is 0:
    // this is what removes the steady-state error of a P controller.
    pid.ki = 10.0f;
    for (int i = 0; i < 5; i++) {
        (void)pid_update(&pid, 100.0f, 98.0f, 0.1f);
    }

    float out = pid_update(&pid, 100.0f, 100.0f, 0.1f);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 310.0f, out); // 300 + 0 + 10 * 1.0
}

static void test_ki_zero_is_pure_p(void)
{
    pid.ki = 0.0f;
    float out = 0.0f;
    for (int i = 0; i < 10; i++) {
        out = pid_update(&pid, 120.0f, 110.0f, 0.05f);
    }
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 320.0f, out);
}

// anti-windup

static void test_no_windup_while_saturated_high(void)
{
    pid.ki = 10.0f;

    // big error for a long time: output is stuck at 900
    for (int i = 0; i < 100; i++) {
        (void)pid_update(&pid, 1000.0f, 0.0f, 0.05f);
    }

    // integral must not grow while the output is saturated
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, pid.integral);
}

static void test_no_windup_while_saturated_low(void)
{
    pid.ki = 10.0f;
    for (int i = 0; i < 100; i++) {
        (void)pid_update(&pid, 0.0f, 1000.0f, 0.05f);
    }
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, pid.integral);
}

static void test_integrates_again_after_saturation(void)
{
    pid.ki = 10.0f;
    for (int i = 0; i < 100; i++) {
        (void)pid_update(&pid, 1000.0f, 0.0f, 0.05f); // saturated
    }

    // back in range: error = 5, dt = 0.1 -> integral = 0.5
    (void)pid_update(&pid, 100.0f, 95.0f, 0.1f);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.5f, pid.integral);
}

// reset

static void test_reset_clears_integral(void)
{
    pid.ki = 10.0f;
    for (int i = 0; i < 5; i++) {
        (void)pid_update(&pid, 100.0f, 98.0f, 0.1f);
    }

    pid_reset(&pid);

    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, pid.integral);
    float out = pid_update(&pid, 100.0f, 100.0f, 0.1f);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 300.0f, out);
}

int main(void)
{
    UNITY_BEGIN();

    RUN_TEST(test_no_error_gives_feedforward);
    RUN_TEST(test_positive_error_adds_kp_times_error);
    RUN_TEST(test_negative_error_subtracts);
    RUN_TEST(test_output_clamped_to_max);
    RUN_TEST(test_output_clamped_to_min);
    RUN_TEST(test_integral_sums_error_times_dt);
    RUN_TEST(test_integral_removes_need_for_error);
    RUN_TEST(test_ki_zero_is_pure_p);
    RUN_TEST(test_no_windup_while_saturated_high);
    RUN_TEST(test_no_windup_while_saturated_low);
    RUN_TEST(test_integrates_again_after_saturation);
    RUN_TEST(test_reset_clears_integral);

    return UNITY_END();
}