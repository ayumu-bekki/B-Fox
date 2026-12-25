#ifndef BFOX_STOPWATCH_MAIN_UI_H_
#define BFOX_STOPWATCH_MAIN_UI_H_
// B-Fox Receiver for M5Stack StopWatch
// (C)2025 bekki.jp

#include <M5Unified.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

#include <cstdint>
#include <map>
#include <vector>

#include "app_setting.h"
#include "beacon_tracker.h"

namespace bfox {

enum class Page : int { kRadar, kList, kSetting, kCount };

enum class SettingItem : int {
  kMajor,
  kShowRssi,
  kVoice,
  kHaptic,
  kInterval,
  kVolume,
  kBrightness,
  kLanguage,
  kVersion,
  kCount
};

struct UiState {
  Page page = Page::kRadar;
  SettingItem item = SettingItem::kMajor;
  int list_scroll = 0;  // px
  bool scanning = false;
  int battery = -1;  // percent, negative when unknown
  bool charging = false;
};

/// Draws the whole screen into an off-screen canvas. While the next frame is
/// drawn, a task on the other core transfers the finished one to the display.
class Ui final {
 public:
  static constexpr int kSize = 466;
  static constexpr int kCenter = kSize / 2;

  bool Begin();
  void Draw(const UiState& state, const AppSetting& setting,
            const std::vector<Beacon>& beacons, int64_t now_ms);

  /// Other access to the display must not overlap with a transfer.
  void SetBrightness(uint8_t brightness);

  static int MaxListScroll(int beacon_count);
  const M5Canvas& canvas() const { return canvas_; }

 private:
  void DrawRadar(const UiState& state, const AppSetting& setting,
                 const std::vector<Beacon>& beacons, int64_t now_ms);
  void DrawList(const UiState& state, const AppSetting& setting,
                const std::vector<Beacon>& beacons);
  void DrawSetting(const UiState& state, const AppSetting& setting);
  void DrawStatus(const UiState& state, const AppSetting& setting);
  bool BuildGauge();
  /// level: 0.0-1.0, the rest of the gauge stays dark.
  void DrawGauge(float level, uint32_t color);
  void DrawBattery(int percent, bool charging, int y);
  void DrawPageDots(Page page);
  void DrawScanningDots(int y, int64_t now_ms);
  /// level: 0.0-1.0 (brightness), size: radius in px
  void DrawBeacon(const Beacon& beacon, float level, float size, float x,
                  float y, bool show_rssi, int64_t now_ms);
  void Text(const char* text, int x, int y, const lgfx::IFont* font,
            uint32_t color);
  /// Draws a number centered at (x, y). Any height gives smooth edges.
  void Number(int value, float x, float y, float height, uint32_t color);
  static float NumberWidth(int value, float height);
  /// alpha: 0-255
  void Blend(int x, int y, uint32_t color, int alpha);
  void SelectBuffer(int index);
  void TransferTask();
  void Transfer(const uint8_t* source);

  M5Canvas canvas_{&M5.Display};
  struct GaugePixel {
    uint16_t x, y;
    uint16_t position;  // along the gauge, 0-65535
    uint16_t alpha;     // 0-255
  };
  GaugePixel* gauge_ = nullptr;  // in PSRAM
  size_t gauge_count_ = 0;

  void* buffers_[2] = {};  // in PSRAM
  int drawing_ = 0;        // buffer used by canvas_
  const uint8_t* finished_ = nullptr;
  SemaphoreHandle_t start_ = nullptr;  // a finished frame is waiting
  SemaphoreHandle_t idle_ = nullptr;   // no transfer is running

  uint8_t* bands_[2] = {};  // DMA capable internal RAM
  std::map<uint16_t, float> shown_level_;  // animated 0.0-1.0, by minor
  int64_t last_draw_ms_ = 0;
};

}  // namespace bfox

#endif  // BFOX_STOPWATCH_MAIN_UI_H_
