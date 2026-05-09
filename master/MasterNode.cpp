#include "MasterNode.h"

#include "board_config.h"

#include <Arduino.h>

MasterNode::MasterNode()
    : SmartTraffic::BaseNode(NODE_ID),
      dataReceiver_(),
      eventBus_(),
      trafficModel_(),
      failsafeManager_(),
      modeController_(),
      intersections_{IntersectionController(0), IntersectionController(1)},
      ledController_(),
      buttonReader_(),
      pedestrianManager_() {
}

bool MasterNode::begin() {
    if (!hasValidNodeId()) {
        Serial.println("Invalid master node id");
        return false;
    }
    eventBus_.setTrafficModel(&trafficModel_);
    eventBus_.setFailsafeManager(&failsafeManager_);
    buttonReader_.begin();
    ledController_.begin();
    uint32_t nowMs = millis();
    for (uint8_t index = 0; index < SmartTraffic::INTERSECTION_COUNT; index++) {
        intersections_[index].begin(nowMs);
    }
    bool isRadioReady = dataReceiver_.begin();
    updateOutputs(nowMs);
    return isRadioReady;
}

void MasterNode::update(uint32_t nowMs) {
    dataReceiver_.process(nowMs, eventBus_);
    failsafeManager_.update(nowMs);
    buttonReader_.update(nowMs);
    pedestrianManager_.update(buttonReader_, nowMs);
    updateIntersections(nowMs);
    updateOutputs(nowMs);
}

void MasterNode::updateIntersections(uint32_t nowMs) {
    for (uint8_t index = 0; index < SmartTraffic::INTERSECTION_COUNT; index++) {
        PhaseDecision decision = modeController_.evaluate(index,
                                                          intersections_[index].getCurrentAxis(),
                                                          trafficModel_,
                                                          failsafeManager_,
                                                          pedestrianManager_,
                                                          nowMs);
        intersections_[index].update(decision, pedestrianManager_, nowMs);
    }
}

void MasterNode::updateOutputs(uint32_t nowMs) {
    if (failsafeManager_.getOperatingMode() == SmartTraffic::OperatingMode::Failsafe) {
        ledController_.setFailsafeBlink((nowMs / 500) % 2 == 0);
        ledController_.flush();
        return;
    }
    IntersectionOutput outputs[SmartTraffic::INTERSECTION_COUNT] = {};
    for (uint8_t index = 0; index < SmartTraffic::INTERSECTION_COUNT; index++) {
        outputs[index] = intersections_[index].getOutput();
    }
    ledController_.applyOutputs(outputs);
    ledController_.flush();
}
