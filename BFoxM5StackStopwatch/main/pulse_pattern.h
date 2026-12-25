#ifndef BFOX_STOPWATCH_MAIN_PULSE_PATTERN_H_
#define BFOX_STOPWATCH_MAIN_PULSE_PATTERN_H_
// B-Fox Receiver for M5Stack StopWatch
// (C)2025 bekki.jp

#include <algorithm>
#include <cstdint>

namespace bfox {

/// Counts out a beacon number as evenly spaced pulses (vibration or beeps).
class PulsePattern final {
 public:
  static constexpr int64_t kPeriodMs = 700;  // same as the iOS app
  static constexpr int64_t kPulseMs = 160;
  static constexpr int kMaxPulses = 10;

  /// Beacon number 0 still gives one pulse, as on iOS.
  void Start(int count, int64_t now_ms) {
    count_ = std::clamp(count, 1, kMaxPulses);
    start_ms_ = now_ms;
  }
  void Stop() { count_ = 0; }

  bool IsActive(int64_t now_ms) const {
    return count_ > 0 && now_ms - start_ms_ < count_ * kPeriodMs;
  }
  bool IsOn(int64_t now_ms) const {
    return IsActive(now_ms) && (now_ms - start_ms_) % kPeriodMs < kPulseMs;
  }

 private:
  int count_ = 0;
  int64_t start_ms_ = 0;
};

}  // namespace bfox

#endif  // BFOX_STOPWATCH_MAIN_PULSE_PATTERN_H_
