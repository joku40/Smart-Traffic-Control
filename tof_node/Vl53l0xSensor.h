#ifndef TOF_NODE_VL53L0XSENSOR_H
#define TOF_NODE_VL53L0XSENSOR_H

#include <Adafruit_VL53L0X.h>
#include <Wire.h>
#include <stdint.h>

class Vl53l0xSensor {
public:
    Vl53l0xSensor();

    bool begin(TwoWire& wire);
    uint16_t readMillimeters();
    bool isHealthy() const;

private:
    Adafruit_VL53L0X sensor_;
    bool isHealthy_;
};

#endif  // TOF_NODE_VL53L0XSENSOR_H
