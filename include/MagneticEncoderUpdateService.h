#pragma once

#include "I2CMultiplexor.h"
#include "MagneticEncoder.h"
#include "Logger.h"

/**
 * @brief Service to manage and update multiple MagneticEncoders via an I2C multiplexor.
 *
 * This class abstracts the process of selecting the correct I2C channel
 * on a multiplexor and updating each connected magnetic encoder.
 * 
 * Usage Context: Since AS5600 sensors have a fixed hardware I2C address,
 * it's physically impossible to connect four of them to the same bus directly.
 * This service works with an I2C Multiplexor (e.g., TCA9548A) to rapidly poll
 * all 4 wheels in the wheel-publisher nodes.
 */
class MagneticEncoderUpdateService
{
private:
    static constexpr int ChannelCount = 8;
    I2CMultiplexor *multiplexor;
    MagneticEncoder **encoders;
    int encodersCount;
    MagneticEncoder *encodersByChannel[ChannelCount] = {};
    bool duplicateChannels[ChannelCount] = {};

public:
    /**
     * @brief Constructor for the update service.
     * @param encoders Array of pointers to MagneticEncoder instances.
     * @param encodersCount Number of encoders in the array.
     * @param address I2C address of the multiplexor (default I2C_MUX_DEFAULT_ADDRESS).
     */
    MagneticEncoderUpdateService(
        MagneticEncoder **encoders,
        int encodersCount,
        int address = I2C_MUX_DEFAULT_ADDRESS)
    {
        this->multiplexor = new I2CMultiplexor(address);
        this->encoders = encoders;
        this->encodersCount = encodersCount;
        for (int index = 0; index < encodersCount; ++index) {
            const int channel = encoders[index]->getChannel();
            if (channel < 0 || channel >= ChannelCount) {
                continue;
            }
            if (encodersByChannel[channel] != nullptr) {
                duplicateChannels[channel] = true;
            } else {
                encodersByChannel[channel] = encoders[index];
            }
        }
    }

    /**
     * @brief Initializes the service and all registered encoders.
     * Starts the encoders and logs the initialization.
     */
    void begin()
    {
        for (int i = 0; i < this->encodersCount; i++){
            MagneticEncoder *encoder = encoders[i];
            encoder->begin();
            logger.info("Encoder on channel #" + String(encoder->getChannel()) + " initialized...");
        }
    }

    /**
     * @brief Return the last read result for a configured encoder channel.
     * @param channel I2C multiplexer channel.
     * @return False for invalid, absent or duplicate channels, or failed reads.
     */
    bool lastReadSucceeded(short channel) const
    {
        if (channel < 0 || channel >= ChannelCount ||
            duplicateChannels[channel] || encodersByChannel[channel] == nullptr) {
            return false;
        }
        return encodersByChannel[channel]->lastReadSucceeded();
    }

    /**
     * @brief Updates all registered encoders.
     * Selects the proper multiplexor channel and polls each encoder.
     */
    void update()
    {
        for (int i = 0; i < this->encodersCount; i++)
        {
            MagneticEncoder *encoder = encoders[i];
            multiplexor->selectChannel(encoder->getChannel());
            encoder->update();
        }
    }
};
