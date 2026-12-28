#pragma once
// SPDX-License-Identifier: GPL-2.0-or-later
// Plausibility checks for decoded Vevor 7-in-1 values. Not part of rtl_433.

#include <cstdint>

namespace esphome {
namespace vevor7in1_decoder {

// The rain total only climbs, except for a restart after a battery change.
// A lower total is therefore ignored until CONFIRMATIONS telegrams in a row
// agree on it, meaning that none of them is lower than the one before.
class RainGuard {
 public:
  static constexpr int CONFIRMATIONS = 3;

  // Returns true if the total may be published.
  bool accept(float total) {
    if (this->has_total_ && total < this->total_) {
      this->count_ = (this->count_ > 0 && total >= this->candidate_) ? this->count_ + 1 : 1;
      this->candidate_ = total;
      if (this->count_ < CONFIRMATIONS)
        return false;
    }
    this->total_ = total;
    this->has_total_ = true;
    this->count_ = 0;
    return true;
  }

  void reset() { *this = RainGuard(); }

 private:
  float total_{0};
  float candidate_{0};
  int count_{0};
  bool has_total_{false};
};

// UV index and illuminance describe the same sky. Rejects a dark reading while
// the UV index is above 0, and light far too bright for the UV index. The limit
// leaves room for a low winter sun, which is bright at a UV index of 0.
inline bool illuminance_plausible(float uv_index, float lux) {
  if (uv_index >= 1 && lux < 100)
    return false;
  return lux <= 40000 + 20000 * uv_index;
}

}  // namespace vevor7in1_decoder
}  // namespace esphome
