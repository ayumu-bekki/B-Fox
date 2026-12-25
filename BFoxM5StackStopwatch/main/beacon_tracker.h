#ifndef BFOX_STOPWATCH_MAIN_BEACON_TRACKER_H_
#define BFOX_STOPWATCH_MAIN_BEACON_TRACKER_H_
// B-Fox Receiver for M5Stack StopWatch
// (C)2025 bekki.jp

#include <cstdint>
#include <vector>

namespace bfox {

struct Beacon {
  uint16_t minor;
  float rssi;  // smoothed, dBm
  int64_t last_seen_ms;
};

/// Smooths RSSI and expires beacons. Not thread safe, no hardware dependency.
class BeaconTracker final {
 public:
  static constexpr int64_t kTimeoutMs = 2000;      // same as the iOS app
  static constexpr float kSmoothingTimeMs = 700.0f;  // EMA time constant

  void Update(uint16_t minor, int rssi, int64_t now_ms);
  void Clear() { beacons_.clear(); }

  /// Drops expired beacons and returns the rest, strongest first.
  std::vector<Beacon> Snapshot(int64_t now_ms);

 private:
  std::vector<Beacon> beacons_;
};

}  // namespace bfox

#endif  // BFOX_STOPWATCH_MAIN_BEACON_TRACKER_H_
