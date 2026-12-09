#include "battery_monitor.h"

#include <math.h>

namespace aero {

namespace {
struct Point {
  float volts, pct;
};
// Typical single-cell LiPo at light load. Rough: only a fallback for the
// MAX17048, which models the cell properly.
const Point kTable[] = {
    {3.27f, 0},  {3.61f, 5},  {3.69f, 10}, {3.71f, 15}, {3.73f, 20}, {3.75f, 25}, {3.77f, 30},
    {3.79f, 35}, {3.80f, 40}, {3.82f, 45}, {3.84f, 50}, {3.85f, 55}, {3.87f, 60}, {3.91f, 65},
    {3.95f, 70}, {3.98f, 75}, {4.02f, 80}, {4.08f, 85}, {4.11f, 90}, {4.15f, 95}, {4.20f, 100},
};
const int kTableN = sizeof(kTable) / sizeof(kTable[0]);
}  // namespace

float voltageToPercent(float v) {
  if (v <= kTable[0].volts) return 0.0f;
  if (v >= kTable[kTableN - 1].volts) return 100.0f;
  for (int i = 1; i < kTableN; ++i) {
    if (v <= kTable[i].volts) {
      const Point& a = kTable[i - 1];
      const Point& b = kTable[i];
      return a.pct + (b.pct - a.pct) * (v - a.volts) / (b.volts - a.volts);
    }
  }
  return 100.0f;
}

float percentToVoltage(float p) {
  if (p <= 0) return kTable[0].volts;
  if (p >= 100) return kTable[kTableN - 1].volts;
  for (int i = 1; i < kTableN; ++i) {
    if (p <= kTable[i].pct) {
      const Point& a = kTable[i - 1];
      const Point& b = kTable[i];
      return a.volts + (b.volts - a.volts) * (p - a.pct) / (b.pct - a.pct);
    }
  }
  return kTable[kTableN - 1].volts;
}

void BatteryMonitor::reset() {
  have_ = false;
  pct_ = volts_ = 0;
  reported_ = false;
  last_reported_pct_ = 0;
  last_report_ms_ = 0;
  warned_high_ = warned_low_ = false;
  low_count_ = 0;
  sleep_requested_ = false;
}

BatteryMonitor::Result BatteryMonitor::update(uint32_t t_ms, const BatterySample& s, bool usb_present) {
  Result r = {false, 0, false, false};
  if (!s.valid) return r;
  have_ = true;
  pct_ = s.percent < 0 ? 0 : (s.percent > 100 ? 100 : s.percent);
  volts_ = s.volts;

  // BLE Battery Level.
  if (!reported_ || fabsf(pct_ - last_reported_pct_) >= cfg_.battery_report_delta_pct ||
      (uint32_t)(t_ms - last_report_ms_) >= cfg_.battery_report_period_ms) {
    reported_ = true;
    last_reported_pct_ = pct_;
    last_report_ms_ = t_ms;
    r.report = true;
    r.level = (uint8_t)(pct_ + 0.5f);
  }

  // Warnings, each once per discharge.
  if (warned_high_ && pct_ >= cfg_.warn_pct_high + cfg_.warn_rearm_pct) warned_high_ = false;
  if (warned_low_ && pct_ >= cfg_.warn_pct_low + cfg_.warn_rearm_pct) warned_low_ = false;
  if (!usb_present) {
    if (pct_ <= cfg_.warn_pct_low && !warned_low_) {
      warned_low_ = warned_high_ = true;
      r.warn = true;
    } else if (pct_ <= cfg_.warn_pct_high && !warned_high_) {
      warned_high_ = true;
      r.warn = true;
    }
  }

  // Deep sleep. Voltage counts only when the reading is plausible.
  bool low = pct_ <= cfg_.sleep_pct || (volts_ > 1.0f && volts_ <= cfg_.sleep_volts);
  low_count_ = (low && !usb_present) ? (uint8_t)(low_count_ < 255 ? low_count_ + 1 : 255) : 0;
  if (low_count_ >= cfg_.sleep_confirm_samples && !sleep_requested_) {
    sleep_requested_ = true;
    r.sleep = true;
  }
  return r;
}

}  // namespace aero
