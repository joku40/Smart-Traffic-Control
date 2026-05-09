#include "MasterNode.h"

#include <Arduino.h>

MasterNode masterNode;

void setup() {
    Serial.begin(115200);
    Serial.setDebugOutput(true);
    Serial.println();
    if (!masterNode.begin()) {
        Serial.println("MasterNode startup completed with degraded radio status");
    }
}

void loop() {
    uint32_t nowMs = millis();
    masterNode.update(nowMs);
    delay(SmartTraffic::MASTER_LOOP_TARGET_MS);
}
