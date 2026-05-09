#ifndef MASTER_INTERSECTIONCONTROLLER_H
#define MASTER_INTERSECTIONCONTROLLER_H

#include "PedestrianManager.h"
#include "TrafficTypes.h"

class IntersectionController {
public:
    explicit IntersectionController(uint8_t intersectionIndex);

    void begin(uint32_t nowMs);
    void update(const PhaseDecision& decision, PedestrianManager& pedestrianManager, uint32_t nowMs);
    IntersectionOutput getOutput() const;
    DirectionAxis getCurrentAxis() const;

private:
    void enterPhase(SmartTraffic::Phase phase, uint32_t nowMs);
    bool hasElapsed(uint32_t nowMs, uint32_t durationMs) const;

    uint8_t intersectionIndex_;
    SmartTraffic::Phase phase_;
    DirectionAxis currentAxis_;
    DirectionAxis nextAxis_;
    uint32_t phaseStartedMs_;
    uint32_t currentGreenTimeMs_;
    DirectionAxis pedestrianServiceAxis_;
    bool hasActivePedestrianService_;
    bool isPedestrianNsGreen_;
    bool isPedestrianEwGreen_;
};

#endif  // MASTER_INTERSECTIONCONTROLLER_H
