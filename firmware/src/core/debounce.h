#pragma once
#include <stdint.h>

namespace aero {

// Contact debouncer: an edge is accepted after `confirm` consecutive samples
// that disagree with the stable state, and no sooner than `lockout_ms` after
// the previous accepted edge. A chattering contact never confirms.
class Debouncer {
 public:
  // Returns +1 on an accepted press, -1 on an accepted release, else 0.
  int update(bool raw, uint32_t t_ms, uint8_t confirm, uint16_t lockout_ms) {
    if (raw == stable_) {
      count_ = 0;
      return 0;
    }
    if (count_ < 255) ++count_;
    if (count_ < confirm) return 0;
    if (has_edge_ && (uint32_t)(t_ms - last_edge_ms_) < lockout_ms) return 0;
    stable_ = raw;
    count_ = 0;
    has_edge_ = true;
    last_edge_ms_ = t_ms;
    return raw ? 1 : -1;
  }

  bool stable() const { return stable_; }

 private:
  bool stable_ = false;
  uint8_t count_ = 0;
  bool has_edge_ = false;
  uint32_t last_edge_ms_ = 0;
};

}  // namespace aero
