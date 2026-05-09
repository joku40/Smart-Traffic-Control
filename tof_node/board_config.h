#ifndef TOF_NODE_BOARD_CONFIG_H
#define TOF_NODE_BOARD_CONFIG_H

#include <stdint.h>

#define NODE_ID 0x10

static const uint8_t MASTER_MAC[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

#define TOF_NODE_I2C_SDA_PIN 8
#define TOF_NODE_I2C_SCL_PIN 9
#define TOF_NODE_PCA9548A_ADDRESS 0x70

#endif  // TOF_NODE_BOARD_CONFIG_H
