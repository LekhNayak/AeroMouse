// Unit tests for the Aero Mouse logic core (no framework needed).
#include <cmath>
#include <cstdio>
#include <cstring>

#include "core/aero_core.h"
#include "core/battery_monitor.h"
#include "core/debounce.h"
#include "core/haptic_map.h"
#include "core/motion.h"
#include "core/one_euro.h"

using namespace aero;

static int g_failed = 0, g_checks = 0;

#define CHECK(cond)                                                     \
  do {                                                                  \
    ++g_checks;                                                         \
    if (!(cond)) {                                                      \
      ++g_failed;                                                       \
      std::printf("  FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);     \
    }                                                                   \
  } while (0)
#define CHECK_NEAR(a, b, tol) CHECK(std::fabs((double)(a) - (double)(b)) <= (tol))

static void test_debounce() {
  Debouncer d;
  // Chatter (alternating samples) never confirms.
  for (int i = 0; i < 10; ++i) CHECK(d.update(i % 2 == 0, (uint32_t)(i * 5), 2, 30) == 0);
  CHECK(!d.stable());
  // Two equal samples confirm a press.
  CHECK(d.update(true, 100, 2, 30) == 0);
  CHECK(d.update(true, 105, 2, 30) == 1);
  CHECK(d.stable());
  // Release inside the lockout waits for it to expire.
  CHECK(d.update(false, 110, 2, 30) == 0);
  CHECK(d.update(false, 115, 2, 30) == 0);
  CHECK(d.update(false, 135, 2, 30) == -1);
}

static void test_one_euro() {
  OneEuroFilter f;
  f.configure(2.0f, 0.01f, 1.0f);
  CHECK_NEAR(f.filter(10.0f, 0.005f), 10.0f, 1e-6);  // first sample passes through
  float y = 0;
  for (int i = 0; i < 400; ++i) y = f.filter(20.0f, 0.005f);
  CHECK_NEAR(y, 20.0f, 0.01);
}

static void test_roll_compensation() {
  float yaw, pitch;
  // Flat hand: yaw is gyro z, pitch is gyro y.
  MotionPipeline::rollCompensate(0.0f, 30.0f, 0.0f, &yaw, &pitch);
  CHECK_NEAR(yaw, 30.0f, 1e-4);
  CHECK_NEAR(pitch, 0.0f, 1e-4);
  // Rolled 90 deg (thumb up): a world yaw shows up on gyro y.
  const float r90 = 1.5707963f;
  MotionPipeline::rollCompensate(30.0f, 0.0f, r90, &yaw, &pitch);
  CHECK_NEAR(yaw, 30.0f, 1e-3);
  CHECK_NEAR(pitch, 0.0f, 1e-3);
  // Rolled 30 deg, pure world pitch p: gyro = (p cos, -p sin).
  const float r30 = 0.5235988f, p = 20.0f;
  MotionPipeline::rollCompensate(p * std::cos(r30), -p * std::sin(r30), r30, &yaw, &pitch);
  CHECK_NEAR(yaw, 0.0f, 1e-3);
  CHECK_NEAR(pitch, p, 1e-3);
}

static void test_gain_curve() {
  Config cfg;
  MotionPipeline m;
  m.configure(cfg);
  CHECK_NEAR(m.gainFor(0), cfg.gain_min, 1e-5);
  CHECK_NEAR(m.gainFor(500), cfg.gain_max, 1e-5);
  float prev = 0;
  bool monotonic = true;
  for (int s = 0; s <= 200; s += 5) {
    float g = m.gainFor((float)s);
    if (g < prev) monotonic = false;
    prev = g;
  }
  CHECK(monotonic);
}

static void test_bias_calibration() {
  Config cfg;
  MotionPipeline m;
  m.configure(cfg);
  m.reset();
  Vec3 g = {1.5f, -0.8f, 2.2f}, a = {0, 0, 1};
  for (int i = 0; i < 100; ++i) m.update(g, a, 0.005f);  // one 500 ms block
  CHECK(m.calibrated());
  CHECK_NEAR(m.bias().x, 1.5, 1e-3);
  CHECK_NEAR(m.bias().z, 2.2, 1e-3);
  // A slow steady turn (5 dps above bias) must not be absorbed as bias.
  Vec3 turning = {1.5f, -0.8f, 7.2f};
  for (int i = 0; i < 400; ++i) m.update(turning, a, 0.005f);
  CHECK_NEAR(m.bias().z, 2.2, 1e-3);
}

static void test_voltage_lookup() {
  CHECK_NEAR(voltageToPercent(4.25f), 100, 1e-4);
  CHECK_NEAR(voltageToPercent(4.20f), 100, 1e-4);
  CHECK_NEAR(voltageToPercent(3.84f), 50, 1e-3);
  CHECK_NEAR(voltageToPercent(3.20f), 0, 1e-4);
  for (int p = 0; p <= 100; p += 7) CHECK_NEAR(voltageToPercent(percentToVoltage((float)p)), p, 0.05);
}

static BatterySample sample(float pct, float volts) {
  BatterySample s;
  s.valid = true;
  s.percent = pct;
  s.volts = volts;
  return s;
}

static void test_battery_monitor() {
  Config cfg;
  BatteryMonitor b;
  b.configure(cfg);
  b.reset();

  BatteryMonitor::Result r = b.update(0, sample(80, 4.0f));
  CHECK(r.report && r.level == 80 && !r.warn && !r.sleep);
  r = b.update(1000, sample(78, 4.0f));
  CHECK(!r.report);  // under 5 % change, under 60 s
  r = b.update(2000, sample(75, 4.0f));
  CHECK(r.report && r.level == 75);  // 5 % change
  r = b.update(62000, sample(74, 4.0f));
  CHECK(r.report && r.level == 74);  // 60 s period

  // Warnings once each at 15 % and 5 %.
  int warns = 0;
  for (int p = 20; p >= 3; --p) warns += b.update(70000 + (uint32_t)p, sample((float)p, 3.7f)).warn;
  CHECK(warns == 2);
  // Re-armed after charging past 15 + 3 %.
  b.update(80000, sample(30, 3.8f));
  CHECK(b.update(81000, sample(15, 3.7f)).warn);

  // Sleep on 3.3 V needs three agreeing samples; one sag is ignored.
  BatteryMonitor v;
  v.configure(cfg);
  v.reset();
  CHECK(!v.update(0, sample(40, 3.25f)).sleep);
  CHECK(!v.update(1000, sample(40, 3.70f)).sleep);
  CHECK(!v.update(2000, sample(40, 3.29f)).sleep);
  CHECK(!v.update(3000, sample(40, 3.29f)).sleep);
  CHECK(v.update(4000, sample(40, 3.29f)).sleep);
  CHECK(!v.update(5000, sample(40, 3.29f)).sleep);  // requested only once
}

static void test_battery_on_usb() {
  Config cfg;
  BatteryMonitor b;
  b.configure(cfg);
  b.reset();
  // Bench run, gauge fitted but no battery: reads 0 %, 0 V. USB is plugged in.
  bool slept = false, warned = false;
  for (uint32_t t = 0; t < 20000; t += 1000) {
    BatteryMonitor::Result r = b.update(t, sample(0, 0.0f), true);
    slept = slept || r.sleep;
    warned = warned || r.warn;
  }
  CHECK(!slept);
  CHECK(!warned);
  // Unplugged with the same reading: now it warns once and sleeps.
  int warns = 0;
  bool sleeps = false;
  for (uint32_t t = 20000; t < 30000; t += 1000) {
    BatteryMonitor::Result r = b.update(t, sample(1.0f, 3.2f), false);
    warns += r.warn;
    sleeps = sleeps || r.sleep;
  }
  CHECK(warns == 1);
  CHECK(sleeps);
}

static bool seqIs(const HapticSequence& s, const uint8_t* want, int n) {
  if (s.count != n) return false;
  return std::memcmp(s.steps, want, (size_t)n) == 0;
}

static void test_haptic_map() {
  const uint8_t click[] = {4}, right[] = {10}, bump[] = {7};
  const uint8_t mode3[] = {47, 0x8A, 47, 0x8A, 47};
  CHECK(seqIs(hapticSequence(HapticEvent::Click, 0), click, 1));
  CHECK(seqIs(hapticSequence(HapticEvent::RightClick, 0), right, 1));
  CHECK(seqIs(hapticSequence(HapticEvent::Connect, 0), bump, 1));
  CHECK(seqIs(hapticSequence(HapticEvent::Mode, 3), mode3, 5));
  CHECK(seqIs(hapticSequence(HapticEvent::LowBattery, 0), mode3, 5));  // triple buzz
  CHECK(hapticSequence(HapticEvent::Mode, 9).count <= 8);
  CHECK(hapticPriority(HapticEvent::Sleep) > hapticPriority(HapticEvent::Click));
}

static CoreInput still(uint32_t t, uint8_t contacts, bool connected) {
  CoreInput in;
  std::memset(&in, 0, sizeof(in));
  in.t_ms = t;
  in.contacts = contacts;
  in.accel_g.z = 1.0f;
  in.connected = connected;
  return in;
}

static void test_core_link_drop() {
  AeroCore core;
  Output out;
  uint32_t t = 0;
  for (; t < 600; t += 5) core.step(still(t, 0, true), out);
  for (; t < 700; t += 5) core.step(still(t, padBit(PAD_INDEX), true), out);
  CHECK(core.buttons() == BUTTON_LEFT);
  core.step(still(t, padBit(PAD_INDEX), false), out);  // link drops
  CHECK(core.buttons() == 0);
  t += 5;
  for (; t < 900; t += 5) core.step(still(t, padBit(PAD_INDEX), true), out);  // back, still held
  CHECK(core.buttons() == 0);  // a held contact must be lifted first
  for (; t < 950; t += 5) core.step(still(t, 0, true), out);
  for (; t < 1000; t += 5) core.step(still(t, padBit(PAD_INDEX), true), out);
  CHECK(core.buttons() == BUTTON_LEFT);
}

static void test_core_report_clamp() {
  AeroCore core;
  Output out;
  uint32_t t = 0;
  for (; t < 600; t += 5) core.step(still(t, 0, true), out);
  // Clutch held and a very fast turn: every report stays within int8.
  bool clamped_ok = true, moved = false;
  for (; t < 900; t += 5) {
    CoreInput in = still(t, padBit(PAD_INDEX_SIDE), true);
    in.gyro_dps.z = -2000.0f;
    core.step(in, out);
    for (int i = 0; i < out.report_count; ++i) {
      if (out.reports[i].kind != REPORT_MOUSE) continue;
      if (out.reports[i].mouse.x > 127 || out.reports[i].mouse.x < -127) clamped_ok = false;
      if (out.reports[i].mouse.x) moved = true;
    }
  }
  CHECK(clamped_ok);
  CHECK(moved);
}

static void test_screen_timeout() {
  AeroCore core;
  Output out;
  uint32_t t = 0;
  core.step(still(t, 0, true), out);
  CHECK(out.screen_on);                     // lit at power-up
  CHECK(out.battery_percent == -1);         // no reading yet
  for (t = 5; t < 7900; t += 5) core.step(still(t, 0, true), out);
  CHECK(out.screen_on);
  for (; t < 8100; t += 5) core.step(still(t, 0, true), out);
  CHECK(!out.screen_on);                    // 8 s idle: off
  for (; t < 9000; t += 5) core.step(still(t, padBit(PAD_RING), true), out);
  CHECK(out.screen_on);                     // a contact wakes it
  // USB plug wakes it too.
  for (; t < 20000; t += 5) core.step(still(t, 0, true), out);
  CHECK(!out.screen_on);
  CoreInput in = still(t, 0, true);
  in.usb_present = true;
  core.step(in, out);
  CHECK(out.screen_on && out.usb);

  Config always;
  always.screen_timeout_ms = 0;
  AeroCore on;
  on.configure(always);
  for (t = 0; t < 30000; t += 5) on.step(still(t, 0, true), out);
  CHECK(out.screen_on);                     // 0 = always on

  CoreInput b = still(t, 0, true);
  b.battery.valid = true;
  b.battery.percent = 87.4f;
  b.battery.volts = 3.95f;
  on.step(b, out);
  CHECK(out.battery_percent == 87);
}

int main() {
  struct {
    const char* name;
    void (*fn)();
  } tests[] = {
      {"debounce", test_debounce},
      {"one_euro", test_one_euro},
      {"roll_compensation", test_roll_compensation},
      {"gain_curve", test_gain_curve},
      {"bias_calibration", test_bias_calibration},
      {"voltage_lookup", test_voltage_lookup},
      {"battery_monitor", test_battery_monitor},
      {"battery_on_usb", test_battery_on_usb},
      {"haptic_map", test_haptic_map},
      {"core_link_drop", test_core_link_drop},
      {"core_report_clamp", test_core_report_clamp},
      {"screen_timeout", test_screen_timeout},
  };
  for (const auto& t : tests) {
    int before = g_failed;
    t.fn();
    std::printf("%s %s\n", g_failed == before ? "[PASS]" : "[FAIL]", t.name);
  }
  std::printf("%d/%d checks passed\n", g_checks - g_failed, g_checks);
  return g_failed ? 1 : 0;
}
