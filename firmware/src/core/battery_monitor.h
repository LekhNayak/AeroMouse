#pragma once
#include "config.h"
#include "types.h"

namespace aero {

// LiPo open-circuit voltage -> percent, linear between table points.
// Used when the MAX17048 is missing (fuel_gauge fallback).
float voltageToPercent(float volts);
// Inverse of the table; used by the simulator to fake cell voltage.
float percentToVoltage(float percent);

// Turns state-of-charge samples into BLE Battery Level reports, low-battery
// warnings and the deep-sleep request.
//  * report on the first sample, on any change >= 5 %, and at least every 60 s
//  * warn once at 15 % and once at 5 % (re-armed after charging)
//  * request deep sleep at <= 2 % or <= 3.3 V, after 3 agreeing samples
class BatteryMonitor {
 public:
  void configure(const Config& cfg) { cfg_ = cfg; }
  void reset();

  struct Result {
    bool report;
    uint8_t level;
    bool warn;   // play the low-battery haptic
    bool sleep;  // enter deep sleep
  };

  // usb_present: powered from USB-C (charging, or a bench run with no battery).
  // Reports still go out, but warnings and deep sleep are suppressed.
  Result update(uint32_t t_ms, const BatterySample& s, bool usb_present = false);

  bool haveReading() const { return have_; }
  float percent() const { return pct_; }
  float volts() const { return volts_; }

 private:
  Config cfg_;
  bool have_ = false;
  float pct_ = 0, volts_ = 0;
  bool reported_ = false;
  float last_reported_pct_ = 0;
  uint32_t last_report_ms_ = 0;
  bool warned_high_ = false, warned_low_ = false;
  uint8_t low_count_ = 0;
  bool sleep_requested_ = false;
};

}  // namespace aero
