// B-Fox Receiver for M5Stack StopWatch
// (C)2025 bekki.jp

#include "debug_console.h"

#include <sdkconfig.h>

#if CONFIG_BFOX_DEBUG_CONSOLE

#include <driver/usb_serial_jtag.h>
#include <driver/usb_serial_jtag_vfs.h>
#include <esp_heap_caps.h>
#include <freertos/FreeRTOS.h>

#include <algorithm>
#include <cstdio>

namespace bfox::debug_console {
namespace {

int frame_count = 0;
int64_t frame_total_ms = 0;
int64_t frame_max_ms = 0;

}  // namespace

void Begin() {
  usb_serial_jtag_driver_config_t config = {.tx_buffer_size = 4096,
                                            .rx_buffer_size = 256};
  usb_serial_jtag_driver_install(&config);
  usb_serial_jtag_vfs_use_driver();
}

char Poll() {
  char key = 0;
  return usb_serial_jtag_read_bytes(&key, 1, 0) == 1 ? key : 0;
}

void RecordFrame(int64_t elapsed_ms) {
  frame_total_ms += elapsed_ms;
  frame_max_ms = std::max(frame_max_ms, elapsed_ms);
  if (++frame_count == 150) {
    std::printf("frame avg:%lldms max:%lldms heap:%u psram:%u\n",
                frame_total_ms / frame_count, frame_max_ms,
                static_cast<unsigned>(
                    heap_caps_get_free_size(MALLOC_CAP_INTERNAL)),
                static_cast<unsigned>(
                    heap_caps_get_free_size(MALLOC_CAP_SPIRAM)));
    frame_count = 0;
    frame_total_ms = frame_max_ms = 0;
  }
}

void SendScreenshot(const M5Canvas& canvas) {
  const auto* data = static_cast<const uint8_t*>(canvas.getBuffer());
  size_t left = canvas.bufferLength();
  std::printf("\nSCREENSHOT %d %d %u\n", static_cast<int>(canvas.width()),
              static_cast<int>(canvas.height()), static_cast<unsigned>(left));
  std::fflush(stdout);
  while (left > 0) {
    const int sent = usb_serial_jtag_write_bytes(
        data, std::min<size_t>(left, 1024), pdMS_TO_TICKS(500));
    if (sent <= 0) return;  // host is gone
    data += sent;
    left -= sent;
  }
}

}  // namespace bfox::debug_console

#else

namespace bfox::debug_console {

void Begin() {}
char Poll() { return 0; }
void RecordFrame(int64_t) {}
void SendScreenshot(const M5Canvas&) {}

}  // namespace bfox::debug_console

#endif
