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
    TofReading readAll(uint32_t nowMs);
    bool isReady() const;

private:
    static constexpr uint32_t MUX_REINIT_INTERVAL_MS = 2000;
    static constexpr uint32_t SENSOR_REINIT_INTERVAL_MS = 1000;

    void clearReading(TofReading& reading) const;
    bool tryReinitializeMux(uint32_t nowMs);
    void tryReinitializeFailedSensors(uint32_t nowMs);

    Pca9548aMux mux_;
    Vl53l0xSensor sensors_[SmartTraffic::TOF_SENSOR_COUNT];
    uint8_t sensorHealth_;
    bool isMuxReady_;
    uint32_t lastMuxReinitMs_;
    uint32_t lastSensorReinitMs_;
};

#endif  // TOF_NODE_TOFSENSORARRAY_H
