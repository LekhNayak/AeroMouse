#include "haptics.h"

namespace {
const uint8_t kAddr = 0x5A;
const uint8_t REG_STATUS = 0x00;
const uint8_t REG_MODE = 0x01;
const uint8_t REG_RTPIN = 0x02;
const uint8_t REG_LIBRARY = 0x03;
const uint8_t REG_WAVESEQ1 = 0x04;  // ..0x0B
const uint8_t REG_GO = 0x0C;
const uint8_t REG_OVERDRIVE = 0x0D;
const uint8_t REG_SUSTAINPOS = 0x0E;
const uint8_t REG_SUSTAINNEG = 0x0F;
const uint8_t REG_BREAK = 0x10;
const uint8_t REG_AUDIOMAX = 0x13;
const uint8_t REG_RATEDV = 0x16;
const uint8_t REG_CLAMPV = 0x17;
const uint8_t REG_FEEDBACK = 0x1A;

const uint8_t MODE_INTTRIG = 0x00;
const uint8_t MODE_AUTOCAL = 0x07;
const uint8_t MODE_STANDBY = 0x40;
const uint8_t LIBRARY_LRA = 6;
}  // namespace

bool Haptics::write(uint8_t reg, uint8_t value) {
  wire_->beginTransmission(kAddr);
  wire_->write(reg);
  wire_->write(value);
  return wire_->endTransmission() == 0;
}

bool Haptics::read(uint8_t reg, uint8_t* value) {
  wire_->beginTransmission(kAddr);
  wire_->write(reg);
  if (wire_->endTransmission(false) != 0) return false;
  if (wire_->requestFrom(kAddr, (uint8_t)1) != 1) return false;
  *value = wire_->read();
  return true;
}

bool Haptics::begin(TwoWire& wire, int enable_pin) {
  wire_ = &wire;
  if (enable_pin >= 0) {
    pinMode(enable_pin, OUTPUT);
    digitalWrite(enable_pin, HIGH);
    delay(2);
  }
  uint8_t status = 0;
  present_ = read(REG_STATUS, &status);
  if (!present_) return false;

  write(REG_MODE, MODE_INTTRIG);  // out of standby, internal trigger
  write(REG_RTPIN, 0);
  write(REG_WAVESEQ1, 1);
  write(REG_WAVESEQ1 + 1, 0);
  write(REG_OVERDRIVE, 0);
  write(REG_SUSTAINPOS, 0);
  write(REG_SUSTAINNEG, 0);
  write(REG_BREAK, 0);
  write(REG_AUDIOMAX, 0x64);

  uint8_t fb = 0;
  read(REG_FEEDBACK, &fb);
  write(REG_FEEDBACK, (uint8_t)(fb | 0x80));  // N_ERM_LRA = 1: LRA
  write(REG_LIBRARY, LIBRARY_LRA);
  return true;
}

void Haptics::play(const aero::HapticSequence& seq) {
  if (!present_ || seq.count == 0) return;
  write(REG_MODE, MODE_INTTRIG);
  for (uint8_t i = 0; i < 8; ++i) write((uint8_t)(REG_WAVESEQ1 + i), i < seq.count ? seq.steps[i] : 0);
  write(REG_GO, 1);
}

void Haptics::standby() {
  if (present_) write(REG_MODE, MODE_STANDBY);
}

bool Haptics::autoCalibrate(uint8_t rated_v, uint8_t clamp_v) {
  if (!present_) return false;
  write(REG_MODE, MODE_AUTOCAL);
  write(REG_RATEDV, rated_v);
  write(REG_CLAMPV, clamp_v);
  write(REG_GO, 1);
  uint32_t start = millis();
  uint8_t go = 1;
  while (go && millis() - start < 1500) {
    delay(10);
    read(REG_GO, &go);
  }
  uint8_t status = 0;
  read(REG_STATUS, &status);
  write(REG_MODE, MODE_INTTRIG);
  return go == 0 && (status & 0x08) == 0;  // DIAG_RESULT = 0: success
}
