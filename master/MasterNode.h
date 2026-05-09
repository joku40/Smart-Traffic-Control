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
    struct TimingStats {
        uint32_t minUs;
        uint32_t maxUs;
        uint64_t totalUs;
        uint32_t samples;
    };

    void updateIntersections(uint32_t nowMs);
    void updateOutputs(uint32_t nowMs);
    void recordTimingSample(TimingStats& stats, uint32_t durationUs);
    void maybePrintTimingReport(uint32_t nowMs);

    DataReceiver dataReceiver_;
    SensorEventBus eventBus_;
    TrafficModel trafficModel_;
    FailsafeManager failsafeManager_;
    ModeController modeController_;
    IntersectionController intersections_[SmartTraffic::INTERSECTION_COUNT];
    LedController ledController_;
    ButtonReader buttonReader_;
    PedestrianManager pedestrianManager_;
    TimingStats rxStats_;
    TimingStats strategyStats_;
    TimingStats ioStats_;
    TimingStats loopStats_;
    uint32_t lastTimingReportMs_;
};

#endif  // MASTER_MASTERNODE_H
