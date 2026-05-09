#ifndef MASTER_DATARECEIVER_H
#define MASTER_DATARECEIVER_H

#include "SensorEventBus.h"

#include <SmartTrafficShared.h>
#include <esp_idf_version.h>
#include <stdint.h>

class DataReceiver {
public:
    DataReceiver();

    bool begin();
    void process(uint32_t nowMs, SensorEventBus& eventBus);

private:
    static constexpr uint8_t QUEUE_CAPACITY = 8;
    static constexpr uint8_t MAX_PACKET_SIZE = sizeof(SmartTraffic::TofMessage);

    struct ReceivedPacket {
        uint8_t data[MAX_PACKET_SIZE];
        uint8_t length;
        uint32_t rxMillis;
    };

#if ESP_IDF_VERSION_MAJOR >= 5
    static void onReceive(const esp_now_recv_info_t* receiveInfo, const uint8_t* data, int length);
#else
    static void onReceive(const uint8_t* mac, const uint8_t* data, int length);
#endif
    static void enqueuePacket(const uint8_t* data, int length);
    bool popPacket(ReceivedPacket& packet);
    bool dispatchPacket(const ReceivedPacket& packet, SensorEventBus& eventBus);
    bool isSequenceAccepted(uint8_t nodeId, uint8_t sequenceNumber);

    volatile uint8_t writeIndex_;
    volatile uint8_t readIndex_;
    volatile uint8_t packetCount_;
    ReceivedPacket queue_[QUEUE_CAPACITY];
    uint8_t lastSequenceByNode_[256];
    bool hasSequenceByNode_[256];
};

#endif  // MASTER_DATARECEIVER_H
