#pragma once
#include "types.h"

namespace aero {

// A DRV2605L waveform sequence: up to 8 entries for registers 0x04..0x0B.
// An entry 1..123 is a ROM effect; an entry with bit 7 set is a wait of
// (entry & 0x7F) x 10 ms. The list ends at the first 0 (or after 8).
struct HapticSequence {
  uint8_t steps[8];
  uint8_t count;
};

// Effect IDs from the TI DRV2605L ROM library (LRA library 6). They follow the
// datasheet's waveform table; confirm on the real motor in the tuning pass.
enum : uint8_t {
  DRV_STRONG_CLICK_100 = 1,
  DRV_SHARP_CLICK_100 = 4,
  DRV_SOFT_BUMP_100 = 7,
  DRV_DOUBLE_CLICK_100 = 10,
  DRV_TRIPLE_CLICK_100 = 12,
  DRV_ALERT_750MS = 15,
  DRV_BUZZ1_100 = 47,
};

HapticSequence hapticSequence(HapticEvent e, uint8_t arg);

// Higher wins when two events land in the same step.
int hapticPriority(HapticEvent e);

const char* hapticName(HapticEvent e);

}  // namespace aero
