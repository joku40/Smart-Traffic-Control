#ifndef TOF_NODE_TOFSENSORARRAY_H
#define TOF_NODE_TOFSENSORARRAY_H

#include "Pca9548aMux.h"
#include "Vl53l0xSensor.h"

#include <SmartTrafficShared.h>
#include <stdint.h>

struct TofReading {
    bool isValid;
    uint8_t presenceBitmap;
    uint16_t distances[SmartTraffic::TOF_SENSOR_COUNT];
    uint8_t sensorHealth;
    uint8_t statusFlags;
};

class TofSensorArray {
public:
    explicit TofSensorArray(uint8_t muxAddress);

    bool begin();
    TofReading readAll();

private:
    void clearReading(TofReading& reading) const;

    Pca9548aMux mux_;
    Vl53l0xSensor sensors_[SmartTraffic::TOF_SENSOR_COUNT];
    uint8_t sensorHealth_;
    bool isMuxReady_;
};

#endif  // TOF_NODE_TOFSENSORARRAY_H
