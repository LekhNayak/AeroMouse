#include "motion.h"

#include <math.h>

namespace aero {

static float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

void MotionPipeline::configure(const Config& cfg) {
  cfg_ = cfg;
  yaw_filter_.configure(cfg.oe_min_cutoff_hz, cfg.oe_beta, cfg.oe_d_cutoff_hz);
  pitch_filter_.configure(cfg.oe_min_cutoff_hz, cfg.oe_beta, cfg.oe_d_cutoff_hz);
}

void MotionPipeline::reset() {
  yaw_filter_.reset();
  pitch_filter_.reset();
  bias_ = {0, 0, 0};
  calibrated_ = false;
  gravity_init_ = false;
  yaw_f_ = pitch_f_ = 0;
  block_ms_ = 0;
  block_n_ = 0;
  sum_ = sumsq_ = {0, 0, 0};
  block_still_ = true;
}

void MotionPipeline::rollCompensate(float gy, float gz, float roll_rad, float* yaw, float* pitch) {
  float c = cosf(roll_rad), s = sinf(roll_rad);
  *yaw = gz * c + gy * s;
  *pitch = gy * c - gz * s;
}

float MotionPipeline::rollDeg() const {
  return atan2f(gravity_.y, gravity_.z) * 57.2957795f;
}

void MotionPipeline::trackBias(const Vec3& g, const Vec3& a, float dt) {
  float an = sqrtf(a.x * a.x + a.y * a.y + a.z * a.z);
  if (fabsf(an - 1.0f) > cfg_.still_accel_tol_g) block_still_ = false;
  sum_.x += g.x; sum_.y += g.y; sum_.z += g.z;
  sumsq_.x += g.x * g.x; sumsq_.y += g.y * g.y; sumsq_.z += g.z * g.z;
  ++block_n_;
  block_ms_ += dt * 1000.0f;
  if (block_ms_ < cfg_.bias_block_ms) return;

  float n = (float)block_n_;
  Vec3 mean = {sum_.x / n, sum_.y / n, sum_.z / n};
  float vx = sumsq_.x / n - mean.x * mean.x;
  float vy = sumsq_.y / n - mean.y * mean.y;
  float vz = sumsq_.z / n - mean.z * mean.z;
  float max_var = vx > vy ? vx : vy;
  if (vz > max_var) max_var = vz;
  float thr = cfg_.bias_still_std_dps;
  bool still = block_still_ && max_var < thr * thr;

  if (still) {
    if (!calibrated_) {
      bias_ = mean;
      calibrated_ = true;
      yaw_filter_.reset();
      pitch_filter_.reset();
    } else if (fabsf(mean.x - bias_.x) < cfg_.bias_max_step_dps &&
               fabsf(mean.y - bias_.y) < cfg_.bias_max_step_dps &&
               fabsf(mean.z - bias_.z) < cfg_.bias_max_step_dps) {
      bias_.x += (mean.x - bias_.x) * cfg_.bias_blend;
      bias_.y += (mean.y - bias_.y) * cfg_.bias_blend;
      bias_.z += (mean.z - bias_.z) * cfg_.bias_blend;
    }
  }
  block_ms_ = 0;
  block_n_ = 0;
  sum_ = sumsq_ = {0, 0, 0};
  block_still_ = true;
}

void MotionPipeline::update(const Vec3& gyro_dps, const Vec3& accel_g, float dt) {
  trackBias(gyro_dps, accel_g, dt);

  if (!gravity_init_) {
    gravity_ = accel_g;
    gravity_init_ = true;
  } else {
    float k = dt / (cfg_.gravity_tau_s + dt);
    gravity_.x += (accel_g.x - gravity_.x) * k;
    gravity_.y += (accel_g.y - gravity_.y) * k;
    gravity_.z += (accel_g.z - gravity_.z) * k;
  }
  float roll = atan2f(gravity_.y, gravity_.z);

  float gy = gyro_dps.y - bias_.y;
  float gz = gyro_dps.z - bias_.z;
  float yaw, pitch;
  rollCompensate(gy, gz, roll, &yaw, &pitch);
  yaw_f_ = yaw_filter_.filter(yaw, dt);
  pitch_f_ = pitch_filter_.filter(pitch, dt);
}

float MotionPipeline::gainFor(float speed_dps) const {
  float span = cfg_.speed_hi_dps - cfg_.speed_lo_dps;
  float t = span > 0 ? clampf((speed_dps - cfg_.speed_lo_dps) / span, 0.0f, 1.0f) : 1.0f;
  float s = t * t * (3.0f - 2.0f * t);
  return cfg_.gain_min + (cfg_.gain_max - cfg_.gain_min) * s;
}

void MotionPipeline::cursorDelta(float dt, float* dx, float* dy) const {
  float speed = sqrtf(yaw_f_ * yaw_f_ + pitch_f_ * pitch_f_);
  if (speed <= cfg_.deadband_dps) {
    *dx = *dy = 0;
    return;
  }
  float scale = (speed - cfg_.deadband_dps) / speed * gainFor(speed) * dt;
  *dx = -yaw_f_ * scale;
  *dy = pitch_f_ * scale;
}

}  // namespace aero
