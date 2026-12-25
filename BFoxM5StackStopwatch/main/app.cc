// B-Fox Receiver for M5Stack StopWatch
// (C)2025 bekki.jp

#include "app.h"

#include <M5Unified.h>
#include <esp_log.h>
#include <esp_random.h>
#include <esp_timer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>

#include "debug_console.h"

namespace bfox {
namespace {

constexpr char kTag[] = "App";

constexpr int64_t kFrameMs = 33;
constexpr int64_t kDimAfterMs = 60 * 1000;
constexpr int64_t kScreenOffAfterMs = 3 * 60 * 1000;  // while guiding only
constexpr int64_t kPowerOffAfterMs = 10 * 60 * 1000;  // no input, no beacon
constexpr int64_t kPowerCheckMs = 2000;
constexpr int64_t kSaveDelayMs = 1000;  // groups changes to spare the flash
constexpr int kSwipeDistance = 50;

int64_t NowMs() { return esp_timer_get_time() / 1000; }

template <typename T>
int Wrap(T value, int step, int count) {
  return (static_cast<int>(value) + step + count) % count;
}

}  // namespace

void App::Run() {
  setting_.Load();

  auto config = M5.config();
  config.internal_imu = false;
  config.internal_mic = false;
  config.output_power = false;  // no 5V output on the expansion port
  M5.begin(config);
  ESP_LOGI(kTag, "Board:%d Display:%dx%d Major:%d",
           static_cast<int>(M5.getBoard()), static_cast<int>(M5.Display.width()),
           static_cast<int>(M5.Display.height()), setting_.major);

  if (!ui_.Begin()) {
    ESP_LOGE(kTag, "Canvas allocation failed");
    M5.Display.drawString("Out of memory", 150, 220);
    return;
  }
  SetScreen(Screen::kOn);
  guidance_.Apply(setting_);
  if (!scanner_.Start(setting_.major)) {
    ESP_LOGE(kTag, "Scanner is not available");
  }
  debug_console::Begin();

  last_input_ms_ = last_beacon_ms_ = NowMs();
  while (true) {
    const int64_t now_ms = NowMs();
    M5.update();
    HandleInput(now_ms);
    HandleConsole(now_ms);

    beacons_ = scanner_.Snapshot();
    if (!beacons_.empty()) last_beacon_ms_ = now_ms;
    state_.scanning = scanner_.IsScanning();
    state_.list_scroll =
        std::clamp(state_.list_scroll, 0,
                   Ui::MaxListScroll(static_cast<int>(beacons_.size())));

    guidance_.Update(beacons_, now_ms);
    SaveSettingIfNeeded(now_ms);
    UpdatePower(now_ms);
    if (screen_ != Screen::kOff) {
      ui_.Draw(state_, setting_, beacons_, now_ms);
    }

    const int64_t elapsed = NowMs() - now_ms;
    debug_console::RecordFrame(elapsed);
    vTaskDelay(pdMS_TO_TICKS(std::max<int64_t>(kFrameMs - elapsed, 1)));
  }
}

void App::HandleInput(int64_t now_ms) {
  // Only the yellow button (C2, BtnA) is used. The blue one (C1) does nothing.
  const bool touched = M5.Touch.getCount() > 0;
  if (touched || M5.BtnA.isPressed() || M5.BtnA.wasReleased()) {
    last_input_ms_ = now_ms;
    if (screen_ == Screen::kOff) {
      ignore_touch_ = touched;
      ignore_button_ = M5.BtnA.isPressed();
    }
    if (screen_ != Screen::kOn) SetScreen(Screen::kOn);
  }

  if (ignore_button_) {  // this press only woke up the screen
    if (!M5.BtnA.isPressed() && !M5.BtnA.wasReleased()) ignore_button_ = false;
  } else if (M5.BtnA.wasClicked()) {
    ToggleList();
  }
  HandleTouch();
}

void App::HandleTouch() {
  if (M5.Touch.getCount() == 0) return;
  const auto& touch = M5.Touch.getDetail();
  if (ignore_touch_) {  // this touch only woke up the screen
    if (touch.wasReleased()) ignore_touch_ = false;
    return;
  }

  const int dx = touch.distanceX();
  const int dy = touch.distanceY();
  const bool horizontal = std::abs(dx) > std::abs(dy);
  if (state_.page == Page::kList && touch.isPressed() && !horizontal) {
    state_.list_scroll -= touch.deltaY();
  }
  if (!touch.wasReleased()) return;
  if (horizontal && std::abs(dx) >= kSwipeDistance) {
    ChangePage(dx < 0 ? 1 : -1);
  } else if (state_.page == Page::kSetting) {
    if (std::abs(dy) >= kSwipeDistance) {
      ChangeItem(dy < 0 ? 1 : -1);
    } else if (touch.wasClicked()) {
      if (touch.y < 164) {
        ChangeItem(-1);
      } else if (touch.y > 306) {
        ChangeItem(1);
      } else {
        ChangeValue(touch.x < Ui::kCenter ? -1 : 1);
      }
    }
  }
}

void App::HandleConsole(int64_t now_ms) {
  switch (debug_console::Poll()) {
    case 'a':
      ToggleList();
      break;
    case 'p':
      ChangePage(1);
      break;
    case 'i':
      ChangeItem(1);
      break;
    case 'v':
      if (state_.page == Page::kSetting) ChangeValue(1);
      break;
    case 'd':
      simulate_ = !simulate_;
      break;
    case 's':
      debug_console::SendScreenshot(ui_.canvas());
      break;
    default:
      break;
  }
  if (simulate_ && now_ms >= next_simulation_ms_) {
    next_simulation_ms_ = now_ms + 200;
    static constexpr struct {
      uint16_t minor;
      int rssi;
    } kBeacons[] = {{1, -50}, {3, -70}, {5, -62}, {12, -78}, {7, -85}, {4, -57}};
    for (const auto& beacon : kBeacons) {
      const int swing = std::lround(12 * std::sin(now_ms / 4000.0));
      scanner_.OnBeacon(setting_.major, beacon.minor,
                        beacon.rssi + (beacon.minor == 1 ? swing : 0) +
                            static_cast<int>(esp_random() % 5) - 2);
    }
  }
}

void App::ToggleList() {
  state_.page = state_.page == Page::kRadar ? Page::kList : Page::kRadar;
  state_.list_scroll = 0;
}

void App::ChangePage(int step) {
  state_.page = static_cast<Page>(
      Wrap(state_.page, step, static_cast<int>(Page::kCount)));
  state_.list_scroll = 0;
}

void App::ChangeItem(int step) {
  state_.item = static_cast<SettingItem>(
      Wrap(state_.item, step, static_cast<int>(SettingItem::kCount)));
}

void App::ChangeValue(int step) {
  switch (state_.item) {
    case SettingItem::kMajor:
      setting_.major = Wrap(setting_.major, step, AppSetting::kMajorCount);
      scanner_.SetMajor(setting_.major);
      break;
    case SettingItem::kShowRssi:
      setting_.show_rssi = !setting_.show_rssi;
      break;
    case SettingItem::kVoice:
      setting_.voice = !setting_.voice;
      break;
    case SettingItem::kHaptic:
      setting_.haptic = !setting_.haptic;
      break;
    case SettingItem::kInterval: {
      static constexpr uint8_t kIntervals[] = {3, 5, 10};
      const int index = setting_.interval_sec == 3    ? 0
                        : setting_.interval_sec == 10 ? 2
                                                      : 1;
      setting_.interval_sec = kIntervals[Wrap(index, step, 3)];
      break;
    }
    case SettingItem::kVolume:
      setting_.volume =
          Wrap(setting_.volume - 1, step, AppSetting::kStepCount) + 1;
      break;
    case SettingItem::kBrightness:
      setting_.brightness =
          Wrap(setting_.brightness - 1, step, AppSetting::kStepCount) + 1;
      SetScreen(Screen::kOn);
      break;
    case SettingItem::kLanguage:
      setting_.language = static_cast<Language>(Wrap(setting_.language, step, 2));
      break;
    default:
      return;  // version: nothing to change
  }
  // Major is applied to the scanner first, so guidance never reports old data
  beacons_ = scanner_.Snapshot();
  guidance_.Apply(setting_);
  save_at_ms_ = NowMs() + kSaveDelayMs;
}

void App::SaveSettingIfNeeded(int64_t now_ms) {
  if (save_at_ms_ != 0 && now_ms >= save_at_ms_) {
    save_at_ms_ = 0;
    setting_.Save();
  }
}

void App::UpdatePower(int64_t now_ms) {
  if (now_ms >= next_power_check_ms_) {
    next_power_check_ms_ = now_ms + kPowerCheckMs;
    state_.battery = M5.Power.getBatteryLevel();
    state_.charging = M5.Power.isCharging() == m5::Power_Class::is_charging;
    usb_power_ = M5.Power.getVBUSVoltage() > 4000;
  }

  const int64_t idle_ms = now_ms - last_input_ms_;
  const bool guiding = setting_.voice || setting_.haptic;
  if (guiding && idle_ms >= kScreenOffAfterMs) {
    SetScreen(Screen::kOff);
  } else if (idle_ms >= kDimAfterMs) {
    SetScreen(Screen::kDimmed);
  }

  if (!usb_power_ && idle_ms >= kPowerOffAfterMs &&
      now_ms - last_beacon_ms_ >= kPowerOffAfterMs) {
    ESP_LOGI(kTag, "Idle, powering off");
    if (save_at_ms_ != 0) setting_.Save();
    M5.Power.setVibration(0);
    M5.Power.powerOff();
  }
}

void App::SetScreen(Screen screen) {
  static constexpr uint8_t kBrightness[AppSetting::kStepCount] = {40, 85, 130,
                                                                  190, 255};
  const uint8_t on = kBrightness[setting_.brightness - 1];
  const uint8_t value = screen == Screen::kOn       ? on
                        : screen == Screen::kDimmed ? on / 3
                                                    : 0;
  if (screen_ != screen || M5.Display.getBrightness() != value) {
    ui_.SetBrightness(value);
  }
  screen_ = screen;
}

}  // namespace bfox
