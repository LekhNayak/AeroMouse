#pragma once
#include "config.h"
#include "one_euro.h"
#include "types.h"

namespace aero {

// Gyro -> hand yaw/pitch rates.
//  * gyro bias is learned from still blocks and keeps tracking slow drift
//  * accelerometer gravity gives wrist roll; gyro y/z are rotated by it so a
//    yaw of the hand moves the cursor sideways at any roll angle
//  * One Euro filter on both rates
// No accelerometer double integration, no magnetometer.
class MotionPipeline {
 public:
  void configure(const Config& cfg);
  void reset();

  void update(const Vec3& gyro_dps, const Vec3& accel_g, float dt);

  bool calibrated() const { return calibrated_; }
  const Vec3& bias() const { return bias_; }
  float rollDeg() const;

  // Filtered rates, deg/s, bias- and roll-corrected.
  //  yaw   > 0: fingertips swing toward the thumb (left)  -> cursor left
  //  pitch > 0: fingertips dip down                       -> cursor down
  float yawRate() const { return yaw_f_; }
  float pitchRate() const { return pitch_f_; }

  // Cursor counts per degree at a given hand speed (speed-dependent gain).
  float gainFor(float speed_dps) const;

  // Cursor counts for this step (before freeze/clutch gating).
  void cursorDelta(float dt, float* dx, float* dy) const;

  // Static helper, exposed for tests: rotate device-frame gyro y/z by roll.
  static void rollCompensate(float gy, float gz, float roll_rad, float* yaw, float* pitch);

 private:
  void trackBias(const Vec3& g, const Vec3& a, float dt);

  Config cfg_;
  OneEuroFilter yaw_filter_, pitch_filter_;
  Vec3 bias_ = {0, 0, 0};
  bool calibrated_ = false;
  Vec3 gravity_ = {0, 0, 1};
  bool gravity_init_ = false;
  float yaw_f_ = 0, pitch_f_ = 0;

  // Current bias block.
  float block_ms_ = 0;
  uint16_t block_n_ = 0;
  Vec3 sum_ = {0, 0, 0}, sumsq_ = {0, 0, 0};
  bool block_still_ = true;
};

}  // namespace aero
