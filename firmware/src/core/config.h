// Tunable parameters. Every number the tuning pass may touch lives here.
#pragma once
#include <stdint.h>

namespace aero {

struct Config {
  // --- Reports -----------------------------------------------------------
  uint16_t report_interval_ms = 10;  // motion reports at most this often (R3, R5)

  // --- Contacts ----------------------------------------------------------
  uint8_t debounce_samples = 2;        // consecutive equal samples to accept an edge
  uint16_t debounce_lockout_ms = 30;   // ignore further edges this long after one

  // --- Clicks and drag ---------------------------------------------------
  uint16_t click_freeze_ms = 150;      // cursor frozen after a press or release (R4)
  uint16_t drag_hold_ms = 300;         // left held this long = drag
  bool drag_moves_without_clutch = true;  // during a drag, motion needs no clutch

  // --- Ring / pinky ------------------------------------------------------
  uint16_t long_press_ms = 600;        // pinky hold = voice, ring hold = slide back
  uint8_t mode_count = 3;              // 1 scroll, 2 zoom, 3 slides
  bool voice_uses_consumer = false;    // false: Win+H; true: consumer Voice Command

  // --- Motion (angular rates in deg/s) ----------------------------------
  float gain_min = 6.0f;               // counts per degree at slow speed
  float gain_max = 18.0f;              // counts per degree at fast speed
  float speed_lo_dps = 5.0f;
  float speed_hi_dps = 120.0f;
  float deadband_dps = 0.6f;           // soft deadband on hand speed
  float oe_min_cutoff_hz = 2.0f;       // One Euro filter
  float oe_beta = 0.01f;
  float oe_d_cutoff_hz = 1.0f;
  float gravity_tau_s = 0.10f;         // accelerometer low-pass for roll

  // Gyro bias: recalibrate from blocks of still samples.
  uint16_t bias_block_ms = 500;
  float bias_still_std_dps = 0.8f;     // block is "still" below this std dev
  float bias_max_step_dps = 2.0f;      // reject blocks whose mean jumps more (slow turns)
  float bias_blend = 0.3f;             // fraction of the new estimate taken per block
  float still_accel_tol_g = 0.08f;     // | |a| - 1 g | must stay below this

  // --- Scroll / zoom -----------------------------------------------------
  float scroll_detents_per_deg = 0.25f;
  float pan_detents_per_deg = 0.25f;

  // --- Battery (R6, R8) --------------------------------------------------
  float warn_pct_high = 15.0f;
  float warn_pct_low = 5.0f;
  float warn_rearm_pct = 3.0f;         // re-arm a warning after charging this far above it
  float sleep_pct = 2.0f;
  float sleep_volts = 3.30f;
  uint8_t sleep_confirm_samples = 3;   // ignore a single sagging reading
  uint32_t battery_report_period_ms = 60000;
  float battery_report_delta_pct = 5.0f;

  // --- OLED --------------------------------------------------------------
  // Lit this long after any contact change, mode change, link change, USB
  // plug or low-battery warning. 0 = always on (uses more battery).
  uint32_t screen_timeout_ms = 8000;
};

}  // namespace aero
