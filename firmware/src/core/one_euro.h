#pragma once
#include <math.h>

namespace aero {

// One Euro filter (Casiez et al., CHI 2012): a low-pass whose cutoff rises
// with the signal's rate of change, so slow motion is smooth and fast motion
// has little lag.
class OneEuroFilter {
 public:
  void configure(float min_cutoff_hz, float beta, float d_cutoff_hz) {
    min_cutoff_ = min_cutoff_hz;
    beta_ = beta;
    d_cutoff_ = d_cutoff_hz;
  }

  void reset() { initialized_ = false; }

  float filter(float x, float dt) {
    if (!initialized_ || dt <= 0.0f) {
      initialized_ = true;
      x_prev_ = x;
      dx_prev_ = 0.0f;
      return x;
    }
    float dx = (x - x_prev_) / dt;
    dx_prev_ = lerp(dx_prev_, dx, alpha(d_cutoff_, dt));
    float cutoff = min_cutoff_ + beta_ * fabsf(dx_prev_);
    x_prev_ = lerp(x_prev_, x, alpha(cutoff, dt));
    return x_prev_;
  }

  float value() const { return x_prev_; }

 private:
  static float alpha(float cutoff_hz, float dt) {
    const float kTwoPi = 6.28318530718f;
    float tau = 1.0f / (kTwoPi * cutoff_hz);
    return 1.0f / (1.0f + tau / dt);
  }
  static float lerp(float a, float b, float t) { return a + (b - a) * t; }

  float min_cutoff_ = 1.0f, beta_ = 0.0f, d_cutoff_ = 1.0f;
  bool initialized_ = false;
  float x_prev_ = 0.0f, dx_prev_ = 0.0f;
};

}  // namespace aero
