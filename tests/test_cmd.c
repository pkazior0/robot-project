// Unit tests for src/app/cmd.c, run on PC
// make test

#include "cmd.h"
#include "unity/unity.h"

static cmd_parser_t parser;

// Runs before every test: a fresh controller with known settings
void setUp(void)
{
    cmd_init(&parser);
}

// Runs after every test (unity internal)
void tearDown(void)
{
}

// function used in every test
// simulating UART in real function
static bool feed_str(const char *s, cmd_t *out)
{
    bool got = false;
    while (*s != '\0') {
        cmd_t tmp;
        if (cmd_feed(&parser, *s, &tmp)) {
            *out = tmp;
            got = true;
        }
        s++;
    }
    return got;
}

// valid commands

static void test_speed_one_value_sets_both_wheels(void)
{
    cmd_t cmd;
    TEST_ASSERT_TRUE(feed_str("v 100\n", &cmd));
    TEST_ASSERT_EQUAL(CMD_SPEED, cmd.type);
    TEST_ASSERT_EQUAL_INT32(100, cmd.l_rpm);
    TEST_ASSERT_EQUAL_INT32(100, cmd.r_rpm);
}

static void test_speed_two_values(void)
{
    cmd_t cmd;
    TEST_ASSERT_TRUE(feed_str("v 120 80\n", &cmd));   // complete line was found
    TEST_ASSERT_EQUAL(CMD_SPEED, cmd.type);           // it is a speed command
    TEST_ASSERT_EQUAL_INT32(120, cmd.l_rpm);          // left = 120
    TEST_ASSERT_EQUAL_INT32(80, cmd.r_rpm);           // right = 80
}

static void test_negative_speed(void)
{
    cmd_t cmd;
    TEST_ASSERT_TRUE(feed_str("v -50 50\n", &cmd));
    TEST_ASSERT_EQUAL(CMD_SPEED, cmd.type);
    TEST_ASSERT_EQUAL_INT32(-50, cmd.l_rpm);
    TEST_ASSERT_EQUAL_INT32(50, cmd.r_rpm);
}

static void test_stop(void)
{
    cmd_t cmd;
    TEST_ASSERT_TRUE(feed_str("s\n", &cmd));
    TEST_ASSERT_EQUAL(CMD_STOP, cmd.type);
}

static void test_cr_lf_line_end(void)
{
    cmd_t cmd;
    TEST_ASSERT_TRUE(feed_str("v 90\r\n", &cmd));
    TEST_ASSERT_EQUAL(CMD_SPEED, cmd.type);
    TEST_ASSERT_EQUAL_INT32(90, cmd.l_rpm);
}

static void test_extra_spaces_are_ok(void)
{
    cmd_t cmd;
    TEST_ASSERT_TRUE(feed_str("  v   70   60  \n", &cmd));
    TEST_ASSERT_EQUAL(CMD_SPEED, cmd.type);
    TEST_ASSERT_EQUAL_INT32(70, cmd.l_rpm);
    TEST_ASSERT_EQUAL_INT32(60, cmd.r_rpm);
}

static void test_two_commands_one_after_another(void)
{
    cmd_t cmd;
    TEST_ASSERT_TRUE(feed_str("v 100\n", &cmd));
    TEST_ASSERT_TRUE(feed_str("s\n", &cmd));
    TEST_ASSERT_EQUAL(CMD_STOP, cmd.type);
}

static void test_no_result_before_line_end(void)
{
    cmd_t cmd;
    TEST_ASSERT_FALSE(feed_str("v 100", &cmd)); // '\n' not received yet
}

static void test_empty_line_is_ignored(void)
{
    cmd_t cmd;
    TEST_ASSERT_FALSE(feed_str("\n", &cmd));
}

static void test_reset(void)
{
    cmd_t cmd;
    TEST_ASSERT_TRUE(feed_str("r\n", &cmd));
    TEST_ASSERT_EQUAL(CMD_RESET, cmd.type);
}

static void test_reset_with_extra_text_is_invalid(void)
{
    cmd_t cmd;
    TEST_ASSERT_TRUE(feed_str("r 5\n", &cmd));
    TEST_ASSERT_EQUAL(CMD_INVALID, cmd.type);
}

// invalid commands

static void test_unknown_command(void)
{
    cmd_t cmd;
    TEST_ASSERT_TRUE(feed_str("x 100\n", &cmd));
    TEST_ASSERT_EQUAL(CMD_INVALID, cmd.type);
}

static void test_speed_without_number(void)
{
    cmd_t cmd;
    TEST_ASSERT_TRUE(feed_str("v \n", &cmd));
    TEST_ASSERT_EQUAL(CMD_INVALID, cmd.type);
}

static void test_garbage_in_number(void)
{
    cmd_t cmd;
    TEST_ASSERT_TRUE(feed_str("v 1a0\n", &cmd));
    TEST_ASSERT_EQUAL(CMD_INVALID, cmd.type);
}

static void test_speed_out_of_range(void)
{
    cmd_t cmd;
    TEST_ASSERT_TRUE(feed_str("v 500\n", &cmd));
    TEST_ASSERT_EQUAL(CMD_INVALID, cmd.type);
}

static void test_three_values_invalid(void)
{
    cmd_t cmd;
    TEST_ASSERT_TRUE(feed_str("v 1 2 3\n", &cmd));
    TEST_ASSERT_EQUAL(CMD_INVALID, cmd.type);
}

static void test_too_long_line_is_invalid_and_parser_recovers(void)
{
    cmd_t cmd;
    TEST_ASSERT_TRUE(feed_str("v 100 aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa\n", &cmd));
    TEST_ASSERT_EQUAL(CMD_INVALID, cmd.type);

    // the next normal line must work again
    TEST_ASSERT_TRUE(feed_str("v 40\n", &cmd));
    TEST_ASSERT_EQUAL(CMD_SPEED, cmd.type);
    TEST_ASSERT_EQUAL_INT32(40, cmd.l_rpm);
}

// turn commands
static void test_turn_left(void)
{
    cmd_t cmd;
    TEST_ASSERT_TRUE(feed_str("t 90\n", &cmd));
    TEST_ASSERT_EQUAL(CMD_TURN, cmd.type);
    TEST_ASSERT_EQUAL_INT32(90, cmd.angle);
}

static void test_turn_right(void)
{
    cmd_t cmd;
    TEST_ASSERT_TRUE(feed_str("t -45\n", &cmd));
    TEST_ASSERT_EQUAL(CMD_TURN, cmd.type);
    TEST_ASSERT_EQUAL_INT32(-45, cmd.angle);
}

static void test_turn_without_number(void)
{
    cmd_t cmd;
    TEST_ASSERT_TRUE(feed_str("t \n", &cmd));
    TEST_ASSERT_EQUAL(CMD_INVALID, cmd.type);
}

static void test_turn_out_of_range(void)
{
    cmd_t cmd;
    TEST_ASSERT_TRUE(feed_str("t 400\n", &cmd));
    TEST_ASSERT_EQUAL(CMD_INVALID, cmd.type);
}

static void test_turn_two_numbers_invalid(void)
{
    cmd_t cmd;
    TEST_ASSERT_TRUE(feed_str("t 90 10\n", &cmd));
    TEST_ASSERT_EQUAL(CMD_INVALID, cmd.type);
}

// checksum (link from the ESP32)
static void test_checksum_line_accepted(void)
{
    cmd_t cmd;
    cmd_init_checksum(&parser);
    TEST_ASSERT_TRUE(feed_str("v 100*67\n", &cmd));
    TEST_ASSERT_EQUAL(CMD_SPEED, cmd.type);
    TEST_ASSERT_EQUAL_INT32(100, cmd.l_rpm);
}

static void test_checksum_wrong_rejected(void)
{
    cmd_t cmd;
    cmd_init_checksum(&parser);
    TEST_ASSERT_TRUE(feed_str("v 100*00\n", &cmd));
    TEST_ASSERT_EQUAL(CMD_INVALID, cmd.type);
}

static void test_checksum_missing_rejected(void)
{
    cmd_t cmd;
    cmd_init_checksum(&parser);
    TEST_ASSERT_TRUE(feed_str("v 100\n", &cmd));
    TEST_ASSERT_EQUAL(CMD_INVALID, cmd.type);
}

int main(void)
{
    UNITY_BEGIN();

    RUN_TEST(test_speed_one_value_sets_both_wheels);
    RUN_TEST(test_speed_two_values);
    RUN_TEST(test_negative_speed);
    RUN_TEST(test_stop);
    RUN_TEST(test_cr_lf_line_end);
    RUN_TEST(test_extra_spaces_are_ok);
    RUN_TEST(test_two_commands_one_after_another);
    RUN_TEST(test_no_result_before_line_end);
    RUN_TEST(test_empty_line_is_ignored);
    RUN_TEST(test_unknown_command);
    RUN_TEST(test_speed_without_number);
    RUN_TEST(test_garbage_in_number);
    RUN_TEST(test_speed_out_of_range);
    RUN_TEST(test_three_values_invalid);
    RUN_TEST(test_too_long_line_is_invalid_and_parser_recovers);
    RUN_TEST(test_reset);
    RUN_TEST(test_reset_with_extra_text_is_invalid);

    RUN_TEST(test_turn_left);
    RUN_TEST(test_turn_right);
    RUN_TEST(test_turn_without_number);
    RUN_TEST(test_turn_out_of_range);
    RUN_TEST(test_turn_two_numbers_invalid);

    RUN_TEST(test_checksum_line_accepted);
    RUN_TEST(test_checksum_wrong_rejected);
    RUN_TEST(test_checksum_missing_rejected);

    return UNITY_END();
}