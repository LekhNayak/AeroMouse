#include "oled.h"

#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#include "../core/types.h"
#include "pins.h"

namespace {

const int kW = 128, kH = 32;
const float kLowPct = 15.0f;  // same as Config::warn_pct_high

Adafruit_SSD1306 g_display(kW, kH, &Wire, -1);

const char* modeName(uint8_t mode, char* buf, size_t n) {
  switch (mode) {
    case (uint8_t)aero::Mode::Scroll: return "SCROLL";
    case (uint8_t)aero::Mode::Zoom: return "ZOOM";
    case (uint8_t)aero::Mode::Slides: return "SLIDES";
  }
  snprintf(buf, n, "MODE %u", mode);
  return buf;
}

const char* statusText(const aero::Output& v, bool low) {
  if (!v.connected) return "NO LINK";
  if (low) return "LOW BATTERY";
  if (v.usb) return "USB";
  return "READY";
}

}  // namespace

bool Oled::begin(TwoWire& wire) {
  wire.beginTransmission(pins::OLED_ADDR);
  if (wire.endTransmission() != 0) return false;  // nothing answered
  // reset = false (no reset pin), periphBegin = false (Wire already started).
  present_ = g_display.begin(SSD1306_SWITCHCAPVCC, pins::OLED_ADDR, false, false);
  if (!present_) return false;
  g_display.setRotation(AERO_OLED_ROTATION);
  g_display.ssd1306_command(SSD1306_SETCONTRAST);
  g_display.ssd1306_command(AERO_OLED_CONTRAST);
  g_display.clearDisplay();
  g_display.display();
  lit_ = true;
  return true;
}

void Oled::power(bool on) {
  g_display.ssd1306_command(on ? SSD1306_DISPLAYON : SSD1306_DISPLAYOFF);
  lit_ = on;
}

void Oled::off() {
  if (present_ && lit_) power(false);
}

void Oled::update(const aero::Output& v, uint32_t t_ms) {
  if (!present_) return;
  if (!v.screen_on) {
    off();
    return;
  }
  // Never stall the 200 Hz loop while the hand is steering the cursor.
  if (v.pointing || (v.active_contacts & aero::padBit(aero::PAD_RING))) return;

  const bool low = v.battery_percent >= 0 && v.battery_percent <= kLowPct;
  const bool hidden = low && ((t_ms / 500) & 1);  // percent blinks twice a second when low

  // Redraw only when something visible changed.
  uint32_t sig = v.mode | ((uint32_t)(uint8_t)v.battery_percent << 8) |
                 ((uint32_t)v.connected << 16) | ((uint32_t)v.usb << 17) |
                 ((uint32_t)hidden << 18) | ((uint32_t)low << 19);
  const bool was_off = !lit_;
  if (was_off) power(true);
  if (!was_off && have_sig_ && sig == sig_) return;
  sig_ = sig;
  have_sig_ = true;
  draw(v, t_ms, hidden);
}

void Oled::draw(const aero::Output& v, uint32_t, bool blink_hidden) {
  char buf[12], name[12];
  g_display.clearDisplay();
  g_display.setTextColor(SSD1306_WHITE);
  g_display.setTextWrap(false);

  // Top row: mode name left, percent right (size 2 = 12 px per character).
  g_display.setTextSize(2);
  g_display.setCursor(0, 0);
  g_display.print(modeName(v.mode, name, sizeof name));
  if (v.battery_percent >= 0) snprintf(buf, sizeof buf, "%d%%", v.battery_percent);
  else snprintf(buf, sizeof buf, "--%%");
  if (!blink_hidden) {
    g_display.setCursor(kW - 12 * (int)strlen(buf), 0);
    g_display.print(buf);
  }

  // Bottom row: status text left, battery bar right.
  const bool low = v.battery_percent >= 0 && v.battery_percent <= kLowPct;
  g_display.setTextSize(1);
  g_display.setCursor(0, 23);
  g_display.print(statusText(v, low));

  const int bx = kW - 30, by = 22, bw = 26, bh = 9;
  g_display.drawRect(bx, by, bw, bh, SSD1306_WHITE);
  g_display.fillRect(bx + bw, by + 2, 2, bh - 4, SSD1306_WHITE);  // terminal nub
  if (v.battery_percent > 0) {
    int fill = (bw - 4) * v.battery_percent / 100;
    if (fill < 1) fill = 1;
    g_display.fillRect(bx + 2, by + 2, fill, bh - 4, SSD1306_WHITE);
  }
  g_display.display();
}

void Oled::showSleeping() {
  if (!present_) return;
  if (!lit_) power(true);
  g_display.clearDisplay();
  g_display.setTextColor(SSD1306_WHITE);
  g_display.setTextSize(2);
  g_display.setCursor(0, 0);
  g_display.print("SLEEPING");
  g_display.setTextSize(1);
  g_display.setCursor(0, 23);
  g_display.print("Thumb+index wakes");
  g_display.display();
  have_sig_ = false;
}
