#include "TofSensorArray.h"

#include "board_config.h"

#include <Wire.h>

TofSensorArray::TofSensorArray(uint8_t muxAddress)
    : mux_(muxAddress),
      sensorHealth_(0),
      isMuxReady_(false) {
}

bool TofSensorArray::begin() {
    Wire.begin(TOF_NODE_I2C_SDA_PIN, TOF_NODE_I2C_SCL_PIN);
    isMuxReady_ = mux_.begin(Wire);
    if (!isMuxReady_) {
        return false;
    }
    sensorHealth_ = 0;
    for (uint8_t channel = 0; channel < SmartTraffic::TOF_SENSOR_COUNT; channel++) {
        if (mux_.selectChannel(channel) && sensors_[channel].begin(Wire)) {
            sensorHealth_ |= static_cast<uint8_t>(1 << channel);
        }
    }
    return sensorHealth_ != 0;
}

TofReading TofSensorArray::readAll() {
    TofReading reading = {};
    clearReading(reading);
    if (!isMuxReady_) {
        return reading;
    }
    reading.isValid = true;
    reading.statusFlags = SmartTraffic::STATUS_COMMUNICATION_OK;
    for (uint8_t channel = 0; channel < SmartTraffic::TOF_SENSOR_COUNT; channel++) {
        if ((sensorHealth_ & (1 << channel)) == 0) {
            continue;
        }
        if (!mux_.selectChannel(channel)) {
            sensorHealth_ &= static_cast<uint8_t>(~(1 << channel));
            continue;
        }
        uint16_t distance = sensors_[channel].readMillimeters();
        reading.distances[channel] = distance;
        if (distance == SmartTraffic::TOF_NO_READING_MM || !sensors_[channel].isHealthy()) {
            sensorHealth_ &= static_cast<uint8_t>(~(1 << channel));
            continue;
        }
        if (distance < SmartTraffic::TOF_PRESENCE_THRESHOLD_MM) {
            reading.presenceBitmap |= static_cast<uint8_t>(1 << channel);
        }
    }
    reading.sensorHealth = sensorHealth_;
    if (sensorHealth_ != 0) {
        reading.statusFlags |= SmartTraffic::STATUS_SENSOR_OK | SmartTraffic::STATUS_OK;
    }
    return reading;
}

void TofSensorArray::clearReading(TofReading& reading) const {
    reading.isValid = false;
    reading.presenceBitmap = 0;
    reading.sensorHealth = sensorHealth_;
    reading.statusFlags = 0;
    for (uint8_t channel = 0; channel < SmartTraffic::TOF_SENSOR_COUNT; channel++) {
        reading.distances[channel] = SmartTraffic::TOF_NO_READING_MM;
    }
}
