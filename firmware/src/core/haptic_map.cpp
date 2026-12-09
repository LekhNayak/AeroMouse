#include "haptic_map.h"

namespace aero {

static const uint8_t kWait100ms = 0x80 | 10;

static void push(HapticSequence& s, uint8_t v) {
  if (s.count < 8) s.steps[s.count++] = v;
}

static void buzzes(HapticSequence& s, uint8_t n) {
  if (n > 4) n = 4;  // 4 buzzes + 3 waits fill 7 of the 8 slots
  for (uint8_t i = 0; i < n; ++i) {
    if (i) push(s, kWait100ms);
    push(s, DRV_BUZZ1_100);
  }
}

HapticSequence hapticSequence(HapticEvent e, uint8_t arg) {
  HapticSequence s = {{0, 0, 0, 0, 0, 0, 0, 0}, 0};
  switch (e) {
    case HapticEvent::None: break;
    case HapticEvent::Click: push(s, DRV_SHARP_CLICK_100); break;
    case HapticEvent::RightClick: push(s, DRV_DOUBLE_CLICK_100); break;
    case HapticEvent::Mode: buzzes(s, arg ? arg : 1); break;
    case HapticEvent::Voice:
      push(s, DRV_SOFT_BUMP_100);
      push(s, kWait100ms);
      push(s, DRV_SOFT_BUMP_100);
      break;
    case HapticEvent::Connect: push(s, DRV_SOFT_BUMP_100); break;
    case HapticEvent::LowBattery: buzzes(s, 3); break;
    case HapticEvent::Sleep: push(s, DRV_ALERT_750MS); break;
  }
  return s;
}

int hapticPriority(HapticEvent e) {
  switch (e) {
    case HapticEvent::None: return 0;
    case HapticEvent::Click: return 1;
    case HapticEvent::RightClick: return 2;
    case HapticEvent::Voice: return 3;
    case HapticEvent::Mode: return 4;
    case HapticEvent::Connect: return 5;
    case HapticEvent::LowBattery: return 6;
    case HapticEvent::Sleep: return 7;
  }
  return 0;
}

const char* hapticName(HapticEvent e) {
  switch (e) {
    case HapticEvent::None: return "none";
    case HapticEvent::Click: return "click";
    case HapticEvent::RightClick: return "right_click";
    case HapticEvent::Mode: return "mode";
    case HapticEvent::Voice: return "voice";
    case HapticEvent::Connect: return "connect";
    case HapticEvent::LowBattery: return "low_battery";
    case HapticEvent::Sleep: return "sleep";
  }
  return "?";
}

}  // namespace aero
