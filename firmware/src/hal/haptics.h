// haptics: DRV2605L (I2C 0x5A) driving an LRA from the ROM effect library.
// Playback is fire-and-forget: the sequence (with its waits) runs on the chip.
#pragma once
#include <Arduino.h>
#include <Wire.h>

#include "../core/haptic_map.h"

class Haptics {
 public:
  bool begin(TwoWire& wire, int enable_pin);
  bool present() const { return present_; }

  void play(const aero::HapticSequence& seq);
  void standby();

  // Optional LRA auto-calibration. rated_v / clamp_v are register codes from
  // the DRV2605L datasheet formulas for your motor's rated and peak voltage.
  bool autoCalibrate(uint8_t rated_v, uint8_t clamp_v);

 private:
  bool write(uint8_t reg, uint8_t value);
  bool read(uint8_t reg, uint8_t* value);

  TwoWire* wire_ = nullptr;
  bool present_ = false;
};
