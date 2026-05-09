#include "IntersectionController.h"

IntersectionController::IntersectionController(uint8_t intersectionIndex)
    : intersectionIndex_(intersectionIndex),
      phase_(SmartTraffic::Phase::GreenNs),
      currentAxis_(DirectionAxis::NorthSouth),
      nextAxis_(DirectionAxis::EastWest),
      phaseStartedMs_(0),
      currentGreenTimeMs_(SmartTraffic::DEFAULT_GREEN_TIME_MS),
      pedestrianServiceAxis_(DirectionAxis::NorthSouth),
      hasActivePedestrianService_(false),
      isPedestrianNsGreen_(false),
      isPedestrianEwGreen_(false) {
}

void IntersectionController::begin(uint32_t nowMs) {
    enterPhase(SmartTraffic::Phase::GreenNs, nowMs);
}

void IntersectionController::update(const PhaseDecision& decision, PedestrianManager& pedestrianManager, uint32_t nowMs) {
    if (decision.forceFailsafe) {
        enterPhase(SmartTraffic::Phase::AllRed, nowMs);
        return;
    }
    if (phase_ == SmartTraffic::Phase::GreenNs || phase_ == SmartTraffic::Phase::GreenEw) {
        currentGreenTimeMs_ = decision.greenTimeMs;
        uint32_t minimumGreenTimeMs = hasActivePedestrianService_ ? SmartTraffic::PED_MIN_GREEN_MS : currentGreenTimeMs_;
        if (hasElapsed(nowMs, minimumGreenTimeMs) && decision.preferredAxis != currentAxis_) {
            hasActivePedestrianService_ = false;
            nextAxis_ = decision.preferredAxis;
            enterPhase(currentAxis_ == DirectionAxis::NorthSouth ? SmartTraffic::Phase::YellowNs : SmartTraffic::Phase::YellowEw, nowMs);
        }
        return;
    }
    if ((phase_ == SmartTraffic::Phase::YellowNs || phase_ == SmartTraffic::Phase::YellowEw) && hasElapsed(nowMs, SmartTraffic::YELLOW_TIME_MS)) {
        enterPhase(SmartTraffic::Phase::AllRed, nowMs);
        return;
    }
    if (phase_ == SmartTraffic::Phase::AllRed && hasElapsed(nowMs, SmartTraffic::ALL_RED_CLEARANCE_MS)) {
        if (pedestrianManager.hasRequest(intersectionIndex_, nextAxis_)) {
            enterPhase(SmartTraffic::Phase::PedPrestart, nowMs);
            return;
        }
        enterPhase(nextAxis_ == DirectionAxis::NorthSouth ? SmartTraffic::Phase::GreenNs : SmartTraffic::Phase::GreenEw, nowMs);
        return;
    }
    if (phase_ == SmartTraffic::Phase::PedPrestart && hasElapsed(nowMs, SmartTraffic::PED_PRESTART_DELAY_MS)) {
        pedestrianManager.clearRequest(intersectionIndex_, nextAxis_);
        hasActivePedestrianService_ = true;
        pedestrianServiceAxis_ = nextAxis_;
        enterPhase(nextAxis_ == DirectionAxis::NorthSouth ? SmartTraffic::Phase::GreenNs : SmartTraffic::Phase::GreenEw, nowMs);
    }
}

IntersectionOutput IntersectionController::getOutput() const {
    IntersectionOutput output = {};
    output.phase = phase_;
    output.activeAxis = currentAxis_;
    output.isPedestrianNsGreen = isPedestrianNsGreen_;
    output.isPedestrianEwGreen = isPedestrianEwGreen_;
    return output;
}

DirectionAxis IntersectionController::getCurrentAxis() const {
    return currentAxis_;
}

void IntersectionController::enterPhase(SmartTraffic::Phase phase, uint32_t nowMs) {
    phase_ = phase;
    phaseStartedMs_ = nowMs;
    bool canShowPedestrianGreen = phase == SmartTraffic::Phase::PedPrestart
        || phase == SmartTraffic::Phase::GreenNs
        || phase == SmartTraffic::Phase::GreenEw;
    isPedestrianNsGreen_ = canShowPedestrianGreen && hasActivePedestrianService_ && pedestrianServiceAxis_ == DirectionAxis::NorthSouth;
    isPedestrianEwGreen_ = canShowPedestrianGreen && hasActivePedestrianService_ && pedestrianServiceAxis_ == DirectionAxis::EastWest;
    if (phase == SmartTraffic::Phase::GreenNs) {
        currentAxis_ = DirectionAxis::NorthSouth;
        nextAxis_ = DirectionAxis::EastWest;
        return;
    }
    if (phase == SmartTraffic::Phase::GreenEw) {
        currentAxis_ = DirectionAxis::EastWest;
        nextAxis_ = DirectionAxis::NorthSouth;
        return;
    }
    if (phase == SmartTraffic::Phase::PedPrestart) {
        hasActivePedestrianService_ = true;
        pedestrianServiceAxis_ = nextAxis_;
        isPedestrianNsGreen_ = nextAxis_ == DirectionAxis::NorthSouth;
        isPedestrianEwGreen_ = nextAxis_ == DirectionAxis::EastWest;
    }
}

bool IntersectionController::hasElapsed(uint32_t nowMs, uint32_t durationMs) const {
    return nowMs - phaseStartedMs_ >= durationMs;
}
