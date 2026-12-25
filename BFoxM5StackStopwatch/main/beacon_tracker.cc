// B-Fox Receiver for M5Stack StopWatch
// (C)2025 bekki.jp

#include "beacon_tracker.h"

#include <algorithm>
#include <cmath>

namespace bfox {

void BeaconTracker::Update(uint16_t minor, int rssi, int64_t now_ms) {
  auto it = std::find_if(beacons_.begin(), beacons_.end(),
                         [minor](const Beacon& b) { return b.minor == minor; });
  if (it == beacons_.end()) {
    beacons_.push_back({minor, static_cast<float>(rssi), now_ms});
    return;
  }
  const int64_t elapsed = now_ms - it->last_seen_ms;
  if (elapsed > kTimeoutMs) {
    it->rssi = static_cast<float>(rssi);  // reappeared: do not blend old data
  } else {
    // Time based, so the response does not depend on the advertising interval
    const float alpha =
        1.0f - std::exp(-std::max<int64_t>(elapsed, 1) / kSmoothingTimeMs);
    it->rssi += alpha * (static_cast<float>(rssi) - it->rssi);
  }
  it->last_seen_ms = now_ms;
}

std::vector<Beacon> BeaconTracker::Snapshot(int64_t now_ms) {
  std::erase_if(beacons_, [now_ms](const Beacon& b) {
    return now_ms - b.last_seen_ms > kTimeoutMs;
  });
  std::vector<Beacon> sorted = beacons_;
  std::sort(sorted.begin(), sorted.end(), [](const Beacon& a, const Beacon& b) {
    return a.rssi != b.rssi ? a.rssi > b.rssi : a.minor < b.minor;
  });
  return sorted;
}

}  // namespace bfox
