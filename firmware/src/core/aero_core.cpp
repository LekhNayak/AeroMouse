#include "aero_core.h"

#include <math.h>
#include <string.h>

#include "haptic_map.h"

namespace aero {

static int clamp127(float v) {
  int i = (int)v;  // truncate toward zero; the remainder stays accumulated
  return i > 127 ? 127 : (i < -127 ? -127 : i);
}

static bool reached(uint32_t now, uint32_t since, uint32_t span) {
  return (uint32_t)(now - since) >= span;
}

void AeroCore::configure(const Config& cfg) {
  cfg_ = cfg;
  motion_.configure(cfg);
  battery_.configure(cfg);
  reset();
}

void AeroCore::reset() {
  motion_.reset();
  battery_.reset();
  for (int i = 0; i < PAD_COUNT; ++i) pads_[i] = Debouncer();
  started_ = false;
  last_t_ = 0;
  connected_ = false;
  latched_ = active_ = 0;
  buttons_ = 0;
  buttons_changed_ = false;
  freeze_until_ = 0;
  left_down_ms_ = 0;
  mode_ = 1;
  pinky_down_ms_ = ring_down_ms_ = 0;
  pinky_long_ = ring_long_ = ring_ctrl_ = false;
  clearAccumulators();
  reported_ = false;
  last_report_ms_ = 0;
  screen_init_ = false;
  screen_until_ = 0;
  prev_active_ = 0;
  prev_mode_ = 1;
  prev_connected_ = prev_usb_ = false;
}

void AeroCore::emitHaptic(Output& out, HapticEvent e, uint8_t arg) {
  if (hapticPriority(e) > hapticPriority(out.haptic)) {
    out.haptic = e;
    out.haptic_arg = arg;
  }
}

void AeroCore::pushMouse(Output& out, int dx, int dy, int wheel, int pan) {
  if (out.report_count >= kMaxReportsPerStep) return;
  HidReport& r = out.reports[out.report_count++];
  memset(&r, 0, sizeof(r));
  r.kind = REPORT_MOUSE;
  r.mouse.buttons = buttons_;
  r.mouse.x = (int8_t)dx;
  r.mouse.y = (int8_t)dy;
  r.mouse.wheel = (int8_t)wheel;
  r.mouse.pan = (int8_t)pan;
}

void AeroCore::pushKey(Output& out, uint8_t mods, uint8_t key) {
  if (out.report_count >= kMaxReportsPerStep) return;
  HidReport& r = out.reports[out.report_count++];
  memset(&r, 0, sizeof(r));
  r.kind = REPORT_KEYBOARD;
  r.key.modifiers = mods;
  r.key.key = key;
}

void AeroCore::pushConsumer(Output& out, uint16_t usage) {
  if (out.report_count >= kMaxReportsPerStep) return;
  HidReport& r = out.reports[out.report_count++];
  memset(&r, 0, sizeof(r));
  r.kind = REPORT_CONSUMER;
  r.consumer = usage;
}

void AeroCore::tapKey(Output& out, uint8_t mods, uint8_t key) {
  // Keep Ctrl held if a zoom is in progress.
  uint8_t base = ring_ctrl_ ? MOD_LCTRL : 0;
  pushKey(out, (uint8_t)(base | mods), key);
  pushKey(out, base, 0);
}

void AeroCore::endRingAction(Output& out) {
  if (ring_ctrl_) {
    ring_ctrl_ = false;
    pushKey(out, 0, 0);
  }
  acc_wheel_ = acc_pan_ = 0;
}

void AeroCore::releaseAll() {
  if (buttons_) buttons_changed_ = true;
  buttons_ = 0;
  ring_ctrl_ = false;
  pinky_long_ = ring_long_ = true;  // a hold in progress must not fire later
  clearAccumulators();
}

void AeroCore::handleEdges(uint32_t t, uint8_t pressed, uint8_t released, Output& out) {
  // Left button / drag: thumb + index.
  if (pressed & padBit(PAD_INDEX)) {
    buttons_ |= BUTTON_LEFT;
    buttons_changed_ = true;
    left_down_ms_ = t;
    freeze(t);
    emitHaptic(out, HapticEvent::Click);
  }
  if (released & padBit(PAD_INDEX)) {
    if (reached(t, left_down_ms_, cfg_.drag_hold_ms)) emitHaptic(out, HapticEvent::Click);
    buttons_ &= (uint8_t)~BUTTON_LEFT;
    buttons_changed_ = true;
    freeze(t);
  }

  // Right button: thumb + middle.
  if (pressed & padBit(PAD_MIDDLE)) {
    buttons_ |= BUTTON_RIGHT;
    buttons_changed_ = true;
    freeze(t);
    emitHaptic(out, HapticEvent::RightClick);
  }
  if (released & padBit(PAD_MIDDLE)) {
    buttons_ &= (uint8_t)~BUTTON_RIGHT;
    buttons_changed_ = true;
    freeze(t);
  }

  // Pinky: tap = next mode, hold = voice (fired in handleHolds).
  if (pressed & padBit(PAD_PINKY)) {
    pinky_down_ms_ = t;
    pinky_long_ = false;
  }
  if ((released & padBit(PAD_PINKY)) && !pinky_long_) {
    endRingAction(out);
    ring_long_ = true;  // a ring hold that spans a mode change does nothing on release
    mode_ = (uint8_t)(mode_ % cfg_.mode_count + 1);
    emitHaptic(out, HapticEvent::Mode, mode_);
  }

  // Ring: mode-dependent.
  if (pressed & padBit(PAD_RING)) {
    ring_down_ms_ = t;
    ring_long_ = false;
    acc_wheel_ = acc_pan_ = 0;
    if (mode_ == (uint8_t)Mode::Zoom) {
      ring_ctrl_ = true;
      pushKey(out, MOD_LCTRL, 0);
    }
  }
  if (released & padBit(PAD_RING)) {
    if (mode_ == (uint8_t)Mode::Slides && !ring_long_) {
      tapKey(out, 0, KEY_RIGHT_ARROW);
      emitHaptic(out, HapticEvent::Click);
    }
    endRingAction(out);
  }
}

void AeroCore::handleHolds(uint32_t t, Output& out) {
  if ((active_ & padBit(PAD_PINKY)) && !pinky_long_ &&
      reached(t, pinky_down_ms_, cfg_.long_press_ms)) {
    pinky_long_ = true;
    if (cfg_.voice_uses_consumer) {
      pushConsumer(out, CONSUMER_VOICE_COMMAND);
      pushConsumer(out, 0);
    } else {
      tapKey(out, MOD_LGUI, KEY_H);  // Windows voice typing
    }
    emitHaptic(out, HapticEvent::Voice);
  }
  if ((active_ & padBit(PAD_RING)) && mode_ == (uint8_t)Mode::Slides && !ring_long_ &&
      reached(t, ring_down_ms_, cfg_.long_press_ms)) {
    ring_long_ = true;
    tapKey(out, 0, KEY_LEFT_ARROW);
    emitHaptic(out, HapticEvent::Click);
  }
}

void AeroCore::step(const CoreInput& in, Output& out) {
  memset(&out, 0, sizeof(out));
  const uint32_t t = in.t_ms;

  float dt = started_ ? (float)(uint32_t)(t - last_t_) * 0.001f : 0.005f;
  if (dt <= 0.0f) dt = 0.001f;
  if (dt > 0.05f) dt = 0.05f;
  started_ = true;
  last_t_ = t;

  // 1. Motion runs every step so bias tracking and filters stay warm.
  motion_.update(in.gyro_dps, in.accel_g, dt);

  // 2. Battery.
  BatteryMonitor::Result b = battery_.update(t, in.battery, in.usb_present);
  if (b.report) {
    out.battery_level_due = true;
    out.battery_level = b.level;
  }
  if (b.warn) emitHaptic(out, HapticEvent::LowBattery);
  if (b.sleep) {
    out.enter_deep_sleep = true;
    emitHaptic(out, HapticEvent::Sleep);
  }

  // 3. Contacts.
  uint8_t stable = 0;
  for (int i = 0; i < PAD_COUNT; ++i) {
    pads_[i].update(((in.contacts >> i) & 1) != 0, t, cfg_.debounce_samples,
                    cfg_.debounce_lockout_ms);
    if (pads_[i].stable()) stable |= (uint8_t)(1u << i);
  }

  // 4. Link. A dropped link releases everything (R11); contacts still held
  //    when it returns must be lifted before they act again.
  buttons_changed_ = false;
  if (in.connected && !connected_) {
    emitHaptic(out, HapticEvent::Connect);
    reported_ = false;
    buttons_changed_ = true;  // resync the host with a clean report
  }
  if (!in.connected && connected_) releaseAll();
  connected_ = in.connected;
  if (!connected_) latched_ = stable;
  latched_ &= stable;

  uint8_t active = (uint8_t)(stable & ~latched_);
  uint8_t pressed = (uint8_t)(active & ~active_);
  uint8_t released = (uint8_t)(active_ & ~active);
  active_ = active;

  if (connected_) {
    handleEdges(t, pressed, released, out);
    handleHolds(t, out);
  }

  // 5. Motion routing.
  const bool frozen = (int32_t)(t - freeze_until_) < 0;
  const bool scrolling = connected_ && (active_ & padBit(PAD_RING)) &&
                         (mode_ == (uint8_t)Mode::Scroll || mode_ == (uint8_t)Mode::Zoom);
  const bool clutch = (active_ & padBit(PAD_INDEX_SIDE)) != 0;
  const bool dragging = (buttons_ & BUTTON_LEFT) && cfg_.drag_moves_without_clutch &&
                        reached(t, left_down_ms_, cfg_.drag_hold_ms);
  const bool pointing = connected_ && !scrolling && motion_.calibrated() && (clutch || dragging);

  if (pointing && !frozen) {
    float dx, dy;
    motion_.cursorDelta(dt, &dx, &dy);
    acc_x_ += dx;
    acc_y_ += dy;
  } else {
    acc_x_ = acc_y_ = 0;  // stop at once; drop any sub-count remainder
  }

  if (scrolling && motion_.calibrated()) {
    float pitch = motion_.pitchRate(), yaw = motion_.yawRate();
    if (fabsf(pitch) < cfg_.deadband_dps) pitch = 0;
    if (fabsf(yaw) < cfg_.deadband_dps) yaw = 0;
    acc_wheel_ += -pitch * dt * cfg_.scroll_detents_per_deg;
    if (mode_ == (uint8_t)Mode::Scroll) acc_pan_ += -yaw * dt * cfg_.pan_detents_per_deg;
  } else {
    acc_wheel_ = acc_pan_ = 0;
  }

  // 6. Mouse report: at once on a button change, otherwise at most every
  //    report_interval_ms while there is motion.
  int dx = clamp127(acc_x_), dy = clamp127(acc_y_);
  int wh = clamp127(acc_wheel_), pan = clamp127(acc_pan_);
  bool has_motion = dx || dy || wh || pan;
  bool due = !reported_ || reached(t, last_report_ms_, cfg_.report_interval_ms);
  if (connected_ && (buttons_changed_ || (has_motion && due))) {
    pushMouse(out, dx, dy, wh, pan);
    acc_x_ -= (float)dx;
    acc_y_ -= (float)dy;
    acc_wheel_ -= (float)wh;
    acc_pan_ -= (float)pan;
    reported_ = true;
    last_report_ms_ = t;
  }

  out.buttons = buttons_;
  out.active_contacts = active_;
  out.pointing = pointing;
  out.frozen = frozen;
  out.mode = mode_;

  // 7. Screen: lit for a while after anything you would want to look at.
  out.battery_percent = battery_.haveReading() ? (int8_t)(battery_.percent() + 0.5f) : -1;
  out.connected = connected_;
  out.usb = in.usb_present;
  bool wake = !screen_init_ || active_ != prev_active_ || mode_ != prev_mode_ ||
              connected_ != prev_connected_ || in.usb_present != prev_usb_ ||
              out.haptic == HapticEvent::LowBattery || out.haptic == HapticEvent::Sleep;
  if (wake) {
    screen_init_ = true;
    screen_until_ = t + cfg_.screen_timeout_ms;
  }
  prev_active_ = active_;
  prev_mode_ = mode_;
  prev_connected_ = connected_;
  prev_usb_ = in.usb_present;
  out.screen_on = cfg_.screen_timeout_ms == 0 || (int32_t)(screen_until_ - t) > 0;
}

}  // namespace aero
