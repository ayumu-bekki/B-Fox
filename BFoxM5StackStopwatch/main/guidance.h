#ifndef BFOX_STOPWATCH_MAIN_GUIDANCE_H_
#define BFOX_STOPWATCH_MAIN_GUIDANCE_H_
// B-Fox Receiver for M5Stack StopWatch
// (C)2025 bekki.jp

#include <cstdint>
#include <vector>

#include "app_setting.h"
#include "beacon_tracker.h"
#include "pulse_pattern.h"
#include "voice_player.h"

namespace bfox {

/// Announces the strongest beacon by voice and vibration.
/// All methods must be called from the UI task (vibration uses shared I2C).
class Guidance final {
 public:
  /// Call after every settings change.
  void Apply(const AppSetting& setting);
  void Update(const std::vector<Beacon>& beacons, int64_t now_ms);

 private:
  void Announce(const std::vector<Beacon>& beacons, int64_t now_ms);
  void SetMotor(uint8_t level);

  AppSetting setting_;
  VoicePlayer player_;
  PulsePattern haptic_;
  PulsePattern beep_;
  uint8_t haptic_strength_ = 0;
  int beep_hz_ = 0;
  uint8_t motor_ = 0;
  bool beep_on_ = false;
  int64_t next_ms_ = 0;
};

}  // namespace bfox

#endif  // BFOX_STOPWATCH_MAIN_GUIDANCE_H_
