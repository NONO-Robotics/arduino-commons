#include <unity.h>

#include "NativeTestCommon.h"

void test_encoder_update_service_feeds_odometry() {
  // Prepare
  resetMocks();
  MagneticEncoderUpdateServiceBuilder builder(4);
  for (short channel = 0; channel < 4; ++channel) {
    Wire.queue({0, 0});
    builder.addEncoder(onEncoderUpdate, channel, 100, 1.0, false, 0.0F,
                       AS5600_DEFAULT_ADDR, &Wire);
  }
  MagneticEncoderUpdateService* service = builder.build();
  service->begin();
  arduino_mock::now_ms = 100;
  for (int index = 0; index < 4; ++index) Wire.queue({0, 100});

  // Perform
  service->update();

  // Asserts
  TEST_ASSERT_EQUAL_INT(4, builder.getSize());
  TEST_ASSERT_GREATER_THAN_FLOAT(0.0F, sampledSpeeds.getFlWInRad());
  TEST_ASSERT_GREATER_THAN_FLOAT(0.0F, sampledSpeeds.getFrWInRad());
  DifferentialRobotOdometry odometry;
  odometry.updateFrom(sampledSpeeds);
  TEST_ASSERT_FLOAT_WITHIN(0.001F, sampledSpeeds.getFlWInRad(),
                           odometry.getLeftWInRad());
  TEST_ASSERT_GREATER_THAN(4, static_cast<int>(Wire.transmissions_.size()));
}

// An encoder that has not attempted a scheduled read reports no success.
void test_unread_encoder_reports_no_success() {
  resetMocks();
  Wire.reset();
  Wire.queue({0, 0});
  MagneticEncoderUpdateServiceBuilder builder(1);
  builder.addEncoder(onEncoderUpdate, 0, 100, 1.0, false, 0.0F,
                     AS5600_DEFAULT_ADDR, &Wire);
  MagneticEncoderUpdateService* service = builder.build();
  service->begin();
  TEST_ASSERT_FALSE(service->lastReadSucceeded(0));
}

// An unconfigured channel never reports a successful reading.
void test_unknown_encoder_channel_reports_no_success() {
  resetMocks();
  Wire.reset();
  Wire.queue({0, 0});
  MagneticEncoderUpdateServiceBuilder builder(1);
  builder.addEncoder(onEncoderUpdate, 0, 100, 1.0, false, 0.0F,
                     AS5600_DEFAULT_ADDR, &Wire);
  MagneticEncoderUpdateService* service = builder.build();
  service->begin();
  TEST_ASSERT_FALSE(service->lastReadSucceeded(7));
}

// A successful scheduled read is visible through the service by channel.
void test_successful_encoder_read_is_reported_by_channel() {
  resetMocks();
  Wire.reset();
  Wire.queue({0, 0});
  MagneticEncoderUpdateServiceBuilder builder(1);
  builder.addEncoder(onEncoderUpdate, 0, 100, 1.0, false, 0.0F,
                     AS5600_DEFAULT_ADDR, &Wire);
  MagneticEncoderUpdateService* service = builder.build();
  service->begin();
  arduino_mock::now_ms = 100;
  Wire.queue({0, 100});
  service->update();
  TEST_ASSERT_TRUE(service->lastReadSucceeded(0));
}

// A negative multiplexer channel does not expose a successful read.
void test_negative_encoder_channel_reports_no_success() {
  resetMocks();
  MagneticEncoderUpdateServiceBuilder builder(1);
  builder.addEncoder(onEncoderUpdate, 0, 100, 1.0, false, 0.0F,
                     AS5600_DEFAULT_ADDR, &Wire);
  MagneticEncoderUpdateService* service = builder.build();
  TEST_ASSERT_FALSE(service->lastReadSucceeded(-1));
}

// A multiplexer channel above the supported range does not report success.
void test_encoder_channel_above_range_reports_no_success() {
  resetMocks();
  MagneticEncoderUpdateServiceBuilder builder(1);
  builder.addEncoder(onEncoderUpdate, 0, 100, 1.0, false, 0.0F,
                     AS5600_DEFAULT_ADDR, &Wire);
  MagneticEncoderUpdateService* service = builder.build();
  TEST_ASSERT_FALSE(service->lastReadSucceeded(8));
}

// Duplicate encoder channels are ambiguous and do not report success.
void test_duplicate_encoder_channel_reports_no_success() {
  resetMocks();
  Wire.reset();
  Wire.queue({0, 0});
  Wire.queue({0, 0});
  MagneticEncoderUpdateServiceBuilder builder(2);
  builder.addEncoder(onEncoderUpdate, 0, 100, 1.0, false, 0.0F,
                     AS5600_DEFAULT_ADDR, &Wire);
  builder.addEncoder(onEncoderUpdate, 0, 100, 1.0, false, 0.0F,
                     AS5600_DEFAULT_ADDR, &Wire);
  MagneticEncoderUpdateService* service = builder.build();
  service->begin();
  arduino_mock::now_ms = 100;
  Wire.queue({0, 100});
  Wire.queue({0, 100});
  service->update();
  TEST_ASSERT_FALSE(service->lastReadSucceeded(0));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_encoder_update_service_feeds_odometry);
  RUN_TEST(test_unread_encoder_reports_no_success);
  RUN_TEST(test_unknown_encoder_channel_reports_no_success);
  RUN_TEST(test_successful_encoder_read_is_reported_by_channel);
  RUN_TEST(test_negative_encoder_channel_reports_no_success);
  RUN_TEST(test_encoder_channel_above_range_reports_no_success);
  RUN_TEST(test_duplicate_encoder_channel_reports_no_success);
  return UNITY_END();
}
