// XIAO nRF52840 Sense pin map (spec section 6). Arduino pin n == XIAO Dn.
#pragma once
#include <stdint.h>

#include "../core/types.h"

namespace pins {

// Sensed electrodes: INPUT_PULLUP (~13 kOhm), 1 kOhm series + TVS per line.
// Contact with a ground-tied patch (thumb, middle side) pulls the pin low.
const uint8_t INDEX_PAD = 0;   // D0, also the deep-sleep wake pin
const uint8_t INDEX_SIDE = 1;  // D1, clutch
const uint8_t MIDDLE_PAD = 2;  // D2
const uint8_t RING = 3;        // D3
const uint8_t PINKY = 6;       // D6

// D4 = SDA, D5 = SCL: external I2C (Wire) for MAX17048 (0x36) and DRV2605L (0x5A).
const uint8_t GAUGE_ALERT = 9;  // D9, optional, unused by v1 firmware
const uint8_t HAPTIC_EN = 10;   // D10, optional DRV2605L EN
const uint8_t OLED_ADDR = 0x3C; // SSD1306 128x32 on the same bus (0x36 gauge, 0x5A haptics)

// On-board pins outside the D0-D10 header (Seeed XIAO nRF52840 variant
// numbering, checked against variants/Seeed_XIAO_nRF52840_Sense/variant.cpp).
const uint8_t VBAT_READ_EN = 14;  // P0.14: drive LOW to enable the VBAT divider; keep it low
const uint8_t VBAT_ADC = 32;      // P0.31: VBAT through 1 MOhm / 510 kOhm
const uint8_t CHARGE_HICHG = 22;  // P0.13: LOW = 100 mA charge, HIGH = 50 mA (BQ25100)

// Pin for each aero::Pad, in Pad order.
const uint8_t kPadPins[aero::PAD_COUNT] = {INDEX_PAD, INDEX_SIDE, MIDDLE_PAD, RING, PINKY};

}  // namespace pins

// IMU mounting: maps raw LSM6DS3 axes into the device frame of core/types.h
// (+x fingertips, +y thumb, +z out of the back of the hand).
// kImuAxis[i] = which raw axis feeds device axis i; kImuSign[i] = its sign.
// Check after mounting with the serial "imu" command: hand flat should show
// roll ~0; dipping the fingertips should give positive pitch; swinging them
// toward the thumb should give positive yaw.
namespace imu_mount {
const uint8_t kImuAxis[3] = {0, 1, 2};
const int8_t kImuSign[3] = {+1, +1, +1};

inline aero::Vec3 remap(float rx, float ry, float rz) {
  const float raw[3] = {rx, ry, rz};
  aero::Vec3 v;
  v.x = kImuSign[0] * raw[kImuAxis[0]];
  v.y = kImuSign[1] * raw[kImuAxis[1]];
  v.z = kImuSign[2] * raw[kImuAxis[2]];
  return v;
}
}  // namespace imu_mount
