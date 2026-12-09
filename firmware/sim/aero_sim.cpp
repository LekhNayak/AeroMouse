// aero_sim: L0 logic simulator for Aero Mouse.
//
// Feeds a scripted scenario (contacts, hand motion, IMU bias and noise, link
// drops, battery drain) through the same AeroCore the glove runs, writes a
// per-sample CSV and evaluates the scenario's pass/fail checks.
//
//   aero_sim scenarios/clutch_sweep.json --out out/clutch_sweep.csv
//
// Exit code: 0 all checks pass, 1 a check failed, 2 bad input.
#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <vector>

#include "core/aero_core.h"
#include "core/battery_monitor.h"
#include "core/haptic_map.h"
#include "json.h"

using namespace aero;

namespace {

const double kPi = 3.14159265358979323846;
const double kDeg = kPi / 180.0;

// ----------------------------------------------------------------- scenario

struct ContactSeg {
  int pad;
  int from_ms, to_ms, bounce_ms;
};
struct MotionSeg {
  int from_ms, to_ms;
  double yaw_dps, pitch_dps;
};
struct Window {
  int from_ms, to_ms;
};

struct Scenario {
  std::string name, description;
  int duration_ms = 1000;
  int dt_ms = 5;
  unsigned seed = 1;
  double bias[3] = {0, 0, 0};
  double drift[3] = {0, 0, 0};  // deg/s per second
  double gyro_noise = 0.05, accel_noise = 0.003;
  double tremor_dps = 0, tremor_hz = 9;
  std::vector<double> rolls = {0};
  std::vector<ContactSeg> contacts;
  std::vector<MotionSeg> motion;
  int connect_at_ms = 0;
  std::vector<Window> drops;
  bool battery = false;
  double batt_from = 100, batt_to = 100;
  int batt_sample_ms = 1000;
  json::Value checks;
};

int toMs(double s) { return (int)std::lround(s * 1000.0); }

int padFromName(const std::string& n) {
  if (n == "index") return PAD_INDEX;
  if (n == "index_side" || n == "clutch") return PAD_INDEX_SIDE;
  if (n == "middle") return PAD_MIDDLE;
  if (n == "ring") return PAD_RING;
  if (n == "pinky") return PAD_PINKY;
  throw std::runtime_error("unknown pad: " + n);
}

void readVec3(const json::Value& v, const char* key, double out[3]) {
  if (!v.has(key)) return;
  const json::Value& a = v.at(key);
  for (int i = 0; i < 3 && i < (int)a.items.size(); ++i) out[i] = a.items[i].num;
}

Scenario loadScenario(const std::string& path) {
  std::ifstream f(path, std::ios::binary);
  if (!f) throw std::runtime_error("cannot open " + path);
  std::stringstream ss;
  ss << f.rdbuf();
  json::Value root = json::parse(ss.str());

  Scenario s;
  s.name = root.str_or("name", path);
  s.description = root.str_or("description", "");
  s.duration_ms = toMs(root.num_or("duration_s", 1.0));
  s.dt_ms = (int)root.num_or("dt_ms", 5);
  s.seed = (unsigned)root.num_or("seed", 1);
  if (root.has("imu")) {
    const json::Value& imu = root.at("imu");
    readVec3(imu, "gyro_bias_dps", s.bias);
    readVec3(imu, "gyro_drift_dps_per_s", s.drift);
    s.gyro_noise = imu.num_or("gyro_noise_dps", s.gyro_noise);
    s.accel_noise = imu.num_or("accel_noise_g", s.accel_noise);
    s.tremor_dps = imu.num_or("tremor_dps", 0);
    s.tremor_hz = imu.num_or("tremor_hz", 9);
    if (imu.has("roll_deg")) s.rolls = {imu.at("roll_deg").num};
  }
  if (root.has("roll_variants_deg")) {
    s.rolls.clear();
    for (const auto& r : root.at("roll_variants_deg").items) s.rolls.push_back(r.num);
  }
  if (root.has("contacts"))
    for (const auto& c : root.at("contacts").items)
      s.contacts.push_back({padFromName(c.at("pad").str), toMs(c.at("from").num),
                            toMs(c.at("to").num), (int)c.num_or("bounce_ms", 0)});
  if (root.has("motion"))
    for (const auto& m : root.at("motion").items)
      s.motion.push_back({toMs(m.at("from").num), toMs(m.at("to").num), m.num_or("yaw_dps", 0),
                          m.num_or("pitch_dps", 0)});
  if (root.has("link")) {
    const json::Value& l = root.at("link");
    s.connect_at_ms = toMs(l.num_or("connect_at", 0));
    if (l.has("drops"))
      for (const auto& d : l.at("drops").items)
        s.drops.push_back({toMs(d.at("from").num), toMs(d.at("to").num)});
  }
  if (root.has("battery")) {
    const json::Value& b = root.at("battery");
    s.battery = true;
    s.batt_from = b.num_or("from_pct", 100);
    s.batt_to = b.num_or("to_pct", s.batt_from);
    s.batt_sample_ms = (int)b.num_or("sample_ms", 1000);
  }
  if (root.has("checks")) s.checks = root.at("checks");
  return s;
}

// ----------------------------------------------------------------- run

struct TickRec {
  int t;
  uint8_t raw, active, buttons, mode;
  bool pointing, frozen, connected, screen_on;
  double yaw_true, pitch_true, yaw_est, pitch_est, bias_z;
  int dx, dy, wheel, pan;
  long cx, cy;
  std::string haptic;
  int battery_level;  // -1 if none this tick
  double battery_pct;
};
struct MouseEv {
  int t;
  MouseReport r;
};
struct KeyEv {
  int t;
  KeyReport k;
};
struct NamedEv {
  int t;
  std::string name;
};

struct RunResult {
  double roll_deg;
  std::vector<TickRec> ticks;
  std::vector<MouseEv> mouse;
  std::vector<KeyEv> keys;
  std::vector<NamedEv> consumer, haptics;
  std::vector<std::pair<int, int>> battery_reports;  // t, level
  int sleep_t = -1;
  double sleep_pct = -1;
};

bool rawContact(const ContactSeg& c, int t, int dt) {
  if (t >= c.from_ms && t < c.to_ms) {
    if (c.bounce_ms > 0 && t < c.from_ms + c.bounce_ms) return ((t - c.from_ms) / dt) % 2 == 0;
    return true;
  }
  if (c.bounce_ms > 0 && t >= c.to_ms && t < c.to_ms + c.bounce_ms)
    return ((t - c.to_ms) / dt) % 2 == 1;
  return false;
}

std::string hapticLabel(HapticEvent e, uint8_t arg) {
  std::string n = hapticName(e);
  if (e == HapticEvent::Mode) n += ":" + std::to_string(arg);
  return n;
}

RunResult run(const Scenario& s, double roll_deg) {
  AeroCore core;
  RunResult res;
  res.roll_deg = roll_deg;
  std::mt19937 rng(s.seed);
  std::normal_distribution<double> gn(0.0, s.gyro_noise > 0 ? s.gyro_noise : 1e-12);
  std::normal_distribution<double> an(0.0, s.accel_noise > 0 ? s.accel_noise : 1e-12);
  const double phi = roll_deg * kDeg;
  long cx = 0, cy = 0;

  for (int t = 0; t <= s.duration_ms; t += s.dt_ms) {
    double ts = t / 1000.0;
    // Hand motion in the world frame.
    double yaw = 0, pitch = 0;
    for (const auto& m : s.motion)
      if (t >= m.from_ms && t < m.to_ms) {
        yaw += m.yaw_dps;
        pitch += m.pitch_dps;
      }
    double tremor_yaw = s.tremor_dps * std::sin(2 * kPi * s.tremor_hz * ts);
    double tremor_pitch = s.tremor_dps * std::cos(2 * kPi * s.tremor_hz * ts * 1.13);
    double wy = yaw + tremor_yaw, wp = pitch + tremor_pitch;

    // World rates -> device frame for a hand rolled by phi about +x.
    CoreInput in;
    std::memset(&in, 0, sizeof(in));
    in.t_ms = (uint32_t)t;
    in.gyro_dps.x = (float)(s.bias[0] + s.drift[0] * ts + gn(rng));
    in.gyro_dps.y = (float)(wy * std::sin(phi) + wp * std::cos(phi) + s.bias[1] + s.drift[1] * ts + gn(rng));
    in.gyro_dps.z = (float)(wy * std::cos(phi) - wp * std::sin(phi) + s.bias[2] + s.drift[2] * ts + gn(rng));
    in.accel_g.x = (float)an(rng);
    in.accel_g.y = (float)(std::sin(phi) + an(rng));
    in.accel_g.z = (float)(std::cos(phi) + an(rng));

    for (const auto& c : s.contacts)
      if (rawContact(c, t, s.dt_ms)) in.contacts |= (uint8_t)(1u << c.pad);

    in.connected = t >= s.connect_at_ms;
    for (const auto& d : s.drops)
      if (t >= d.from_ms && t < d.to_ms) in.connected = false;

    double pct = s.batt_from + (s.batt_to - s.batt_from) * t / (double)s.duration_ms;
    if (s.battery && t % s.batt_sample_ms == 0) {
      in.battery.valid = true;
      in.battery.percent = (float)pct;
      in.battery.volts = percentToVoltage((float)pct);
    }

    Output out;
    core.step(in, out);

    TickRec rec;
    rec.t = t;
    rec.raw = in.contacts;
    rec.active = out.active_contacts;
    rec.buttons = out.buttons;
    rec.mode = out.mode;
    rec.pointing = out.pointing;
    rec.frozen = out.frozen;
    rec.connected = in.connected;
    rec.screen_on = out.screen_on;
    rec.yaw_true = yaw;
    rec.pitch_true = pitch;
    rec.yaw_est = core.motion().yawRate();
    rec.pitch_est = core.motion().pitchRate();
    rec.bias_z = core.motion().bias().z;
    rec.dx = rec.dy = rec.wheel = rec.pan = 0;
    rec.battery_level = -1;
    rec.battery_pct = s.battery ? pct : -1;

    for (int i = 0; i < out.report_count; ++i) {
      const HidReport& r = out.reports[i];
      if (r.kind == REPORT_MOUSE) {
        res.mouse.push_back({t, r.mouse});
        rec.dx += r.mouse.x;
        rec.dy += r.mouse.y;
        rec.wheel += r.mouse.wheel;
        rec.pan += r.mouse.pan;
      } else if (r.kind == REPORT_KEYBOARD) {
        res.keys.push_back({t, r.key});
      } else {
        char buf[16];
        std::snprintf(buf, sizeof buf, "0x%04X", r.consumer);
        res.consumer.push_back({t, buf});
      }
    }
    cx += rec.dx;
    cy += rec.dy;
    rec.cx = cx;
    rec.cy = cy;
    if (out.haptic != HapticEvent::None) {
      rec.haptic = hapticLabel(out.haptic, out.haptic_arg);
      res.haptics.push_back({t, rec.haptic});
    }
    if (out.battery_level_due) {
      rec.battery_level = out.battery_level;
      res.battery_reports.push_back({t, out.battery_level});
    }
    res.ticks.push_back(rec);
    if (out.enter_deep_sleep) {
      res.sleep_t = t;
      res.sleep_pct = pct;
      break;  // the glove powers off here
    }
  }
  return res;
}

void writeCsv(const RunResult& r, const std::string& path) {
  std::ofstream f(path);
  if (!f) throw std::runtime_error("cannot write " + path);
  f << "t_ms,raw_contacts,active_contacts,connected,pointing,frozen,mode,buttons,"
       "yaw_true_dps,pitch_true_dps,yaw_est_dps,pitch_est_dps,bias_z_dps,"
       "dx,dy,wheel,pan,cursor_x,cursor_y,haptic,battery_pct,battery_report,screen_on\n";
  char line[512];
  for (const auto& t : r.ticks) {
    std::snprintf(line, sizeof line,
                  "%d,%u,%u,%d,%d,%d,%u,%u,%.3f,%.3f,%.3f,%.3f,%.4f,%d,%d,%d,%d,%ld,%ld,%s,%.2f,%d,%d\n",
                  t.t, t.raw, t.active, t.connected, t.pointing, t.frozen, t.mode, t.buttons,
                  t.yaw_true, t.pitch_true, t.yaw_est, t.pitch_est, t.bias_z, t.dx, t.dy, t.wheel,
                  t.pan, t.cx, t.cy, t.haptic.c_str(), t.battery_pct, t.battery_level, t.screen_on);
    f << line;
  }
}

// ----------------------------------------------------------------- checks

struct CheckResult {
  bool pass;
  std::string detail;
};

std::string fmt(const char* f, ...) {
  char buf[512];
  va_list ap;
  va_start(ap, f);
  std::vsnprintf(buf, sizeof buf, f, ap);
  va_end(ap);
  return buf;
}

Window window(const json::Value& c, const Scenario& s) {
  return {toMs(c.num_or("from", 0)), toMs(c.num_or("to", s.duration_ms / 1000.0 + 1))};
}
bool in(const Window& w, int t) { return t >= w.from_ms && t < w.to_ms; }

long motionSum(const RunResult& r, const Window& w) {
  long sum = 0;
  for (const auto& m : r.mouse)
    if (in(w, m.t)) sum += std::abs(m.r.x) + std::abs(m.r.y);
  return sum;
}

long axisTravel(const RunResult& r, const Window& w, const std::string& axis) {
  long sum = 0;
  for (const auto& m : r.mouse)
    if (in(w, m.t)) sum += axis == "x" ? m.r.x : axis == "y" ? m.r.y : axis == "wheel" ? m.r.wheel : m.r.pan;
  return sum;
}

std::vector<int> presses(const RunResult& r, uint8_t bit, bool down) {
  std::vector<int> out;
  uint8_t prev = 0;
  for (const auto& m : r.mouse) {
    bool was = prev & bit, now = m.r.buttons & bit;
    if (down ? (!was && now) : (was && !now)) out.push_back(m.t);
    prev = m.r.buttons;
  }
  return out;
}

std::string keyName(const KeyReport& k) {
  std::string n;
  if (k.modifiers & MOD_LCTRL) n += "ctrl+";
  if (k.modifiers & MOD_LGUI) n += "win+";
  switch (k.key) {
    case 0: if (!n.empty()) n.pop_back(); break;
    case KEY_RIGHT_ARROW: n += "right"; break;
    case KEY_LEFT_ARROW: n += "left"; break;
    case KEY_H: n += "h"; break;
    default: n += fmt("0x%02X", k.key);
  }
  return n;
}

std::string joinNames(const std::vector<std::string>& v) {
  std::string s = "[";
  for (size_t i = 0; i < v.size(); ++i) s += (i ? ", " : "") + v[i];
  return s + "]";
}

std::vector<std::string> expectList(const json::Value& c) {
  std::vector<std::string> v;
  for (const auto& e : c.at("expect").items) v.push_back(e.str);
  return v;
}

CheckResult evalCheck(const json::Value& c, const Scenario& s, const std::vector<RunResult>& runs) {
  const RunResult& r = runs[0];
  const std::string type = c.at("type").str;
  Window w = window(c, s);
  const double wf = w.from_ms / 1000.0, wt = w.to_ms / 1000.0;

  if (type == "max_motion" || type == "no_motion") {
    long max_px = (long)c.num_or("max_px", 0);
    long worst = 0;
    for (const auto& run : runs) worst = std::max(worst, motionSum(run, w));
    return {worst <= max_px, fmt("%.2f-%.2f s: %ld px of cursor motion (max %ld)", wf, wt, worst, max_px)};
  }

  if (type == "gain_travel") {
    // Expected travel = gain(speed) x angle, integrated over the commanded
    // motion while the clutch contact is held.
    std::string axis = c.str_or("axis", "x");
    double tol = c.num_or("tol", 0.10);
    AeroCore ref;
    double expected = 0;
    for (const auto& t : r.ticks) {
      if (!in(w, t.t) || !(t.raw & padBit(PAD_INDEX_SIDE))) continue;
      double speed = std::hypot(t.yaw_true, t.pitch_true);
      double g = ref.motion().gainFor((float)speed);
      double rate = axis == "x" ? -t.yaw_true : t.pitch_true;
      expected += g * rate * s.dt_ms / 1000.0;
    }
    long actual = axisTravel(r, w, axis);
    double err = expected != 0 ? std::fabs(actual - expected) / std::fabs(expected) : 1.0;
    return {err <= tol, fmt("%s travel %ld counts vs gain x angle %.1f (error %.1f%%, max %.0f%%)",
                            axis.c_str(), actual, expected, err * 100, tol * 100)};
  }

  if (type == "roll_invariance") {
    double tol = c.num_or("tol", 0.05);
    std::string detail;
    bool pass = runs.size() > 1;
    for (const char* axis : {"x", "y"}) {
      long base = axisTravel(runs[0], w, axis);
      for (const auto& run : runs) {
        long v = axisTravel(run, w, axis);
        bool ok = std::fabs((double)(v - base)) <= tol * std::fabs((double)base) + 1;
        pass = pass && ok;
        detail += fmt("%s@%+.0f=%ld ", axis, run.roll_deg, v);
      }
    }
    return {pass, detail + fmt("(tolerance %.0f%%)", tol * 100)};
  }

  if (type == "clutch_latency") {
    int max_ms = (int)c.num_or("max_ms", 10);
    const ContactSeg* seg = nullptr;
    for (const auto& cs : s.contacts)
      if (cs.pad == PAD_INDEX_SIDE) { seg = &cs; break; }
    if (!seg) return {false, "scenario has no clutch contact"};
    int first = -1, last = -1;
    bool early = false;
    for (const auto& m : r.mouse) {
      if (!m.r.x && !m.r.y) continue;
      if (!in(w, m.t)) continue;
      if (m.t < seg->from_ms) early = true;
      if (m.t >= seg->from_ms && first < 0) first = m.t;
      last = m.t;
    }
    int start = first < 0 ? -1 : first - seg->from_ms;
    int stop = last - seg->to_ms;
    bool pass = !early && first >= 0 && start <= max_ms && stop <= max_ms;
    return {pass, fmt("motion starts %d ms after contact, last motion %+d ms after release (max %d)%s",
                      start, stop, max_ms, early ? ", motion before clutch!" : "")};
  }

  if (type == "press_count") {
    uint8_t bit = c.str_or("button", "left") == "right" ? BUTTON_RIGHT : BUTTON_LEFT;
    int want = (int)c.num_or("count", 1), n = 0;
    for (int t : presses(r, bit, true))
      if (in(w, t)) ++n;
    return {n == want, fmt("%d %s presses in %.2f-%.2f s (want %d)", n, c.str_or("button", "left").c_str(), wf, wt, want)};
  }

  if (type == "buttons_state") {
    int at = toMs(c.num_or("at", 0));
    int want = (int)c.num_or("expect", 0);
    for (const auto& t : r.ticks)
      if (t.t >= at) return {t.buttons == want, fmt("buttons = %d at %.3f s (want %d)", t.buttons, at / 1000.0, want)};
    return {false, "time past end of run"};
  }

  if (type == "double_click") {
    int max_interval = (int)c.num_or("max_interval_ms", 500);
    std::vector<int> down, up;
    for (int t : presses(r, BUTTON_LEFT, true)) if (in(w, t)) down.push_back(t);
    for (int t : presses(r, BUTTON_LEFT, false)) if (in(w, t)) up.push_back(t);
    if (down.size() != 2 || up.size() != 2)
      return {false, fmt("%zu presses / %zu releases (want 2 / 2)", down.size(), up.size())};
    int interval = down[1] - down[0];
    long moved = motionSum(r, {down[0], up[1] + 1});
    return {interval <= max_interval && moved == 0,
            fmt("presses %d ms apart (max %d), %ld px moved between them", interval, max_interval, moved)};
  }

  if (type == "haptics") {
    std::vector<std::string> want = expectList(c), got;
    for (const auto& h : r.haptics) if (in(w, h.t)) got.push_back(h.name);
    return {got == want, "got " + joinNames(got) + ", want " + joinNames(want)};
  }

  if (type == "haptic_count") {
    std::string ev = c.at("event").str;
    int want = (int)c.num_or("count", 1), n = 0;
    for (const auto& h : r.haptics) if (h.name == ev && in(w, h.t)) ++n;
    return {n == want, fmt("%d x %s (want %d)", n, ev.c_str(), want)};
  }

  if (type == "keys") {
    std::vector<std::string> want = expectList(c), got;
    for (const auto& k : r.keys)
      if (in(w, k.t) && (k.k.key || k.k.modifiers)) got.push_back(keyName(k.k));
    for (const auto& k : r.consumer)
      if (in(w, k.t) && k.name != "0x0000") got.push_back("consumer:" + k.name);
    return {got == want, "got " + joinNames(got) + ", want " + joinNames(want)};
  }

  if (type == "wheel_travel") {
    std::string axis = c.str_or("axis", "wheel");
    long v = axisTravel(r, w, axis);
    long min_abs = (long)c.num_or("min_detents", 1);
    std::string sign = c.str_or("sign", "any");
    bool pass = std::labs(v) >= min_abs && (sign == "any" || (sign == "-" ? v < 0 : v > 0));
    return {pass, fmt("%s total %ld detents in %.2f-%.2f s (want |v| >= %ld, sign %s)", axis.c_str(), v, wf, wt, min_abs, sign.c_str())};
  }

  if (type == "screen") {
    // Every sample in the window must have the screen on (expect true) or off.
    bool want = c.bool_or("expect", true);
    int bad = 0, n = 0;
    for (const auto& t : r.ticks)
      if (in(w, t.t)) {
        ++n;
        if (t.screen_on != want) ++bad;
      }
    return {n > 0 && bad == 0, fmt("screen %s for %d of %d samples in %.2f-%.2f s", want ? "on" : "off", n - bad, n, wf, wt)};
  }

  if (type == "deep_sleep") {
    bool want = c.bool_or("expect", true);
    bool got = r.sleep_t >= 0;
    bool pass = got == want;
    if (got && c.has("after")) pass = pass && r.sleep_t >= toMs(c.at("after").num);
    if (got && c.has("before")) pass = pass && r.sleep_t < toMs(c.at("before").num);
    return {pass, got ? fmt("deep sleep at %.2f s, battery %.1f%%", r.sleep_t / 1000.0, r.sleep_pct)
                      : std::string("no deep sleep")};
  }

  if (type == "battery_reports") {
    int min_count = (int)c.num_or("min_count", 1);
    double max_step = c.num_or("max_step_pct", 5.0);
    int n = (int)r.battery_reports.size();
    std::string levels;
    for (const auto& b : r.battery_reports) levels += std::to_string(b.second) + " ";
    // Between reports the level may not drift by more than max_step.
    bool steps_ok = true;
    int last = n ? r.battery_reports[0].second : 0;
    for (const auto& t : r.ticks) {
      if (t.battery_level >= 0) last = t.battery_level;
      if (t.battery_pct >= 0 && std::fabs(t.battery_pct - last) > max_step + 1.0) steps_ok = false;
    }
    return {n >= min_count && steps_ok, fmt("%d reports: %s(min %d)", n, levels.c_str(), min_count)};
  }

  return {false, "unknown check type: " + type};
}

}  // namespace

int main(int argc, char** argv) {
  std::string scenario_path, out_path;
  bool quiet = false;
  for (int i = 1; i < argc; ++i) {
    std::string a = argv[i];
    if (a == "--out" && i + 1 < argc) out_path = argv[++i];
    else if (a == "--quiet") quiet = true;
    else if (a == "-h" || a == "--help") {
      std::cout << "usage: aero_sim <scenario.json> [--out file.csv] [--quiet]\n";
      return 0;
    } else scenario_path = a;
  }
  if (scenario_path.empty()) {
    std::cerr << "usage: aero_sim <scenario.json> [--out file.csv] [--quiet]\n";
    return 2;
  }

  try {
    Scenario s = loadScenario(scenario_path);
    std::vector<RunResult> runs;
    for (double roll : s.rolls) runs.push_back(run(s, roll));
    if (!out_path.empty()) writeCsv(runs[0], out_path);

    int failed = 0, total = 0;
    std::cout << "scenario " << s.name << " (" << runs[0].ticks.size() << " samples";
    if (runs.size() > 1) std::cout << " x " << runs.size() << " roll variants";
    std::cout << ")\n";
    for (const auto& c : s.checks.items) {
      CheckResult cr = evalCheck(c, s, runs);
      ++total;
      if (!cr.pass) ++failed;
      if (!quiet || !cr.pass)
        std::cout << (cr.pass ? "  [PASS] " : "  [FAIL] ") << c.at("type").str << ": " << cr.detail << "\n";
    }
    std::cout << (failed ? "FAILED " : "passed ") << (total - failed) << "/" << total << " checks\n";
    if (!out_path.empty() && !quiet) std::cout << "wrote " << out_path << "\n";
    return failed ? 1 : 0;
  } catch (const std::exception& e) {
    std::cerr << "error: " << e.what() << "\n";
    return 2;
  }
}
