#ifndef MASTER_MODECONTROLLER_H
#define MASTER_MODECONTROLLER_H

#include "FailsafeManager.h"
#include "PedestrianManager.h"
#include "TrafficModel.h"
#include "TrafficTypes.h"

class ModeController {
public:
    PhaseDecision evaluate(uint8_t intersectionIndex,
                           DirectionAxis currentAxis,
                           const TrafficModel& trafficModel,
                           const FailsafeManager& failsafeManager,
                           const PedestrianManager& pedestrianManager,
                           uint32_t nowMs) const;

private:
    static constexpr uint32_t NIGHT_ACTIVITY_TIMEOUT_MS = 60000;

    uint32_t calculateGreenTime(uint8_t currentDemand, uint8_t waitingDemand, bool isPedestrianForced) const;
};

#endif  // MASTER_MODECONTROLLER_H
