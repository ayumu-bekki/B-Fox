#ifndef BFOX_STOPWATCH_MAIN_BEACON_SCANNER_H_
#define BFOX_STOPWATCH_MAIN_BEACON_SCANNER_H_
// B-Fox Receiver for M5Stack StopWatch
// (C)2025 bekki.jp

#include <cstdint>
#include <mutex>
#include <vector>

#include "beacon_tracker.h"

struct ble_gap_event;

namespace bfox {

/// Continuously scans for B-Fox iBeacons with NimBLE. Single instance only.
class BeaconScanner final {
 public:
  /// Starts the Bluetooth host. nvs_flash_init() must be done beforehand.
  bool Start(uint16_t major);

  /// Changes the target group immediately, without restarting the scan.
  void SetMajor(uint16_t major);

  bool IsScanning() const;
  std::vector<Beacon> Snapshot();

  /// Handles one received beacon (also used for simulated beacons).
  void OnBeacon(uint16_t major, uint16_t minor, int rssi);

 private:
  static void StartDiscovery();
  static int OnGapEvent(ble_gap_event* event, void* arg);

  mutable std::mutex mutex_;
  BeaconTracker tracker_;
  uint16_t major_ = 0;
};

}  // namespace bfox

#endif  // BFOX_STOPWATCH_MAIN_BEACON_SCANNER_H_
