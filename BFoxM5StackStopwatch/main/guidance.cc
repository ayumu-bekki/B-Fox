// B-Fox Receiver for M5Stack StopWatch
// (C)2025 bekki.jp

#include "guidance.h"

#include <M5Unified.h>

#include "signal_level.h"

namespace bfox {
namespace {

// Motor duty per signal level. The weakest step stays above the point where
// the motor would no longer spin up.
constexpr uint8_t kMotorDuty[] = {0, 110, 145, 180, 215, 255};
constexpr int kBeepHz[] = {0, 600, 800, 1050, 1400, 1900};

}  // namespace

void Guidance::Apply(const AppSetting& setting) {
  const bool restart = setting.voice != setting_.voice ||
                       setting.haptic != setting_.haptic ||
                       setting.interval_sec != setting_.interval_sec;
  setting_ = setting;
  player_.SetVolume(setting.volume);
  if (!setting.voice) {
    player_.Stop();
    beep_.Stop();
  }
  if (!setting.haptic) haptic_.Stop();
  if (restart) next_ms_ = 0;  // announce immediately, as on iOS
}

void Guidance::Update(const std::vector<Beacon>& beacons, int64_t now_ms) {
  // A long count may exceed the interval: let it finish first
  if ((setting_.voice || setting_.haptic) && now_ms >= next_ms_ &&
      !haptic_.IsActive(now_ms) && !beep_.IsActive(now_ms)) {
    Announce(beacons, now_ms);
  }
  SetMotor(haptic_.IsOn(now_ms) ? haptic_strength_ : 0);

  const bool beep_on = beep_.IsOn(now_ms);
  if (beep_on && !beep_on_) player_.Beep(beep_hz_, PulsePattern::kPulseMs);
  beep_on_ = beep_on;

  player_.Update();
}

void Guidance::Announce(const std::vector<Beacon>& beacons, int64_t now_ms) {
  next_ms_ = now_ms + setting_.interval_sec * 1000;
  haptic_.Stop();
  beep_.Stop();
  if (beacons.empty()) {
    if (setting_.voice) player_.PlayNoSignal();
    return;  // no beacon: no vibration, as on iOS
  }
  const Beacon& strongest = beacons.front();
  const SignalLevel level = ToSignalLevel(strongest.rssi);
  const int index = static_cast<int>(level);
  if (setting_.haptic) {
    haptic_strength_ = kMotorDuty[index];
    haptic_.Start(strongest.minor, now_ms);
  }
  if (setting_.voice &&
      !player_.Announce(setting_.language, strongest.minor, level)) {
    beep_hz_ = kBeepHz[index];  // voice clips are not generated yet
    beep_.Start(strongest.minor, now_ms);
    beep_on_ = false;
  }
}

void Guidance::SetMotor(uint8_t level) {
  if (level == motor_) return;
  motor_ = level;
  M5.Power.setVibration(level);
}

}  // namespace bfox
