// B-Fox Receiver for M5Stack StopWatch
// (C)2025 bekki.jp

#include "beacon_scanner.h"

#include <esp_log.h>
#include <esp_timer.h>

#include "host/ble_hs.h"
#include "ibeacon.h"
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"

namespace bfox {
namespace {

constexpr char kTag[] = "BeaconScanner";
constexpr uint16_t kScanInterval = 0x00A0;  // 160 * 0.625ms = 100ms
constexpr int kRssiUnavailable = 127;

BeaconScanner* instance = nullptr;

}  // namespace

bool BeaconScanner::Start(uint16_t major) {
  instance = this;
  major_ = major;

  const esp_err_t err = nimble_port_init();
  if (err != ESP_OK) {
    ESP_LOGE(kTag, "nimble_port_init failed: %s", esp_err_to_name(err));
    return false;
  }
  ble_hs_cfg.sync_cb = StartDiscovery;  // also called after a host reset
  ble_hs_cfg.reset_cb = [](int reason) {
    ESP_LOGW(kTag, "NimBLE host reset: %d", reason);
  };
  nimble_port_freertos_init([](void*) {
    nimble_port_run();
    nimble_port_freertos_deinit();
  });
  return true;
}

void BeaconScanner::StartDiscovery() {
  uint8_t own_addr_type;
  int rc = ble_hs_id_infer_auto(0, &own_addr_type);
  if (rc == 0) {
    ble_gap_disc_params params = {};
    params.passive = 1;
    params.filter_duplicates = 0;  // every packet is needed for RSSI
    params.itvl = kScanInterval;
    params.window = kScanInterval;  // continuous
    rc = ble_gap_disc(own_addr_type, BLE_HS_FOREVER, &params, OnGapEvent,
                      nullptr);
  }
  if (rc != 0) {
    ESP_LOGE(kTag, "Scan start failed: %d", rc);
  } else {
    ESP_LOGI(kTag, "Scan started");
  }
}

int BeaconScanner::OnGapEvent(ble_gap_event* event, void*) {
  if (event->type == BLE_GAP_EVENT_DISC_COMPLETE) {
    StartDiscovery();
    return 0;
  }
  if (event->type != BLE_GAP_EVENT_DISC) return 0;

  IBeaconId id;
  if (event->disc.rssi != kRssiUnavailable &&
      ParseBFoxBeacon(event->disc.data, event->disc.length_data, &id)) {
    instance->OnBeacon(id.major, id.minor, event->disc.rssi);
  }
  return 0;
}

void BeaconScanner::OnBeacon(uint16_t major, uint16_t minor, int rssi) {
  std::scoped_lock lock(mutex_);
  if (major == major_) {
    tracker_.Update(minor, rssi, esp_timer_get_time() / 1000);
  }
}

void BeaconScanner::SetMajor(uint16_t major) {
  std::scoped_lock lock(mutex_);
  if (major != major_) {
    major_ = major;
    tracker_.Clear();
  }
}

bool BeaconScanner::IsScanning() const { return ble_gap_disc_active() != 0; }

std::vector<Beacon> BeaconScanner::Snapshot() {
  std::scoped_lock lock(mutex_);
  return tracker_.Snapshot(esp_timer_get_time() / 1000);
}

}  // namespace bfox
