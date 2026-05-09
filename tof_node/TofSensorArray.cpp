#include "TofSensorArray.h"

#include "board_config.h"

#include <Wire.h>

TofSensorArray::TofSensorArray(uint8_t muxAddress)
    : mux_(muxAddress),
      sensorHealth_(0),
      isMuxReady_(false),
      lastMuxReinitMs_(0),
      lastSensorReinitMs_(0) {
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

TofReading TofSensorArray::readAll(uint32_t nowMs) {
    TofReading reading = {};
    clearReading(reading);
    if (!isMuxReady_ && !tryReinitializeMux(nowMs)) {
        return reading;
    }
    if (!isMuxReady_) {
        return reading;
    }
    tryReinitializeFailedSensors(nowMs);
    reading.isValid = true;
    reading.statusFlags = SmartTraffic::STATUS_COMMUNICATION_OK;
    for (uint8_t channel = 0; channel < SmartTraffic::TOF_SENSOR_COUNT; channel++) {
        if ((sensorHealth_ & (1 << channel)) == 0) {
            continue;
        }
        if (!mux_.selectChannel(channel)) {
            isMuxReady_ = false;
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

bool TofSensorArray::isReady() const {
    return isMuxReady_ && sensorHealth_ != 0;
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

bool TofSensorArray::tryReinitializeMux(uint32_t nowMs) {
    if (lastMuxReinitMs_ != 0 && nowMs - lastMuxReinitMs_ < MUX_REINIT_INTERVAL_MS) {
        return false;
    }
    lastMuxReinitMs_ = nowMs;
    isMuxReady_ = mux_.begin(Wire);
    return isMuxReady_;
}

void TofSensorArray::tryReinitializeFailedSensors(uint32_t nowMs) {
    if (lastSensorReinitMs_ != 0 && nowMs - lastSensorReinitMs_ < SENSOR_REINIT_INTERVAL_MS) {
        return;
    }
    lastSensorReinitMs_ = nowMs;
    for (uint8_t channel = 0; channel < SmartTraffic::TOF_SENSOR_COUNT; channel++) {
        if ((sensorHealth_ & (1 << channel)) != 0) {
            continue;
        }
        if (!mux_.selectChannel(channel)) {
            isMuxReady_ = false;
            continue;
        }
        if (sensors_[channel].begin(Wire)) {
            sensorHealth_ |= static_cast<uint8_t>(1 << channel);
        }
    }
}
