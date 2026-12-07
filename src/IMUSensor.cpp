#include "IMUSensor.h"

/// Minimum time between report restoration attempts in milliseconds.
static constexpr uint32_t ReportRestoreRetryIntervalMs = 500;

IMUSensor::IMUSensor(
    OnUpdateIMUSensorEvent onUpdate,
    TwoWire *wire,
    uint8_t i2c_address,
    uint32_t rotationVectorIntervalinUs,
    uint32_t linearAccelerationIntervalinUs,
    uint32_t gyroscopeIntervalinUs,
    uint32_t onUpdateIntervalInMs)
{
    this->i2c_address = i2c_address;
    this->rotationVectorIntervalinUs = rotationVectorIntervalinUs;
    this->linearAccelerationIntervalinUs = linearAccelerationIntervalinUs;
    this->gyroscopeIntervalinUs = gyroscopeIntervalinUs;
    this->wire = wire;
    this->onUpdate = onUpdate;
    this->onUpdateIntervalInMs = onUpdateIntervalInMs;
    logger.debug("IMU Sensor - I2C Address: " + String(i2c_address) +
                 " - Rotation Vector Interval (us): " + String(rotationVectorIntervalinUs) +
                 " - Linear Acceleration Interval (us): " + String(linearAccelerationIntervalinUs) +
                 " - Gyroscope Interval (us): " + String(gyroscopeIntervalinUs));
}

IMUSensor *IMUSensor::begin()
{
    while (!init())
    {
        logger.error("Error initializing IMU sensor. Retrying in 500 ms...");
        delay(500);
    }
    logger.info("IMU sensor: Initialized.");
    return this;
}

bool IMUSensor::init()
{
    if (!sensor.begin_I2C(i2c_address, wire))
    {
        logger.error("Not found IMU sensor.");
        return false;
    }
    logger.info("IMU sensor found.");

    sensor.wasReset();
    reportsNeedRestore = false;
    return enableReports();
}

bool IMUSensor::enableReports()
{
    if (!sensor.enableReport(SH2_GAME_ROTATION_VECTOR, rotationVectorIntervalinUs))
    {
        logger.error("Cant enable rotation vector.");
        return false;
    }
    logger.info("IMU sensor: Rotation vector enable.");

    if (linearAccelerationIntervalinUs > 0)
    {
        if (!sensor.enableReport(SH2_LINEAR_ACCELERATION, linearAccelerationIntervalinUs))
        {
            logger.error("Cant enable linear acceleration.");
            return false;
        }
        logger.info("IMU sensor: Linear acceleration enable.");
    }

    if (!sensor.enableReport(SH2_GYROSCOPE_CALIBRATED, gyroscopeIntervalinUs))
    {
        logger.error("Cant enable gyroscope.");
        return false;
    }
    logger.info("IMU sensor: Gyroscope enable.");

    return true;
}

bool IMUSensor::update()
{
    const uint32_t now = millis();
    if (sensor.wasReset())
    {
        reportsNeedRestore = true;
        lastReportRestoreAttemptMs = now - ReportRestoreRetryIntervalMs;
    }
    if (reportsNeedRestore)
    {
        if (now - lastReportRestoreAttemptMs < ReportRestoreRetryIntervalMs)
        {
            return false;
        }
        if (!enableReports())
        {
            lastReportRestoreAttemptMs = millis();
            return false;
        }
        reportsNeedRestore = false;
    }

    if (sensor.getSensorEvent(&value))
    {
        logger.debug("Read IMU sensor value.");
        IMUData *data = getValue();
        const uint32_t sampleTimeMs = millis();
        if (!hasNotified || sampleTimeMs - lastOnUpdateMs >= onUpdateIntervalInMs)
        {
            lastOnUpdateMs = sampleTimeMs;
            hasNotified = true;
            onUpdate(data);
        }
        return true;
    }

    logger.debug("No new IMU sensor value.");
    return false;
}

IMUData *IMUSensor::getValue()
{
    if (value.sensorId == SH2_GAME_ROTATION_VECTOR)
    {
        imuData.setOrientation(
            value.un.gameRotationVector.real,
            value.un.gameRotationVector.i,
            value.un.gameRotationVector.j,
            value.un.gameRotationVector.k);
    }
    else if (value.sensorId == SH2_LINEAR_ACCELERATION)
    {
        imuData.setLinearAcceleration(
            value.un.linearAcceleration.x,
            value.un.linearAcceleration.y,
            value.un.linearAcceleration.z);
    }
    else if (value.sensorId == SH2_GYROSCOPE_CALIBRATED)
    {
        imuData.setAngularVelocity(
            value.un.gyroscope.x,
            value.un.gyroscope.y,
            value.un.gyroscope.z);
    }
    return &imuData;
}
