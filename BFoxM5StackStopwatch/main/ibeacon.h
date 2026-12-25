#ifndef BFOX_STOPWATCH_MAIN_IBEACON_H_
#define BFOX_STOPWATCH_MAIN_IBEACON_H_
// B-Fox Receiver for M5Stack StopWatch
// (C)2025 bekki.jp

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace bfox {

/// B-Fox Proximity UUID: C65B2C5D-9E53-46EC-8B8E-54D9E2F21188
inline constexpr uint8_t kProximityUuid[16] = {
    0xC6, 0x5B, 0x2C, 0x5D, 0x9E, 0x53, 0x46, 0xEC,
    0x8B, 0x8E, 0x54, 0xD9, 0xE2, 0xF2, 0x11, 0x88};

struct IBeaconId {
  uint16_t major;
  uint16_t minor;
};

/// Parses an advertisement. Returns true only for B-Fox iBeacon packets.
inline bool ParseBFoxBeacon(const uint8_t* data, size_t length,
                            IBeaconId* out) {
  // flags(3) + length + type + company(0x004C LE) + beacon type(0x0215)
  static constexpr uint8_t kHeader[9] = {0x02, 0x01, 0x06, 0x1A, 0xFF,
                                         0x4C, 0x00, 0x02, 0x15};
  static constexpr size_t kPacketLength = 30;
  if (data == nullptr || length != kPacketLength ||
      std::memcmp(data, kHeader, sizeof(kHeader)) != 0 ||
      std::memcmp(data + 9, kProximityUuid, sizeof(kProximityUuid)) != 0) {
    return false;
  }
  // iBeacon fields are big-endian
  out->major = static_cast<uint16_t>((data[25] << 8) | data[26]);
  out->minor = static_cast<uint16_t>((data[27] << 8) | data[28]);
  return true;
}

}  // namespace bfox

#endif  // BFOX_STOPWATCH_MAIN_IBEACON_H_
