#include "st7032.h"

#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <rom/ets_sys.h>

#include <memory>

#include "logger.h"

namespace bfox_receiver_system {

ST7032::ST7032()
    : device_handle_(nullptr),
      display_function_(),
      display_control_(),
      display_mode_(),
      num_lines_(),
      cur_line_() {}

// Initialize
void ST7032::Setup(i2c_master_bus_handle_t bus_handle, const uint8_t address,
                   const uint8_t cols, const uint8_t lines,
                   const uint8_t charsize) {
  constexpr uint32_t kI2cFreqHz = 100000;

  i2c_device_config_t device_config = {};
  device_config.dev_addr_length = I2C_ADDR_BIT_LEN_7;
  device_config.device_address = address;
  device_config.scl_speed_hz = kI2cFreqHz;

  const esp_err_t ret =
      i2c_master_bus_add_device(bus_handle, &device_config, &device_handle_);
  if (ret != ESP_OK) {
    ESP_LOGE(kTag, "Adding ST7032 I2C device failed: %s", esp_err_to_name(ret));
    device_handle_ = nullptr;
    return;
  }

  display_function_ = kLcd8bitmode | kLcd1line | kLcd5x8dots;

  if (lines > 1) {
    display_function_ |= kLcd2line;
  }
  num_lines_ = lines;
  cur_line_ = 0;

  // for some 1 line displays you can select a 10 pixel high font
  if ((charsize != 0) && (lines == 1)) {
    display_function_ |= kLcd5x10dots;
  }

  // Wait for power on
  vTaskDelay(40 / portTICK_PERIOD_MS);

  // finally, set # lines, font size, etc.
  NormalFunctionSet();

  ExtendFunctionSet();
  Command(kLcdExSetbiasosc | kLcdBias1_5 | kLcdOsc183hz);
  Command(kLcdExFollowercontrol | kLcdFollowerOn | kLcdRab2_00);
  vTaskDelay(200 / portTICK_PERIOD_MS);  // 200ms
  NormalFunctionSet();

  // turn the display on with no cursor or blinking default
  display_control_ = 0x00;
  SetDisplayControl(kLcdDisplayon | kLcdCursoroff | kLcdBlinkoff);

  Clear();

  // Initialize to default text direction (for romance languages)
  display_mode_ = 0x00;  // LCD_ENTRYLEFT | LCD_ENTRYSHIFTDECREMENT;
  SetEntryMode(kLcdEntryleft | kLcdEntryshiftdecrement);
}

void ST7032::SetContrast(uint8_t cont) {
  ExtendFunctionSet();
  Command(kLcdExContrastsetl | (cont & 0x0f));
  Command(kLcdExPowiconcontrasth | kLcdIconOn | kLcdBoostOn |
          ((cont >> 4) & 0x03));
  NormalFunctionSet();
}

void ST7032::Clear() {
  Command(kLcdClearDisplay);
  ets_delay_us(2000);
}

void ST7032::SetCursor(uint8_t col, uint8_t row) {
  const int row_offsets[] = {0x00, 0x40, 0x14, 0x54};
  if (row > num_lines_) {
    row = num_lines_ - 1;
  }
  Command(kLcdSetDDRRamAddr | (col + row_offsets[row]));
}

void ST7032::Print(const std::string &s) {
  Write(reinterpret_cast<const uint8_t *>(s.c_str()), s.length());
}

void ST7032::Print(const char str[]) {
  const size_t len = strlen(str);
  return Write(reinterpret_cast<const uint8_t *>(str), len);
}

void ST7032::Printf(const char *format, ...) {
  va_list arg;
  va_start(arg, format);
  Vprintf(format, arg);
  va_end(arg);
}

void ST7032::Vprintf(const char *format, va_list arg) {
  constexpr size_t STACK_BUF_SIZE = 64;
  char stack_buf[STACK_BUF_SIZE] = {};

  va_list copy;
  va_copy(copy, arg);
  const int len = vsnprintf(stack_buf, STACK_BUF_SIZE, format, copy);
  va_end(copy);

  if (len < 0) {
    return;
  }

  if (len < STACK_BUF_SIZE) {
    // If the stack buffer is sufficient
    Write(reinterpret_cast<uint8_t *>(stack_buf), len);
  } else {
    // If dynamic allocation is required
    auto heap_buf = std::make_unique<char[]>(len + 1);
    vsnprintf(heap_buf.get(), len + 1, format, arg);
    Write(reinterpret_cast<uint8_t *>(heap_buf.get()), len);
  }
}

void ST7032::Command(const uint8_t value) { Transmit(0x00, value); }

void ST7032::Write(const uint8_t *buffer, size_t size) {
  while (size--) {
    Write(*buffer++);
  }
}

void ST7032::Write(const uint8_t value) { Transmit(0x40, value); }

void ST7032::Transmit(const uint8_t control, const uint8_t value) {
  if (!device_handle_) {
    return;
  }

  constexpr int kTimeoutMs = 1000;
  const uint8_t data[] = {control, value};
  i2c_master_transmit(device_handle_, data, sizeof(data), kTimeoutMs);

  ets_delay_us(27);  // 26.3us
}

void ST7032::SetDisplayControl(uint8_t setBit) {
  display_control_ |= setBit;
  Command(kLcdDisplayControl | display_control_);
}

void ST7032::SetEntryMode(uint8_t setBit) {
  display_mode_ |= setBit;
  Command(kLcdEntryModeSet | display_mode_);
}

void ST7032::NormalFunctionSet() {
  Command(kLcdFunctionSet | display_function_);
}

void ST7032::ExtendFunctionSet() {
  Command(kLcdFunctionSet | display_function_ | kLcdExInstruction);
}

}  // namespace bfox_receiver_system
