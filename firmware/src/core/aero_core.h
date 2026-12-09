// Aero Mouse gesture engine: one call per sensor sample (every 5 ms on the
// glove). Takes contacts, IMU, link and battery state; returns HID reports,
// a haptic cue, battery reports and the deep-sleep request.
//
// Gesture map (spec section 8):
//   index side + middle side touching (clutch)  -> cursor follows the hand
//   thumb + index                                -> left click; hold = drag
//   thumb + middle                               -> right click
//   pinky tap                                    -> next mode (N buzzes)
//   pinky hold                                   -> voice shortcut (Win+H)
//   ring, mode 1 Scroll                          -> hold and tilt/turn to scroll
//   ring, mode 2 Zoom                            -> hold and tilt: Ctrl + wheel
//   ring, mode 3 Slides                          -> tap = next slide, hold = back
#pragma once
#include "battery_monitor.h"
#include "config.h"
#include "debounce.h"
#include "motion.h"
#include "types.h"

namespace aero {

class AeroCore {
 public:
  AeroCore() { configure(Config()); }

  void configure(const Config& cfg);
  void reset();

  void step(const CoreInput& in, Output& out);

  const Config& config() const { return cfg_; }
  const MotionPipeline& motion() const { return motion_; }
  const BatteryMonitor& battery() const { return battery_; }
  uint8_t mode() const { return mode_; }
  uint8_t buttons() const { return buttons_; }

 private:
  void emitHaptic(Output& out, HapticEvent e, uint8_t arg = 0);
  void pushMouse(Output& out, int dx, int dy, int wheel, int pan);
  void pushKey(Output& out, uint8_t mods, uint8_t key);
  void pushConsumer(Output& out, uint16_t usage);
  void tapKey(Output& out, uint8_t mods, uint8_t key);
  void freeze(uint32_t t) { freeze_until_ = t + cfg_.click_freeze_ms; }
  void endRingAction(Output& out);
  void releaseAll();
  void handleEdges(uint32_t t, uint8_t pressed, uint8_t released, Output& out);
  void handleHolds(uint32_t t, Output& out);
  void clearAccumulators() { acc_x_ = acc_y_ = acc_wheel_ = acc_pan_ = 0; }

  Config cfg_;
  MotionPipeline motion_;
  BatteryMonitor battery_;
  Debouncer pads_[PAD_COUNT];

  bool started_ = false;
  uint32_t last_t_ = 0;
  bool connected_ = false;
  uint8_t latched_ = 0;  // held across a link drop; ignored until released
  uint8_t active_ = 0;

  uint8_t buttons_ = 0;
  bool buttons_changed_ = false;
  uint32_t freeze_until_ = 0;
  uint32_t left_down_ms_ = 0;

  uint8_t mode_ = 1;
  uint32_t pinky_down_ms_ = 0;
  bool pinky_long_ = false;
  uint32_t ring_down_ms_ = 0;
  bool ring_long_ = false;
  bool ring_ctrl_ = false;

  float acc_x_ = 0, acc_y_ = 0, acc_wheel_ = 0, acc_pan_ = 0;

  // Screen wake tracking.
  bool screen_init_ = false;
  uint32_t screen_until_ = 0;
  uint8_t prev_active_ = 0, prev_mode_ = 1;
  bool prev_connected_ = false, prev_usb_ = false;
  bool reported_ = false;
  uint32_t last_report_ms_ = 0;
};

}  // namespace aero
