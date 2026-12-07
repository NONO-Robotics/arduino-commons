#include <unity.h>

#include "NativeTestCommon.h"

void test_imu_init_fails_when_begin_fails() {
  // Prepare
  resetMocks();
  imu_mock::begin_result = false;
  IMUSensor beginFailure(onImuUpdate);

  // Perform

  // Asserts
  TEST_ASSERT_FALSE(beginFailure.init());
}

void test_imu_init_fails_when_rotation_report_rejected() {
  // Prepare
  resetMocks();
  imu_mock::scriptReport(SH2_GAME_ROTATION_VECTOR, false);
  IMUSensor reportFailure(onImuUpdate);

  // Perform

  // Asserts
  TEST_ASSERT_FALSE(reportFailure.init());
}

void test_imu_rotation_event_updates_orientation() {
  // Prepare
  resetMocks();
  IMUSensor sensor(onImuUpdate);
  sh2_SensorValue_t rotation;
  rotation.sensorId = SH2_GAME_ROTATION_VECTOR;
  rotation.un.gameRotationVector = {2.0F, 3.0F, 4.0F, 1.0F};

  // Perform

  // Asserts
  TEST_ASSERT_TRUE(sensor.init());
  imu_mock::queueEvent(rotation);
  TEST_ASSERT_TRUE(sensor.update());
  TEST_ASSERT_EQUAL_INT(1, imuUpdates);
  TEST_ASSERT_FLOAT_WITHIN(0.0001F, 1.0F, latestImu->getOrientationW());
  TEST_ASSERT_FLOAT_WITHIN(0.0001F, 4.0F, latestImu->getOrientationZ());
}

void test_imu_gyro_event_updates_angular_velocity() {
  // Prepare
  resetMocks();
  IMUSensor sensor(onImuUpdate);
  sh2_SensorValue_t gyro;
  gyro.sensorId = SH2_GYROSCOPE_CALIBRATED;
  gyro.un.gyroscope = {5.0F, 6.0F, 7.0F};

  // Perform

  // Asserts
  TEST_ASSERT_TRUE(sensor.init());
  imu_mock::queueEvent(gyro);
  TEST_ASSERT_TRUE(sensor.update());
  TEST_ASSERT_EQUAL_INT(1, imuUpdates);
  TEST_ASSERT_FLOAT_WITHIN(0.0001F, 7.0F, latestImu->getAngularVelocityZ());
}

void test_imu_linear_acceleration_event_updates_values() {
  // Prepare
  resetMocks();
  IMUSensor sensor(onImuUpdate);
  sh2_SensorValue_t acceleration;
  acceleration.sensorId = SH2_LINEAR_ACCELERATION;
  acceleration.un.linearAcceleration = {8.0F, 9.0F, 10.0F};

  // Perform

  // Asserts
  TEST_ASSERT_TRUE(sensor.init());
  imu_mock::queueEvent(acceleration);
  TEST_ASSERT_TRUE(sensor.update());
  TEST_ASSERT_EQUAL_INT(1, imuUpdates);
  TEST_ASSERT_FLOAT_WITHIN(0.0001F, 8.0F, latestImu->getLinearAccelerationX());
  TEST_ASSERT_FLOAT_WITHIN(0.0001F, 9.0F, latestImu->getLinearAccelerationY());
  TEST_ASSERT_FLOAT_WITHIN(0.0001F, 10.0F,
                           latestImu->getLinearAccelerationZ());
}

void test_imu_update_returns_false_without_event() {
  // Prepare
  resetMocks();
  IMUSensor sensor(onImuUpdate);

  // Perform

  // Asserts
  TEST_ASSERT_TRUE(sensor.init());
  TEST_ASSERT_FALSE(sensor.update());
}

void test_imu_unknown_sensor_event_still_triggers_callback() {
  // Prepare
  resetMocks();
  IMUSensor sensor(onImuUpdate);
  sh2_SensorValue_t unknown;
  unknown.sensorId = 99;

  // Perform

  // Asserts
  TEST_ASSERT_TRUE(sensor.init());
  imu_mock::queueEvent(unknown);
  TEST_ASSERT_TRUE(sensor.update());
  TEST_ASSERT_EQUAL_INT(1, imuUpdates);
}

void test_imu_begin_retries_until_sensor_responds() {
  // Prepare
  resetMocks();
  imu_mock::scriptBegin(false);
  imu_mock::scriptBegin(true);
  IMUSensor retry(onImuUpdate);

  // Perform

  // Asserts
  TEST_ASSERT_EQUAL_PTR(&retry, retry.begin());
}

void test_imu_init_fails_when_linear_report_rejected() {
  // Prepare
  resetMocks();
  imu_mock::scriptReport(SH2_LINEAR_ACCELERATION, false);
  IMUSensor linearFailure(onImuUpdate);

  // Perform

  // Asserts
  TEST_ASSERT_FALSE(linearFailure.init());
}

void test_imu_init_fails_when_gyro_report_rejected() {
  // Prepare
  resetMocks();
  imu_mock::scriptReport(SH2_GYROSCOPE_CALIBRATED, false);
  IMUSensor gyroFailure(onImuUpdate);

  // Perform

  // Asserts
  TEST_ASSERT_FALSE(gyroFailure.init());
}

void test_imu_skips_linear_acceleration_when_interval_zero() {
  // Prepare
  resetMocks();
  IMUSensor noLinearAcceleration(onImuUpdate, &Wire,
                                 IMU_SENSOR_I2C_ADDRESS,
                                 IMU_SENSOR_ROTATION_VECTOR_INTERVAL_US, 0,
                                 IMU_SENSOR_GYROSCOPE_INTERVAL_US);

  // Perform

  // Asserts
  TEST_ASSERT_TRUE(noLinearAcceleration.init());
  TEST_ASSERT_FALSE(std::find(imu_mock::enabled_reports.begin(),
                              imu_mock::enabled_reports.end(),
                              SH2_LINEAR_ACCELERATION) !=
                    imu_mock::enabled_reports.end());
}

void test_imu_callback_interval_preserves_reports_across_rollover() {
  resetMocks();
  IMUSensor sensor(onImuUpdate, &Wire, IMU_SENSOR_I2C_ADDRESS,
                   IMU_SENSOR_ROTATION_VECTOR_INTERVAL_US,
                   IMU_SENSOR_LINEAR_ACCELERATION_INTERVAL_US,
                   IMU_SENSOR_GYROSCOPE_INTERVAL_US, 50);
  TEST_ASSERT_TRUE(sensor.init());

  sh2_SensorValue_t gyro;
  gyro.sensorId = SH2_GYROSCOPE_CALIBRATED;
  gyro.un.gyroscope = {1.0F, 2.0F, 3.0F};
  arduino_mock::now_ms = UINT32_MAX - 24;
  imu_mock::queueEvent(gyro);
  TEST_ASSERT_TRUE(sensor.update());
  TEST_ASSERT_EQUAL_INT(1, imuUpdates);

  sh2_SensorValue_t rotation;
  rotation.sensorId = SH2_GAME_ROTATION_VECTOR;
  rotation.un.gameRotationVector = {2.0F, 3.0F, 4.0F, 1.0F};
  arduino_mock::now_ms = 24;
  imu_mock::queueEvent(rotation);
  TEST_ASSERT_TRUE(sensor.update());
  TEST_ASSERT_EQUAL_INT(1, imuUpdates);

  arduino_mock::now_ms = 25;
  TEST_ASSERT_FALSE(sensor.update());
  TEST_ASSERT_EQUAL_INT(1, imuUpdates);
  imu_mock::queueEvent(gyro);
  TEST_ASSERT_TRUE(sensor.update());
  TEST_ASSERT_EQUAL_INT(2, imuUpdates);
  TEST_ASSERT_FLOAT_WITHIN(0.0001F, 4.0F, latestImu->getOrientationZ());
}

void test_imu_default_callback_runs_for_each_report() {
  resetMocks();
  IMUSensor sensor(onImuUpdate);
  TEST_ASSERT_TRUE(sensor.init());

  sh2_SensorValue_t gyro;
  gyro.sensorId = SH2_GYROSCOPE_CALIBRATED;
  gyro.un.gyroscope = {1.0F, 2.0F, 3.0F};
  imu_mock::queueEvent(gyro);
  imu_mock::queueEvent(gyro);
  TEST_ASSERT_TRUE(sensor.update());
  TEST_ASSERT_TRUE(sensor.update());
  TEST_ASSERT_EQUAL_INT(2, imuUpdates);
}

void test_imu_restores_reports_after_reset() {
  resetMocks();
  IMUSensor sensor(onImuUpdate);
  TEST_ASSERT_TRUE(sensor.init());
  imu_mock::enabled_reports.clear();

  imu_mock::reset = true;
  imu_mock::scriptReport(SH2_GAME_ROTATION_VECTOR, false);
  TEST_ASSERT_FALSE(sensor.update());
  TEST_ASSERT_EQUAL_UINT(1, imu_mock::enabled_reports.size());

  arduino_mock::now_ms = 499;
  TEST_ASSERT_FALSE(sensor.update());
  TEST_ASSERT_EQUAL_UINT(1, imu_mock::enabled_reports.size());

  arduino_mock::now_ms = 500;
  sh2_SensorValue_t rotation;
  rotation.sensorId = SH2_GAME_ROTATION_VECTOR;
  rotation.un.gameRotationVector = {0.0F, 0.0F, 0.5F, 0.866F};
  imu_mock::queueEvent(rotation);
  TEST_ASSERT_TRUE(sensor.update());
  TEST_ASSERT_EQUAL_UINT(4, imu_mock::enabled_reports.size());
  TEST_ASSERT_EQUAL_UINT(SH2_GAME_ROTATION_VECTOR, imu_mock::enabled_reports[1]);
  TEST_ASSERT_EQUAL_UINT(SH2_LINEAR_ACCELERATION, imu_mock::enabled_reports[2]);
  TEST_ASSERT_EQUAL_UINT(SH2_GYROSCOPE_CALIBRATED, imu_mock::enabled_reports[3]);
  TEST_ASSERT_EQUAL_INT(1, imuUpdates);
  TEST_ASSERT_FLOAT_WITHIN(0.0001F, 0.5F, latestImu->getOrientationZ());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_imu_init_fails_when_begin_fails);
  RUN_TEST(test_imu_init_fails_when_rotation_report_rejected);
  RUN_TEST(test_imu_rotation_event_updates_orientation);
  RUN_TEST(test_imu_gyro_event_updates_angular_velocity);
  RUN_TEST(test_imu_linear_acceleration_event_updates_values);
  RUN_TEST(test_imu_update_returns_false_without_event);
  RUN_TEST(test_imu_unknown_sensor_event_still_triggers_callback);
  RUN_TEST(test_imu_begin_retries_until_sensor_responds);
  RUN_TEST(test_imu_init_fails_when_linear_report_rejected);
  RUN_TEST(test_imu_init_fails_when_gyro_report_rejected);
  RUN_TEST(test_imu_skips_linear_acceleration_when_interval_zero);
  RUN_TEST(test_imu_callback_interval_preserves_reports_across_rollover);
  RUN_TEST(test_imu_default_callback_runs_for_each_report);
  RUN_TEST(test_imu_restores_reports_after_reset);
  return UNITY_END();
}
