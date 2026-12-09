// Shared types for the Aero Mouse logic core.
// Pure C++11, no Arduino headers: compiled by both the firmware (PlatformIO)
// and the PC simulator (CMake).
#pragma once
#include <stdint.h>

namespace aero {

// Sensed electrode pads. Bit i of a contact mask is set when pad i touches a
// ground-tied patch (thumb or middle-side) and its GPIO reads low.
enum Pad : uint8_t {
  PAD_INDEX = 0,   // D0  index fingertip pad: thumb + index = left click / drag
  PAD_INDEX_SIDE,  // D1  index side patch: touches middle side = clutch (move)
  PAD_MIDDLE,      // D2  middle fingertip pad: thumb + middle = right click
  PAD_RING,        // D3  ring pad: mode action (scroll / zoom / slides)
  PAD_PINKY,       // D6  pinky pad: tap = next mode, hold = voice shortcut
  PAD_COUNT
};

inline uint8_t padBit(Pad p) { return (uint8_t)(1u << p); }

struct Vec3 {
  float x, y, z;
};

// Device frame (right hand, palm down, pod on the back of the hand):
//   +x toward the fingertips, +y toward the thumb, +z out of the back of the hand.
// The firmware remaps raw IMU axes into this frame (see hal/pins.h).

struct BatterySample {
  bool valid;     // true on ticks where a new reading is available
  float percent;  // state of charge 0..100
  float volts;    // cell voltage; <= 0 if unknown
};

struct CoreInput {
  uint32_t t_ms;     // monotonic time
  uint8_t contacts;  // raw contact bits for this sample (1 = touching)
  Vec3 gyro_dps;     // angular rate, device frame, degrees/s
  Vec3 accel_g;      // specific force, device frame, g (reads +1 g "up" at rest)
  bool connected;    // BLE link up and HID ready
  bool usb_present;  // USB-C VBUS detected (charging or powered)
  BatterySample battery;
};

enum class HapticEvent : uint8_t {
  None = 0,
  Click,       // left button press, drag release
  RightClick,  // right button press
  Mode,        // mode change, arg = new mode number (N buzzes)
  Voice,       // voice shortcut fired
  Connect,     // BLE link established
  LowBattery,  // 15% and 5% warnings
  Sleep,       // about to enter deep sleep
};

enum class Mode : uint8_t { Scroll = 1, Zoom = 2, Slides = 3 };

enum ReportKind : uint8_t { REPORT_MOUSE = 0, REPORT_KEYBOARD, REPORT_CONSUMER };

// HID report ID 1. Matches the report map in hal/hid_service.cpp.
struct MouseReport {
  uint8_t buttons;  // bit0 left, bit1 right
  int8_t x, y;      // +x right, +y down
  int8_t wheel;     // +1 = scroll up one detent
  int8_t pan;       // +1 = scroll right
};

// HID report ID 2, reduced to one key (the core never needs more).
struct KeyReport {
  uint8_t modifiers;  // HID modifier bits
  uint8_t key;        // HID usage, 0 = none
};

struct HidReport {
  ReportKind kind;
  MouseReport mouse;
  KeyReport key;
  uint16_t consumer;  // HID report ID 3: consumer usage, 0 = released
};

enum : uint8_t { BUTTON_LEFT = 0x01, BUTTON_RIGHT = 0x02 };

// HID keyboard usages and modifiers used by the gesture map.
enum : uint8_t {
  MOD_LCTRL = 0x01,
  MOD_LGUI = 0x08,
  KEY_H = 0x0B,
  KEY_RIGHT_ARROW = 0x4F,
  KEY_LEFT_ARROW = 0x50,
};
enum : uint16_t { CONSUMER_VOICE_COMMAND = 0x00CF };

static const uint8_t kMaxReportsPerStep = 8;

struct Output {
  HidReport reports[kMaxReportsPerStep];
  uint8_t report_count;

  HapticEvent haptic;  // at most one per step (highest priority wins)
  uint8_t haptic_arg;

  bool battery_level_due;  // send BLE Battery Level now
  uint8_t battery_level;

  bool enter_deep_sleep;

  // Observable state, for logging and the simulator.
  uint8_t buttons;
  uint8_t active_contacts;  // debounced contacts used by the gesture engine
  bool pointing;            // cursor motion is live this step
  bool frozen;              // post-click freeze is active
  uint8_t mode;

  // For the OLED (hal/oled.cpp): everything it draws, plus when it should be lit.
  int8_t battery_percent;  // 0..100, -1 until the first reading
  bool connected;
  bool usb;
  bool screen_on;
};

}  // namespace aero
