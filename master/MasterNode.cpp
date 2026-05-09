#include "MasterNode.h"

#include "board_config.h"

#include <Arduino.h>
#include <limits.h>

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
      pedestrianManager_(),
      rxStats_{UINT32_MAX, 0, 0, 0},
      strategyStats_{UINT32_MAX, 0, 0, 0},
      ioStats_{UINT32_MAX, 0, 0, 0},
      loopStats_{UINT32_MAX, 0, 0, 0},
      lastTimingReportMs_(0) {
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
    uint32_t loopStartUs = micros();
    uint32_t rxStartUs = micros();
    dataReceiver_.process(nowMs, eventBus_);
    uint32_t rxEndUs = micros();
    recordTimingSample(rxStats_, rxEndUs - rxStartUs);
    failsafeManager_.update(nowMs);
    uint32_t strategyStartUs = micros();
    buttonReader_.update(nowMs);
    pedestrianManager_.update(buttonReader_, nowMs);
    updateIntersections(nowMs);
    uint32_t strategyEndUs = micros();
    recordTimingSample(strategyStats_, strategyEndUs - strategyStartUs);
    uint32_t ioStartUs = micros();
    updateOutputs(nowMs);
    uint32_t ioEndUs = micros();
    recordTimingSample(ioStats_, ioEndUs - ioStartUs);
    recordTimingSample(loopStats_, ioEndUs - loopStartUs);
    maybePrintTimingReport(nowMs);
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

void MasterNode::recordTimingSample(TimingStats& stats, uint32_t durationUs) {
    if (durationUs < stats.minUs) {
        stats.minUs = durationUs;
    }
    if (durationUs > stats.maxUs) {
        stats.maxUs = durationUs;
    }
    stats.totalUs += durationUs;
    stats.samples++;
}

void MasterNode::maybePrintTimingReport(uint32_t nowMs) {
    static constexpr uint32_t TIMING_REPORT_INTERVAL_MS = 1000;
    if (lastTimingReportMs_ != 0 && nowMs - lastTimingReportMs_ < TIMING_REPORT_INTERVAL_MS) {
        return;
    }
    lastTimingReportMs_ = nowMs;
    if (loopStats_.samples == 0) {
        return;
    }
    uint32_t rxAvgUs = rxStats_.samples == 0 ? 0 : static_cast<uint32_t>(rxStats_.totalUs / rxStats_.samples);
    uint32_t strategyAvgUs = strategyStats_.samples == 0 ? 0 : static_cast<uint32_t>(strategyStats_.totalUs / strategyStats_.samples);
    uint32_t ioAvgUs = ioStats_.samples == 0 ? 0 : static_cast<uint32_t>(ioStats_.totalUs / ioStats_.samples);
    uint32_t loopAvgUs = static_cast<uint32_t>(loopStats_.totalUs / loopStats_.samples);
    Serial.printf("[timing] rx(us) min/avg/max=%lu/%lu/%lu strategy=%lu/%lu/%lu io=%lu/%lu/%lu loop=%lu/%lu/%lu\n",
                  static_cast<unsigned long>(rxStats_.minUs == UINT32_MAX ? 0 : rxStats_.minUs),
                  static_cast<unsigned long>(rxAvgUs),
                  static_cast<unsigned long>(rxStats_.maxUs),
                  static_cast<unsigned long>(strategyStats_.minUs == UINT32_MAX ? 0 : strategyStats_.minUs),
                  static_cast<unsigned long>(strategyAvgUs),
                  static_cast<unsigned long>(strategyStats_.maxUs),
                  static_cast<unsigned long>(ioStats_.minUs == UINT32_MAX ? 0 : ioStats_.minUs),
                  static_cast<unsigned long>(ioAvgUs),
                  static_cast<unsigned long>(ioStats_.maxUs),
                  static_cast<unsigned long>(loopStats_.minUs == UINT32_MAX ? 0 : loopStats_.minUs),
                  static_cast<unsigned long>(loopAvgUs),
                  static_cast<unsigned long>(loopStats_.maxUs));
    rxStats_ = {UINT32_MAX, 0, 0, 0};
    strategyStats_ = {UINT32_MAX, 0, 0, 0};
    ioStats_ = {UINT32_MAX, 0, 0, 0};
    loopStats_ = {UINT32_MAX, 0, 0, 0};
}
