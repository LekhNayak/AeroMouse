#include "fuel_gauge.h"

#include "../core/battery_monitor.h"
#include "pins.h"

namespace {
const uint8_t kAddr = 0x36;
const uint8_t REG_VCELL = 0x02;    // 78.125 uV / LSB
const uint8_t REG_SOC = 0x04;      // 1/256 % / LSB
const uint8_t REG_VERSION = 0x08;  // 0x001x on MAX17048/49
}  // namespace

bool FuelGauge::begin(TwoWire& wire) {
  wire_ = &wire;
  uint16_t version = 0;
  present_ = readReg(REG_VERSION, &version) && (version & 0xFFF0) == 0x0010;

  // XIAO nRF52840: the VBAT divider is enabled by driving P0.14 low. Keep it
  // low; Seeed warns against leaving it high with a battery attached.
  pinMode(pins::VBAT_READ_EN, OUTPUT);
  digitalWrite(pins::VBAT_READ_EN, LOW);
  return present_;
}

bool FuelGauge::readReg(uint8_t reg, uint16_t* value) {
  wire_->beginTransmission(kAddr);
  wire_->write(reg);
  if (wire_->endTransmission(false) != 0) return false;
  if (wire_->requestFrom(kAddr, (uint8_t)2) != 2) return false;
  uint8_t hi = wire_->read();
  uint8_t lo = wire_->read();
  *value = (uint16_t)((hi << 8) | lo);
  return true;
}

float FuelGauge::readVbatAdc() {
  // 1 MOhm / 510 kOhm divider; 12-bit ADC on the default 3.6 V reference.
  analogReadResolution(12);
  uint32_t sum = 0;
  for (int i = 0; i < 8; ++i) sum += analogRead(pins::VBAT_ADC);
  float adc_v = (sum / 8.0f) / 4095.0f * 3.6f;
  return adc_v * (1510.0f / 510.0f);
}

bool FuelGauge::read(float* percent, float* volts) {
  if (present_) {
    uint16_t vcell = 0, soc = 0;
    if (readReg(REG_VCELL, &vcell) && readReg(REG_SOC, &soc)) {
      *volts = vcell * 78.125e-6f;
      *percent = soc / 256.0f;
      if (*percent > 100.0f) *percent = 100.0f;
      return true;
    }
    // Chip stopped answering: fall through to the ADC.
  }
  float v = readVbatAdc();
  if (v <= 0) return false;
  *volts = v;
  *percent = aero::voltageToPercent(v);
  return true;
}
