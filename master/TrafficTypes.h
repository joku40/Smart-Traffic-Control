#ifndef MASTER_TRAFFICTYPES_H
#define MASTER_TRAFFICTYPES_H

#include <SmartTrafficShared.h>

#include <stdint.h>

enum class DirectionAxis : uint8_t {
    NorthSouth = 0,
    EastWest = 1
};

struct PhaseDecision {
    DirectionAxis preferredAxis;
    uint32_t greenTimeMs;
    SmartTraffic::OperatingMode operatingMode;
    bool forceFailsafe;
};

struct IntersectionOutput {
    SmartTraffic::Phase phase;
    DirectionAxis activeAxis;
    bool isPedestrianNsGreen;
    bool isPedestrianEwGreen;
};

constexpr uint8_t getPedestrianGroupIndex(uint8_t intersectionIndex, DirectionAxis axis) {
    return static_cast<uint8_t>(intersectionIndex * 2 + static_cast<uint8_t>(axis));
}

#endif  // MASTER_TRAFFICTYPES_H
