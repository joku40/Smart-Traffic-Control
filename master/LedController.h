#ifndef MASTER_LEDCONTROLLER_H
#define MASTER_LEDCONTROLLER_H

#include "TrafficTypes.h"

#include <stdint.h>

class LedController {
public:
    LedController();

    void begin();
    void applyOutputs(const IntersectionOutput outputs[SmartTraffic::INTERSECTION_COUNT]);
    void setFailsafeBlink(bool isOn);
    void flush();

private:
    void setIntersectionVehicleBits(uint8_t intersectionIndex, const IntersectionOutput& output);
    void setVehicleGroup(uint8_t baseBit, bool isRed, bool isYellow, bool isGreen);
    void setBit(uint8_t bitIndex, bool isOn);
    void writeRegisterValue();

    uint32_t bits_;
    uint32_t lastBits_;
    bool isDirty_;
};

#endif  // MASTER_LEDCONTROLLER_H
