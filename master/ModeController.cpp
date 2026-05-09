#include "ModeController.h"

PhaseDecision ModeController::evaluate(uint8_t intersectionIndex,
                                       DirectionAxis currentAxis,
                                       const TrafficModel& trafficModel,
                                       const FailsafeManager& failsafeManager,
                                       const PedestrianManager& pedestrianManager,
                                       uint32_t nowMs) const {
    SmartTraffic::OperatingMode operatingMode = failsafeManager.getOperatingMode();
    if (operatingMode == SmartTraffic::OperatingMode::Normal
        && !trafficModel.hasRecentTrafficActivity(nowMs, NIGHT_ACTIVITY_TIMEOUT_MS)) {
        operatingMode = SmartTraffic::OperatingMode::Night;
    }
    DirectionAxis waitingAxis = currentAxis == DirectionAxis::NorthSouth
        ? DirectionAxis::EastWest
        : DirectionAxis::NorthSouth;
    uint8_t currentDemand = trafficModel.getDemand(intersectionIndex, currentAxis, nowMs);
    uint8_t waitingDemand = trafficModel.getDemand(intersectionIndex, waitingAxis, nowMs);
    bool isPedestrianForced = pedestrianManager.shouldForceService(intersectionIndex, waitingAxis, nowMs);
    PhaseDecision decision = {};
    decision.operatingMode = operatingMode;
    decision.forceFailsafe = operatingMode == SmartTraffic::OperatingMode::Failsafe;
    decision.preferredAxis = waitingDemand > currentDemand || isPedestrianForced ? waitingAxis : currentAxis;
    decision.greenTimeMs = calculateGreenTime(currentDemand, waitingDemand, isPedestrianForced);
    if (operatingMode == SmartTraffic::OperatingMode::Night) {
        decision.preferredAxis = waitingAxis;
        decision.greenTimeMs = SmartTraffic::MIN_GREEN_TIME_MS;
    }
    if (operatingMode == SmartTraffic::OperatingMode::TimerFallback || operatingMode == SmartTraffic::OperatingMode::Init) {
        decision.preferredAxis = waitingAxis;
        decision.greenTimeMs = SmartTraffic::DEFAULT_GREEN_TIME_MS;
    }
    return decision;
}

uint32_t ModeController::calculateGreenTime(uint8_t currentDemand, uint8_t waitingDemand, bool isPedestrianForced) const {
    if (isPedestrianForced) {
        return SmartTraffic::MIN_GREEN_TIME_MS;
    }
    if (currentDemand == 0 && waitingDemand > 0) {
        return SmartTraffic::MIN_GREEN_TIME_MS;
    }
    if (currentDemand == 0 && waitingDemand == 0) {
        return SmartTraffic::DEFAULT_GREEN_TIME_MS;
    }
    if (waitingDemand > currentDemand * 2) {
        return SmartTraffic::MIN_GREEN_TIME_MS;
    }
    if (currentDemand > waitingDemand * 2) {
        return SmartTraffic::MAX_GREEN_TIME_MS;
    }
    return SmartTraffic::DEFAULT_GREEN_TIME_MS;
}
