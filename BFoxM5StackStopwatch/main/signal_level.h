#ifndef BFOX_STOPWATCH_MAIN_SIGNAL_LEVEL_H_
#define BFOX_STOPWATCH_MAIN_SIGNAL_LEVEL_H_
// B-Fox Receiver for M5Stack StopWatch
// (C)2025 bekki.jp

#include <algorithm>

namespace bfox {

// Same range and five stages as the iOS app.
inline constexpr float kRssiNear = -30.0f;
inline constexpr float kRssiFar = -90.0f;

enum class SignalLevel : int {
  kVeryWeak = 1,
  kWeak = 2,
  kMedium = 3,
  kStrong = 4,
  kVeryStrong = 5,
};

/// Maps dBm to 0.0 (far) - 1.0 (near).
inline float NormalizeRssi(float rssi) {
  return (std::clamp(rssi, kRssiFar, kRssiNear) - kRssiFar) /
         (kRssiNear - kRssiFar);
}

inline SignalLevel ToSignalLevel(float rssi) {
  const float n = NormalizeRssi(rssi);
  if (n >= 0.8f) return SignalLevel::kVeryStrong;
  if (n >= 0.6f) return SignalLevel::kStrong;
  if (n >= 0.4f) return SignalLevel::kMedium;
  if (n >= 0.2f) return SignalLevel::kWeak;
  return SignalLevel::kVeryWeak;
}

}  // namespace bfox

#endif  // BFOX_STOPWATCH_MAIN_SIGNAL_LEVEL_H_
