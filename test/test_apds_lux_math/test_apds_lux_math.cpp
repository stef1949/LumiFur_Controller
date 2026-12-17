#include <unity.h>
#include "core/ApdsLuxMath.h"

using namespace apds_lux;

void setUp() {}
void tearDown() {}

void test_cycles_match_library_rounding()
{
  TEST_ASSERT_EQUAL_UINT16(2, cyclesForRequestedMs(3));
  TEST_ASSERT_EQUAL_UINT16(2, cyclesForRequestedMs(5));
  TEST_ASSERT_EQUAL_UINT16(3, cyclesForRequestedMs(6));
  TEST_ASSERT_EQUAL_UINT16(4, cyclesForRequestedMs(10));
  TEST_ASSERT_EQUAL_UINT16(5, cyclesForRequestedMs(12));
  TEST_ASSERT_EQUAL_UINT16(8, cyclesForRequestedMs(20));
  TEST_ASSERT_EQUAL_UINT16(9, cyclesForRequestedMs(25));
  TEST_ASSERT_EQUAL_UINT16(15, cyclesForRequestedMs(40));
  TEST_ASSERT_EQUAL_UINT16(18, cyclesForRequestedMs(50));
  TEST_ASSERT_EQUAL_UINT16(29, cyclesForRequestedMs(80));
  TEST_ASSERT_EQUAL_UINT16(36, cyclesForRequestedMs(100));
  // Datasheet ATIME table: 0xFF is 1 step, 0xF6 is 10 steps.
  TEST_ASSERT_EQUAL_UINT16(1, cyclesForRequestedMs(0));
  TEST_ASSERT_EQUAL_UINT16(10, cyclesForRequestedMs(27));
}

void test_max_count_follows_datasheet()
{
  TEST_ASSERT_EQUAL_UINT32(1025, maxCountForCycles(1));
  TEST_ASSERT_EQUAL_UINT32(4100, maxCountForCycles(4));
  TEST_ASSERT_EQUAL_UINT32(10250, maxCountForCycles(10));
  TEST_ASSERT_EQUAL_UINT32(36900, maxCountForCycles(36));
  TEST_ASSERT_EQUAL_UINT32(65535, maxCountForCycles(64));
  TEST_ASSERT_EQUAL_UINT32(65535, maxCountForCycles(256));
}

void test_high_threshold_is_reachable_below_saturation()
{
  for (uint16_t cycles = 1; cycles <= 256; ++cycles)
  {
    TEST_ASSERT_TRUE(highThresholdForCycles(cycles) < maxCountForCycles(cycles));
    // After stepping gain down 4x the count must stay above the step-up threshold (200).
    TEST_ASSERT_TRUE(highThresholdForCycles(cycles) / 4u > 200u || cycles < 2);
  }
}

void test_reference_setting_keeps_previous_scale()
{
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 123.0f, clearToLux(123, 4.0f, 4));
}

void test_same_light_reads_same_lux_across_ranges()
{
  // 100 lux at the reference is 100 counts; counts scale with gain and steps.
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 100.0f, clearToLux(1600, 64.0f, 4));
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 100.0f, clearToLux(900, 4.0f, 36));
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 100.0f, clearToLux(50, 4.0f, 2));
  // Requested 3 ms and 5 ms are both 2 steps, so the same count must give the same lux.
  TEST_ASSERT_FLOAT_WITHIN(0.001f,
                           clearToLux(500, 1.0f, cyclesForRequestedMs(5)),
                           clearToLux(500, 1.0f, cyclesForRequestedMs(3)));
}

void test_invalid_settings_return_zero()
{
  TEST_ASSERT_EQUAL_FLOAT(0.0f, clearToLux(100, 0.0f, 4));
  TEST_ASSERT_EQUAL_FLOAT(0.0f, clearToLux(100, 4.0f, 0));
}

void test_saturation_detection()
{
  TEST_ASSERT_TRUE(isSaturated(4100, 4));
  TEST_ASSERT_FALSE(isSaturated(4099, 4));
  TEST_ASSERT_TRUE(isSaturated(65535, 100));
}

int main(int, char **)
{
  UNITY_BEGIN();
  RUN_TEST(test_cycles_match_library_rounding);
  RUN_TEST(test_max_count_follows_datasheet);
  RUN_TEST(test_high_threshold_is_reachable_below_saturation);
  RUN_TEST(test_reference_setting_keeps_previous_scale);
  RUN_TEST(test_same_light_reads_same_lux_across_ranges);
  RUN_TEST(test_invalid_settings_return_zero);
  RUN_TEST(test_saturation_detection);
  return UNITY_END();
}
