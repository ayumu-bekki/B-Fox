// ESP32 B-Fox Receiver
// (C)2025 bekki.jp
// Utilities

// Include ----------------------
#include "i2c_util.h"

#include "logger.h"

namespace bfox_receiver_system {
namespace i2c_util {

i2c_master_bus_handle_t InitializeMaster(const i2c_port_num_t port,
                                         const gpio_num_t sda_pin,
                                         const gpio_num_t scl_pin) {
  i2c_master_bus_config_t config = {};
  config.i2c_port = port;
  config.sda_io_num = sda_pin;
  config.scl_io_num = scl_pin;
  config.clk_source = I2C_CLK_SRC_DEFAULT;
  config.glitch_ignore_cnt = 7;
  config.flags.enable_internal_pullup = true;

  i2c_master_bus_handle_t bus_handle = nullptr;
  const esp_err_t ret = i2c_new_master_bus(&config, &bus_handle);
  if (ret != ESP_OK) {
    ESP_LOGE(kTag, "Creating I2C master bus failed: %s", esp_err_to_name(ret));
    return nullptr;
  }
  return bus_handle;
}

}  // namespace i2c_util
}  // namespace bfox_receiver_system

// EOF
