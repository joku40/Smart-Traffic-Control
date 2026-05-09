#include <AUnit.h>

#include "../../master/FailsafeManager.h"
#include "../../master/ModeController.h"
#include "../../master/PedestrianManager.h"
#include "../../master/TrafficModel.h"

// Compile implementation units directly into the test sketch.
#include "../../master/FailsafeManager.cpp"
#include "../../master/ModeController.cpp"
#include "../../master/PedestrianManager.cpp"
#include "../../master/TrafficModel.cpp"

using namespace aunit;

namespace {

void markAllNodesHealthy(FailsafeManager& manager, uint32_t nowMs) {
    for (uint8_t nodeId = SmartTraffic::FIRST_CAM_NODE_ID; nodeId <= SmartTraffic::LAST_CAM_NODE_ID; nodeId++) {
        manager.recordNodePacket(nodeId, nowMs);
        manager.recordNodePacket(nodeId, nowMs + 1);
        manager.recordNodePacket(nodeId, nowMs + 2);
    }
    manager.recordNodePacket(SmartTraffic::TOF_NODE_ID, nowMs);
    manager.recordNodePacket(SmartTraffic::TOF_NODE_ID, nowMs + 1);
    manager.recordNodePacket(SmartTraffic::TOF_NODE_ID, nowMs + 2);
}

}  // namespace

test(failsafe_starts_in_init_before_all_nodes_seen) {
    FailsafeManager manager;
    manager.update(100);
    assertEqual(static_cast<uint8_t>(SmartTraffic::OperatingMode::Init),
                static_cast<uint8_t>(manager.getOperatingMode()));
}

test(failsafe_switches_to_normal_when_all_nodes_healthy) {
    FailsafeManager manager;
    markAllNodesHealthy(manager, 100);
    manager.update(200);
    assertEqual(static_cast<uint8_t>(SmartTraffic::OperatingMode::Normal),
                static_cast<uint8_t>(manager.getOperatingMode()));
}

test(failsafe_switches_to_degraded_when_more_than_three_cams_degraded) {
    FailsafeManager manager;
    markAllNodesHealthy(manager, 100);
    manager.update(100);
    manager.update(100 + SmartTraffic::NODE_TIMEOUT_DEGRADE_MS + 10);
    for (uint8_t nodeId = 0x05; nodeId <= 0x08; nodeId++) {
        manager.recordNodePacket(nodeId, 100 + SmartTraffic::NODE_TIMEOUT_DEGRADE_MS + 20);
        manager.recordNodePacket(nodeId, 100 + SmartTraffic::NODE_TIMEOUT_DEGRADE_MS + 21);
        manager.recordNodePacket(nodeId, 100 + SmartTraffic::NODE_TIMEOUT_DEGRADE_MS + 22);
    }
    manager.recordNodePacket(SmartTraffic::TOF_NODE_ID, 100 + SmartTraffic::NODE_TIMEOUT_DEGRADE_MS + 23);
    manager.recordNodePacket(SmartTraffic::TOF_NODE_ID, 100 + SmartTraffic::NODE_TIMEOUT_DEGRADE_MS + 24);
    manager.recordNodePacket(SmartTraffic::TOF_NODE_ID, 100 + SmartTraffic::NODE_TIMEOUT_DEGRADE_MS + 25);
    manager.update(100 + SmartTraffic::NODE_TIMEOUT_DEGRADE_MS + 30);
    assertEqual(static_cast<uint8_t>(SmartTraffic::OperatingMode::Degraded),
                static_cast<uint8_t>(manager.getOperatingMode()));
}

test(failsafe_switches_to_timer_fallback_when_tof_missing) {
    FailsafeManager manager;
    markAllNodesHealthy(manager, 100);
    manager.update(100);
    uint32_t nowMs = 100 + SmartTraffic::NODE_TIMEOUT_FAIL_MS + 20;
    for (uint8_t nodeId = SmartTraffic::FIRST_CAM_NODE_ID; nodeId <= SmartTraffic::LAST_CAM_NODE_ID; nodeId++) {
        manager.recordNodePacket(nodeId, nowMs);
        manager.recordNodePacket(nodeId, nowMs + 1);
        manager.recordNodePacket(nodeId, nowMs + 2);
    }
    manager.update(nowMs + 10);
    assertEqual(static_cast<uint8_t>(SmartTraffic::OperatingMode::TimerFallback),
                static_cast<uint8_t>(manager.getOperatingMode()));
}

test(mode_controller_enters_night_when_no_recent_activity) {
    FailsafeManager manager;
    markAllNodesHealthy(manager, 100);
    manager.update(200);
    TrafficModel trafficModel;
    PedestrianManager pedestrianManager;
    ModeController modeController;
    PhaseDecision decision = modeController.evaluate(0,
                                                     DirectionAxis::NorthSouth,
                                                     trafficModel,
                                                     manager,
                                                     pedestrianManager,
                                                     70000);
    assertEqual(static_cast<uint8_t>(SmartTraffic::OperatingMode::Night),
                static_cast<uint8_t>(decision.operatingMode));
}

test(traffic_model_uses_tof_fallback_when_camera_confidence_low) {
    TrafficModel model;
    SmartTraffic::CamMessage cam = {};
    cam.nodeId = 0x01;
    cam.vehicleCount = 5;
    cam.confidence = static_cast<uint8_t>(SmartTraffic::CAM_MIN_CONFIDENCE_PERCENT - 1);
    model.applyCameraData(cam, 100);
    SmartTraffic::TofMessage tof = {};
    tof.presenceBitmap = 0x01;
    model.applyTofData(tof, 110);
    uint8_t demand = model.getDemand(0, DirectionAxis::NorthSouth, 120);
    assertEqual(1, demand);
}

void setup() {
    Serial.begin(115200);
}

void loop() {
    TestRunner::run();
}
