#include "TofNode.h"
#include "board_config.h"

#include <Arduino.h>

TofSensorArray sensorArray(TOF_NODE_PCA9548A_ADDRESS);
TofNode tofNode(NODE_ID, MASTER_MAC, sensorArray);

void setup() {
    Serial.begin(115200);
    Serial.setDebugOutput(true);
    Serial.println();
    if (!tofNode.begin()) {
        Serial.println("TofNode startup completed with degraded status");
    }
}

void loop() {
    tofNode.update(millis());
    delay(5);
}
