// oled: 0.91" 128x32 SSD1306 on the shared I2C bus (0x3C).
//
//   +--------------------------------+
//   | SCROLL                    87%  |   mode name, battery percent (size 2)
//   |                                |
//   | READY                    [####]|   status, battery bar
//   +--------------------------------+
//
// The screen is lit only while core Output.screen_on is set (after a contact,
// mode change, link change, USB plug or low-battery warning), which saves
// power and avoids burn-in.
//
// A full redraw is about 12 ms of blocking I2C, so the screen is redrawn only
// when its content changes, and never while the cursor or scroll is live.
#pragma once
#include <Arduino.h>
#include <Wire.h>

#include "../core/types.h"

#ifndef AERO_OLED_ROTATION
#define AERO_OLED_ROTATION 0  // 2 = upside down; use whichever reads right on your hand
#endif
#ifndef AERO_OLED_CONTRAST
#define AERO_OLED_CONTRAST 0x40  // 0x00..0xFF; lower = less current
#endif

class Oled {
 public:
  bool begin(TwoWire& wire);
  bool present() const { return present_; }

  void update(const aero::Output& view, uint32_t t_ms);
  void showSleeping();
  void off();

 private:
  void draw(const aero::Output& view, uint32_t t_ms, bool blink_hidden);
  void power(bool on);

  bool present_ = false;
  bool lit_ = false;
  bool have_sig_ = false;
  uint32_t sig_ = 0;
};
