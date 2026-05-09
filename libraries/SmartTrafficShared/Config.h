#ifndef SMART_TRAFFIC_SHARED_CONFIG_H
#define SMART_TRAFFIC_SHARED_CONFIG_H

#include <stdint.h>

namespace SmartTraffic {

static constexpr uint8_t INTERSECTION_COUNT = 2;
static constexpr uint8_t DIRECTIONS_PER_INTERSECTION = 4;
static constexpr uint8_t VEHICLE_APPROACH_COUNT = 8;
static constexpr uint8_t PEDESTRIAN_GROUP_COUNT = 4;
static constexpr uint8_t TOF_SENSOR_COUNT = 8;

static constexpr uint32_t CAM_SEND_INTERVAL_MS = 200;
static constexpr uint32_t TOF_SEND_INTERVAL_MS = 100;
static constexpr uint32_t HEARTBEAT_INTERVAL_MS = 1000;
static constexpr uint32_t NODE_TIMEOUT_WARN_MS = 1000;
static constexpr uint32_t NODE_TIMEOUT_DEGRADE_MS = 3000;
static constexpr uint32_t NODE_TIMEOUT_FAIL_MS = 10000;
static constexpr uint32_t MASTER_LOOP_TARGET_MS = 10;

static constexpr uint32_t MIN_GREEN_TIME_MS = 3000;
static constexpr uint32_t DEFAULT_GREEN_TIME_MS = 8000;
static constexpr uint32_t MAX_GREEN_TIME_MS = 15000;
static constexpr uint32_t YELLOW_TIME_MS = 3000;
static constexpr uint32_t ALL_RED_CLEARANCE_MS = 1000;
static constexpr uint32_t PED_PRESTART_DELAY_MS = 1000;
static constexpr uint32_t PED_MIN_GREEN_MS = 5000;
static constexpr uint32_t PED_MAX_WAIT_MS = 15000;
static constexpr uint32_t GREEN_WAVE_DELAY_MS = 2000;

static constexpr uint16_t TOF_PRESENCE_THRESHOLD_MM = 50;
static constexpr uint8_t CAM_MIN_CONFIDENCE_PERCENT = 60;
static constexpr uint32_t DEBOUNCE_TIME_MS = 50;

static constexpr uint8_t MASTER_SHIFT_REGISTER_DATA_PIN = 11;
static constexpr uint8_t MASTER_SHIFT_REGISTER_CLOCK_PIN = 12;
static constexpr uint8_t MASTER_SHIFT_REGISTER_LATCH_PIN = 13;

static constexpr uint8_t BUTTON_INTERSECTION_A_NS_PIN = 4;
static constexpr uint8_t BUTTON_INTERSECTION_A_EW_PIN = 5;
static constexpr uint8_t BUTTON_INTERSECTION_B_NS_PIN = 6;
static constexpr uint8_t BUTTON_INTERSECTION_B_EW_PIN = 7;

static constexpr uint8_t TOF_I2C_SDA_PIN = 8;
static constexpr uint8_t TOF_I2C_SCL_PIN = 9;
static constexpr uint8_t PCA9548A_DEFAULT_ADDRESS = 0x70;

static constexpr uint16_t TOF_NO_READING_MM = 0xFFFF;

}  // namespace SmartTraffic

#endif  // SMART_TRAFFIC_SHARED_CONFIG_H
