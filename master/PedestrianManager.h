#ifndef MASTER_PEDESTRIANMANAGER_H
#define MASTER_PEDESTRIANMANAGER_H

#include "ButtonReader.h"
#include "TrafficTypes.h"

#include <SmartTrafficShared.h>

class PedestrianManager {
public:
    PedestrianManager();

    void update(ButtonReader& buttonReader, uint32_t nowMs);
    bool hasRequest(uint8_t intersectionIndex, DirectionAxis axis) const;
    bool shouldForceService(uint8_t intersectionIndex, DirectionAxis axis, uint32_t nowMs) const;
    void clearRequest(uint8_t intersectionIndex, DirectionAxis axis);

private:
    bool requestActive_[SmartTraffic::PEDESTRIAN_GROUP_COUNT];
    uint32_t requestStartedMs_[SmartTraffic::PEDESTRIAN_GROUP_COUNT];
};

#endif  // MASTER_PEDESTRIANMANAGER_H
