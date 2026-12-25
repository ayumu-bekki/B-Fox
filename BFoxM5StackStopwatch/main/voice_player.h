#ifndef BFOX_STOPWATCH_MAIN_VOICE_PLAYER_H_
#define BFOX_STOPWATCH_MAIN_VOICE_PLAYER_H_
// B-Fox Receiver for M5Stack StopWatch
// (C)2025 bekki.jp

#include <cstdint>
#include <deque>
#include <string>

#include "app_setting.h"
#include "signal_level.h"

namespace bfox {

/// Plays embedded 16kHz/16bit/mono clips one after another.
/// All methods must be called from the UI task.
class VoicePlayer final {
 public:
  /// volume: 1-5
  void SetVolume(int volume);

  /// Speaks e.g. "1, strong". Returns false if a clip is missing.
  bool Announce(Language language, int minor, SignalLevel level);
  void PlayNoSignal();
  void Beep(int frequency_hz, int duration_ms);

  void Stop();
  /// Feeds the next queued clip to the speaker.
  void Update();

 private:
  std::deque<std::string> queue_;
};

}  // namespace bfox

#endif  // BFOX_STOPWATCH_MAIN_VOICE_PLAYER_H_
