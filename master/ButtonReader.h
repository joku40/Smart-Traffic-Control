#ifndef MASTER_BUTTONREADER_H
#define MASTER_BUTTONREADER_H

#include <SmartTrafficShared.h>

#include <stdint.h>

class ButtonReader {
public:
    ButtonReader();

    void begin();
    void update(uint32_t nowMs);
    bool consumePress(uint8_t groupIndex);

private:
    uint8_t pins_[SmartTraffic::PEDESTRIAN_GROUP_COUNT];
    bool stableState_[SmartTraffic::PEDESTRIAN_GROUP_COUNT];
    bool lastReadState_[SmartTraffic::PEDESTRIAN_GROUP_COUNT];
    bool pendingPress_[SmartTraffic::PEDESTRIAN_GROUP_COUNT];
    uint32_t lastChangeMs_[SmartTraffic::PEDESTRIAN_GROUP_COUNT];
};

#endif  // MASTER_BUTTONREADER_H
