#ifndef MASTER_MASTERNODE_H
#define MASTER_MASTERNODE_H

#include "ButtonReader.h"
#include "DataReceiver.h"
#include "FailsafeManager.h"
#include "IntersectionController.h"
#include "LedController.h"
#include "ModeController.h"
#include "PedestrianManager.h"
#include "SensorEventBus.h"
#include "TrafficModel.h"

#include <SmartTrafficShared.h>

class MasterNode : public SmartTraffic::BaseNode {
public:
    MasterNode();

    bool begin() override;
    void update(uint32_t nowMs) override;

private:
    void updateIntersections(uint32_t nowMs);
    void updateOutputs(uint32_t nowMs);

    DataReceiver dataReceiver_;
    SensorEventBus eventBus_;
    TrafficModel trafficModel_;
    FailsafeManager failsafeManager_;
    ModeController modeController_;
    IntersectionController intersections_[SmartTraffic::INTERSECTION_COUNT];
    LedController ledController_;
    ButtonReader buttonReader_;
    PedestrianManager pedestrianManager_;
};

#endif  // MASTER_MASTERNODE_H
