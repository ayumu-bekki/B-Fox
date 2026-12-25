#ifndef BFOX_STOPWATCH_MAIN_DEBUG_CONSOLE_H_
#define BFOX_STOPWATCH_MAIN_DEBUG_CONSOLE_H_
// B-Fox Receiver for M5Stack StopWatch
// (C)2025 bekki.jp

#include <M5Unified.h>

#include <cstdint>

/// Development helper (CONFIG_BFOX_DEBUG_CONSOLE). Does nothing when disabled.
namespace bfox::debug_console {

void Begin();
/// Returns the next received key, or 0.
char Poll();
void RecordFrame(int64_t elapsed_ms);
void SendScreenshot(const M5Canvas& canvas);

}  // namespace bfox::debug_console

#endif  // BFOX_STOPWATCH_MAIN_DEBUG_CONSOLE_H_
