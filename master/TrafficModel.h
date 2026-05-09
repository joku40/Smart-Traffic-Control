#ifndef MASTER_TRAFFICMODEL_H
#define MASTER_TRAFFICMODEL_H

#include "TrafficTypes.h"

#include <SmartTrafficShared.h>

class TrafficModel {
public:
    TrafficModel();

    void applyCameraData(const SmartTraffic::CamMessage& message, uint32_t rxMillis);
    void applyTofData(const SmartTraffic::TofMessage& message, uint32_t rxMillis);
    uint8_t getDemand(uint8_t intersectionIndex, DirectionAxis axis, uint32_t nowMs) const;
    uint16_t getTotalDemand(uint32_t nowMs) const;
    bool hasRecentTrafficActivity(uint32_t nowMs, uint32_t activityWindowMs) const;
    bool hasVehiclePresence(uint8_t approachIndex, uint32_t nowMs) const;

private:
    struct ApproachState {
        uint8_t cameraCount;
        uint8_t confidence;
        bool tofPresent;
        uint32_t lastCameraRxMs;
        uint32_t lastTofRxMs;
    };

    bool isCameraFresh(const ApproachState& approach, uint32_t nowMs) const;
    bool isTofFresh(const ApproachState& approach, uint32_t nowMs) const;
    uint8_t getApproachDemand(uint8_t approachIndex, uint32_t nowMs) const;

    ApproachState approaches_[SmartTraffic::VEHICLE_APPROACH_COUNT];
};

#endif  // MASTER_TRAFFICMODEL_H
