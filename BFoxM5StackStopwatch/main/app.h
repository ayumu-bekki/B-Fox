#ifndef BFOX_STOPWATCH_MAIN_APP_H_
#define BFOX_STOPWATCH_MAIN_APP_H_
// B-Fox Receiver for M5Stack StopWatch
// (C)2025 bekki.jp

#include <cstdint>
#include <vector>

#include "app_setting.h"
#include "beacon_scanner.h"
#include "guidance.h"
#include "ui.h"

namespace bfox {

/// Application: input handling, screen state and power saving.
class App final {
 public:
  void Run();

 private:
  enum class Screen { kOn, kDimmed, kOff };

  void HandleInput(int64_t now_ms);
  void HandleTouch();
  void HandleConsole(int64_t now_ms);
  /// Radar <-> list. Returns to the radar from the settings.
  void ToggleList();
  void ChangePage(int step);
  void ChangeItem(int step);
  void ChangeValue(int step);
  void SaveSettingIfNeeded(int64_t now_ms);
  void UpdatePower(int64_t now_ms);
  void SetScreen(Screen screen);

  AppSetting setting_;
  BeaconScanner scanner_;
  Guidance guidance_;
  Ui ui_;
  UiState state_;
  std::vector<Beacon> beacons_;

  Screen screen_ = Screen::kOn;
  bool ignore_touch_ = false;
  bool ignore_button_ = false;
  int64_t last_input_ms_ = 0;
  int64_t last_beacon_ms_ = 0;
  int64_t next_power_check_ms_ = 0;
  int64_t save_at_ms_ = 0;  // 0: nothing to save
  bool usb_power_ = false;

  bool simulate_ = false;
  int64_t next_simulation_ms_ = 0;
};

}  // namespace bfox

#endif  // BFOX_STOPWATCH_MAIN_APP_H_
