#include "CamNode.h"
#include "board_config.h"

#include <Arduino.h>

CameraDriver cameraDriver;
Inferencer inferencer;
CamNode camNode(NODE_ID, MASTER_MAC, cameraDriver, inferencer);

void setup() {
    Serial.begin(115200);
    Serial.setDebugOutput(true);
    Serial.println();
    if (!camNode.begin()) {
        Serial.println("CamNode startup completed with degraded status");
    }
}

void loop() {
    camNode.update(millis());
    delay(5);
}
