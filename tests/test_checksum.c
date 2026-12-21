// Unit tests for src/app/checksum.c, run on PC

#include "checksum.h"
#include "unity/unity.h"

void setUp(void)
{
}

void tearDown(void)
{
}

static void test_calc_known_value(void)
{
    // 'v' ^ ' ' ^ '1' ^ '0' ^ '0' = 0x67
    TEST_ASSERT_EQUAL_HEX8(0x67, checksum_calc("v 100"));
}

static void test_calc_stops_at_star(void)
{
    TEST_ASSERT_EQUAL_HEX8(0x67, checksum_calc("v 100*67"));
}

static void test_calc_empty_text_is_zero(void)
{
    TEST_ASSERT_EQUAL_HEX8(0x00, checksum_calc(""));
}

static void test_to_chars_digits(void)
{
    char first;
    char second;
    checksum_to_chars(0x67U, &first, &second);
    TEST_ASSERT_EQUAL_CHAR('6', first);
    TEST_ASSERT_EQUAL_CHAR('7', second);
}

static void test_to_chars_letters(void)
{
    char first;
    char second;
    checksum_to_chars(0xA5U, &first, &second);
    TEST_ASSERT_EQUAL_CHAR('A', first);
    TEST_ASSERT_EQUAL_CHAR('5', second);

    checksum_to_chars(0x0FU, &first, &second); // zero in front
    TEST_ASSERT_EQUAL_CHAR('0', first);
    TEST_ASSERT_EQUAL_CHAR('F', second);
}

static void test_check_correct_line_cuts_the_sum(void)
{
    char line[] = "v 100*67";
    TEST_ASSERT_TRUE(checksum_check(line));
    TEST_ASSERT_EQUAL_STRING("v 100", line);
}

static void test_check_wrong_sum(void)
{
    char line[] = "v 100*68";
    TEST_ASSERT_FALSE(checksum_check(line));
}

static void test_check_damaged_char(void)
{
    // one char changed on the wire: "100" -> "101", the sum does not match any more
    char line[] = "v 101*67";
    TEST_ASSERT_FALSE(checksum_check(line));
}

static void test_check_no_star(void)
{
    char line[] = "v 100";
    TEST_ASSERT_FALSE(checksum_check(line));
}

static void test_check_wrong_number_of_digits(void)
{
    char one[] = "v 100*6";
    char three[] = "v 100*670";
    TEST_ASSERT_FALSE(checksum_check(one));
    TEST_ASSERT_FALSE(checksum_check(three));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_calc_known_value);
    RUN_TEST(test_calc_stops_at_star);
    RUN_TEST(test_calc_empty_text_is_zero);
    RUN_TEST(test_to_chars_digits);
    RUN_TEST(test_to_chars_letters);
    RUN_TEST(test_check_correct_line_cuts_the_sum);
    RUN_TEST(test_check_wrong_sum);
    RUN_TEST(test_check_damaged_char);
    RUN_TEST(test_check_no_star);
    RUN_TEST(test_check_wrong_number_of_digits);
    return UNITY_END();
}