// fuel_gauge: MAX17048 state of charge over I2C (0x36), with a fallback to the
// XIAO's VBAT divider + voltage lookup when the chip is missing.
#pragma once
#include <Arduino.h>
#include <Wire.h>

class FuelGauge {
 public:
  // Returns true if a MAX17048 answered. Without one, read() uses the ADC.
  bool begin(TwoWire& wire);
  bool present() const { return present_; }

  // percent 0..100, volts = cell voltage. Returns false if nothing could be read.
  bool read(float* percent, float* volts);

  const char* source() const { return present_ ? "MAX17048" : "voltage lookup"; }

 private:
  bool readReg(uint8_t reg, uint16_t* value);
  float readVbatAdc();

  TwoWire* wire_ = nullptr;
  bool present_ = false;
};
