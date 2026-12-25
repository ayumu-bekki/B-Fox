#ifndef BFOX_STOPWATCH_MAIN_APP_SETTING_H_
#define BFOX_STOPWATCH_MAIN_APP_SETTING_H_
// B-Fox Receiver for M5Stack StopWatch
// (C)2025 bekki.jp

#include <cstdint>

namespace bfox {

enum class Language : uint8_t { kJapanese, kEnglish };

/// User settings, persisted in NVS.
struct AppSetting {
  static constexpr int kMajorCount = 10;  // 0-9, same as the iOS app
  static constexpr int kStepCount = 5;    // volume and brightness: 1-5

  uint8_t major = 0;
  bool show_rssi = false;
  bool voice = false;
  bool haptic = false;
  uint8_t interval_sec = 5;  // 3, 5 or 10
  Language language = Language::kJapanese;
  uint8_t volume = 3;
  uint8_t brightness = 4;

  void Load();
  bool Save() const;
};

}  // namespace bfox

#endif  // BFOX_STOPWATCH_MAIN_APP_SETTING_H_
