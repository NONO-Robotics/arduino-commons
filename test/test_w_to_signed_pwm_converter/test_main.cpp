#include <unity.h>
#include <limits>

#include "NativeTestCommon.h"

void test_w_to_signed_pwm_converter_mapping() {
  // Prepare
  resetMocks();
  WToSignedPWMConverter converter(4.0F, 8, 10, 100);

  // Perform

  // Asserts
  TEST_ASSERT_EQUAL_INT(0, converter.convert(0.0F));
  TEST_ASSERT_EQUAL_INT(0, converter.convert(0.001F));
  TEST_ASSERT_EQUAL_INT(10, converter.convert(0.002F));
  TEST_ASSERT_EQUAL_INT(100, converter.convert(8.0F));
  TEST_ASSERT_EQUAL_INT(100, converter.convert(20.0F));
  TEST_ASSERT_EQUAL_INT(-100, converter.convert(-8.0F));
}

void test_w_to_signed_pwm_converter_full_resolution_when_max_pwm_disabled() {
  // Prepare
  resetMocks();
  WToSignedPWMConverter limitConverter(4.0F, 8, 10, 0);

  // Perform

  // Asserts
  TEST_ASSERT_EQUAL_INT(255, limitConverter.convert(20.0F));
}

void test_table_converter_handles_single_point_and_duplicate_speed_points() {
  const TableSpeedToPwmConverter::Point single[] = {{12, 1.0F}};
  const TableSpeedToPwmConverter singlePoint(single, 1, 8);
  TEST_ASSERT_EQUAL_INT(8, singlePoint.convert(2.0F));
  TEST_ASSERT_EQUAL_INT(-8, singlePoint.convert(-2.0F));

  const TableSpeedToPwmConverter::Point duplicate[] = {
      {10, 1.0F}, {20, 1.0F}};
  const TableSpeedToPwmConverter duplicatePoint(duplicate, 2, 0);
  TEST_ASSERT_EQUAL_INT(10, duplicatePoint.convert(1.0F));
  TEST_ASSERT_EQUAL_INT(-10, duplicatePoint.convert(-1.0F));
}

void test_table_converter_caps_first_point_and_extrapolated_pwm() {
  const TableSpeedToPwmConverter::Point points[] = {
      {30, 1.0F}, {50, 2.0F}};
  const TableSpeedToPwmConverter converter(points, 2, 20);
  TEST_ASSERT_EQUAL_INT(20, converter.convert(0.5F));
  TEST_ASSERT_EQUAL_INT(20, converter.convert(3.0F));
  TEST_ASSERT_EQUAL_INT(-20, converter.convert(-3.0F));
}

void test_table_converter_rejects_invalid_inputs_and_overflow() {
  const TableSpeedToPwmConverter::Point points[] = {{5, 1.0F}, {10, 2.0F}};
  const TableSpeedToPwmConverter converter(points, 2, 100);
  const TableSpeedToPwmConverter nullTable(nullptr, 2, 100);
  const TableSpeedToPwmConverter emptyTable(points, 0, 100);
  TEST_ASSERT_EQUAL_INT(0, converter.convert(std::numeric_limits<float>::infinity()));
  TEST_ASSERT_EQUAL_INT(0, nullTable.convert(1.0F));
  TEST_ASSERT_EQUAL_INT(0, emptyTable.convert(1.0F));
  TEST_ASSERT_EQUAL_INT(100, converter.convert(std::numeric_limits<float>::max()));
}

void test_table_converter_uses_last_pwm_for_non_increasing_extrapolation() {
  const TableSpeedToPwmConverter::Point descendingSpeed[] = {
      {10, 2.0F}, {20, 1.0F}};
  const TableSpeedToPwmConverter badSpeed(descendingSpeed, 2, 100);
  TEST_ASSERT_EQUAL_INT(20, badSpeed.convert(3.0F));

  const TableSpeedToPwmConverter::Point descendingPwm[] = {
      {20, 1.0F}, {10, 2.0F}};
  const TableSpeedToPwmConverter badPwm(descendingPwm, 2, 100);
  TEST_ASSERT_EQUAL_INT(10, badPwm.convert(3.0F));

  const TableSpeedToPwmConverter limitedBadPwm(descendingPwm, 2, 5);
  TEST_ASSERT_EQUAL_INT(5, limitedBadPwm.convert(3.0F));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_w_to_signed_pwm_converter_mapping);
  RUN_TEST(test_w_to_signed_pwm_converter_full_resolution_when_max_pwm_disabled);
  RUN_TEST(test_table_converter_handles_single_point_and_duplicate_speed_points);
  RUN_TEST(test_table_converter_caps_first_point_and_extrapolated_pwm);
  RUN_TEST(test_table_converter_rejects_invalid_inputs_and_overflow);
  RUN_TEST(test_table_converter_uses_last_pwm_for_non_increasing_extrapolation);
  return UNITY_END();
}
