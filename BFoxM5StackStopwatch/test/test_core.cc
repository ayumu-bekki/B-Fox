// B-Fox Receiver for M5Stack StopWatch
// (C)2025 bekki.jp
// Host unit tests for the hardware independent parts. Run: test/run.sh

#include <cmath>
#include <cstdio>

#include "beacon_tracker.h"
#include "ibeacon.h"
#include "pulse_pattern.h"
#include "signal_level.h"

static int failures = 0;
#define CHECK(cond)                                         \
  do {                                                      \
    if (!(cond)) {                                          \
      std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); \
      ++failures;                                           \
    }                                                       \
  } while (0)

using namespace bfox;

static void TestParse() {
  uint8_t p[30] = {0x02, 0x01, 0x06, 0x1A, 0xFF, 0x4C, 0x00, 0x02, 0x15};
  std::memcpy(p + 9, kProximityUuid, 16);
  p[25] = 0x01; p[26] = 0x02; p[27] = 0x00; p[28] = 0x07; p[29] = 0xC5;
  IBeaconId id{};
  CHECK(ParseBFoxBeacon(p, 30, &id));
  CHECK(id.major == 0x0102 && id.minor == 7);
  CHECK(!ParseBFoxBeacon(p, 29, &id));
  CHECK(!ParseBFoxBeacon(nullptr, 30, &id));
  p[9] ^= 1;
  CHECK(!ParseBFoxBeacon(p, 30, &id));
}

static void TestLevel() {
  CHECK(NormalizeRssi(-100) == 0.0f && NormalizeRssi(-10) == 1.0f);
  CHECK(std::fabs(NormalizeRssi(-60) - 0.5f) < 1e-6f);
  CHECK(ToSignalLevel(-35) == SignalLevel::kVeryStrong);
  CHECK(ToSignalLevel(-50) == SignalLevel::kStrong);
  CHECK(ToSignalLevel(-60) == SignalLevel::kMedium);
  CHECK(ToSignalLevel(-75) == SignalLevel::kWeak);
  CHECK(ToSignalLevel(-85) == SignalLevel::kVeryWeak);
}

static void TestTracker() {
  BeaconTracker t;
  t.Update(1, -80, 0);
  t.Update(2, -50, 0);
  auto s = t.Snapshot(100);
  CHECK(s.size() == 2 && s[0].minor == 2 && s[1].minor == 1);

  t.Update(1, -40, 100);  // a single spike is damped
  s = t.Snapshot(100);
  CHECK(s[0].minor == 2 && s[1].rssi > -80 && s[1].rssi < -70);

  for (int ms = 200; ms <= 4000; ms += 100) t.Update(1, -40, ms);
  s = t.Snapshot(4000);  // converges, and beacon 2 has expired
  CHECK(s.size() == 1 && s[0].minor == 1 && std::fabs(s[0].rssi + 40) < 1);

  CHECK(t.Snapshot(6000).size() == 1);  // exactly at the timeout
  CHECK(t.Snapshot(6001).empty());

  t.Update(3, -90, 7000);
  t.Update(3, -40, 9500);  // reappeared after the timeout: no blending
  CHECK(t.Snapshot(9500)[0].rssi == -40);
  t.Clear();
  CHECK(t.Snapshot(9500).empty());
}

static void TestPulse() {
  PulsePattern p;
  CHECK(!p.IsActive(0));
  p.Start(3, 1000);
  int pulses = 0;
  bool prev = false;
  for (int64_t t = 1000; t < 6000; ++t) {
    const bool on = p.IsOn(t);
    if (on && !prev) ++pulses;
    prev = on;
  }
  CHECK(pulses == 3 && !p.IsActive(1000 + 3 * PulsePattern::kPeriodMs));
  p.Start(0, 0);
  CHECK(p.IsOn(0) && !p.IsActive(700));
  p.Start(500, 0);
  CHECK(!p.IsActive(7000));
  p.Start(2, 0);
  p.Stop();
  CHECK(!p.IsOn(0));
}

int main() {
  TestParse();
  TestLevel();
  TestTracker();
  TestPulse();
  std::printf(failures ? "%d failure(s)\n" : "all tests passed\n", failures);
  return failures != 0;
}
