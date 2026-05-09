#include "Vl53l0xSensor.h"

#include <SmartTrafficShared.h>

Vl53l0xSensor::Vl53l0xSensor()
    : isHealthy_(false) {
}

bool Vl53l0xSensor::begin(TwoWire& wire) {
    isHealthy_ = sensor_.begin(VL53L0X_I2C_ADDR, false, &wire);
    return isHealthy_;
}

uint16_t Vl53l0xSensor::readMillimeters() {
    if (!isHealthy_) {
        return SmartTraffic::TOF_NO_READING_MM;
    }
    VL53L0X_RangingMeasurementData_t measurement = {};
    sensor_.rangingTest(&measurement, false);
    if (measurement.RangeStatus == 4) {
        isHealthy_ = false;
        return SmartTraffic::TOF_NO_READING_MM;
    }
    return measurement.RangeMilliMeter;
}

bool Vl53l0xSensor::isHealthy() const {
    return isHealthy_;
}
