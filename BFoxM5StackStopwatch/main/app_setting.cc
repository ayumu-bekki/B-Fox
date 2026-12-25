// B-Fox Receiver for M5Stack StopWatch
// (C)2025 bekki.jp

#include "app_setting.h"

#include <esp_log.h>
#include <nvs.h>

namespace bfox {
namespace {

constexpr char kTag[] = "AppSetting";
constexpr char kNamespace[] = "bfox";

}  // namespace

void AppSetting::Load() {
  nvs_handle_t handle;
  if (nvs_open(kNamespace, NVS_READONLY, &handle) != ESP_OK) {
    ESP_LOGI(kTag, "No saved settings, using defaults");
    return;
  }
  // Out of range values keep the default
  const auto read = [handle](const char* key, int min, int max, int fallback) {
    uint8_t value = 0;
    if (nvs_get_u8(handle, key, &value) != ESP_OK || value < min ||
        value > max) {
      return static_cast<uint8_t>(fallback);
    }
    return value;
  };
  major = read("major", 0, kMajorCount - 1, major);
  show_rssi = read("rssi", 0, 1, show_rssi);
  voice = read("voice", 0, 1, voice);
  haptic = read("haptic", 0, 1, haptic);
  interval_sec = read("interval", 3, 10, interval_sec);
  if (interval_sec != 3 && interval_sec != 10) interval_sec = 5;
  language = static_cast<Language>(
      read("lang", 0, 1, static_cast<int>(language)));
  volume = read("volume", 1, kStepCount, volume);
  brightness = read("bright", 1, kStepCount, brightness);
  nvs_close(handle);
}

bool AppSetting::Save() const {
  nvs_handle_t handle;
  esp_err_t err = nvs_open(kNamespace, NVS_READWRITE, &handle);
  if (err != ESP_OK) {
    ESP_LOGE(kTag, "nvs_open failed: %s", esp_err_to_name(err));
    return false;
  }
  const auto write = [handle, &err](const char* key, uint8_t value) {
    if (err == ESP_OK) err = nvs_set_u8(handle, key, value);
  };
  write("major", major);
  write("rssi", show_rssi);
  write("voice", voice);
  write("haptic", haptic);
  write("interval", interval_sec);
  write("lang", static_cast<uint8_t>(language));
  write("volume", volume);
  write("bright", brightness);
  if (err == ESP_OK) err = nvs_commit(handle);
  nvs_close(handle);
  if (err != ESP_OK) {
    ESP_LOGE(kTag, "Save failed: %s", esp_err_to_name(err));
  }
  return err == ESP_OK;
}

}  // namespace bfox
