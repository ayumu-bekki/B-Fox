// B-Fox Receiver for M5Stack StopWatch
// (C)2025 bekki.jp

#include <nvs_flash.h>

#include "app.h"

/// Entry Point
extern "C" void app_main() {
  esp_err_t err = nvs_flash_init();
  if (err == ESP_ERR_NVS_NO_FREE_PAGES ||
      err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
    ESP_ERROR_CHECK(nvs_flash_erase());
    err = nvs_flash_init();
  }
  ESP_ERROR_CHECK(err);

  static bfox::App app;
  app.Run();
}
