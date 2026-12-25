# B-Fox Receiver for M5Stack StopWatch

[日本語](README.md)

A B-Fox receiver for the [M5Stack StopWatch](https://docs.m5stack.com/en/core/StopWatch) (ESP32-S3, round AMOLED). It follows the [iOS app](../BFoxReceiverForIOS/README.en.md), with a UI designed for this device.

## Screens

| Screen | Content |
|---|---|
| Radar | The strongest beacon in the center. Circle size, brightness and the outer gauge show signal strength |
| List | Detected beacons, strongest first (drag to scroll) |
| Settings | Major (0-9), show RSSI, voice guidance, haptic feedback, interval, volume, brightness, language, version |

The battery level is shown at the top, with a lightning bolt while charging and in red at 15% or less.

The small circles are placed by rank only. **They do not show direction.**

## Controls

| Control | Action |
|---|---|
| Swipe left / right | Change screen (radar → list → settings) |
| Swipe up / down | List: scroll / Settings: change item |
| Tap (settings) | Left/right of the center: change value, above/below it: change item |
| C2 button (yellow) | Switch between radar and list. Returns to the radar from the settings |

The C1 button (blue) is not used.

Settings are saved automatically. A new Major takes effect without a restart.

## Guidance

- **Voice**: reads the beacon number and one of five signal levels. A sound plays when there is no beacon. Without voice clips, it beeps the beacon number instead (higher pitch = stronger).
- **Haptic**: vibrates the beacon number of times (up to 10), stronger for stronger signals.

## Power saving

- Dims after 60 seconds without input.
- With guidance on, the screen turns off after 3 minutes without input (touch it or press C2 to wake it).
- Powers off after 10 minutes with no input and no beacon, unless powered by USB.

## Differences from the iOS app

- The Proximity UUID is fixed to the B-Fox default. There is no QR code scanning, as the device has no camera.
- RSSI is smoothed with a 0.7 second time constant.

## Build and flash

Checked with ESP-IDF v6.0. Flashing overwrites the factory firmware.

```sh
idf.py build
idf.py -p PORT flash
```

If flashing fails, keep USB connected and hold the power button until the green LED blinks to enter download mode.

### Voice clips

Generates 30 Japanese and English clips in `main/audio/` with Gemini TTS.

```sh
export GEMINI_API_KEY=...
python3 tools/gen_voice.py
idf.py reconfigure build
```

Use e.g. `--only ja_1` to regenerate a single clip.

### Screen fonts

Text uses [BIZ UDPGothic](https://github.com/google/fonts/tree/main/ofl/bizudpgothic) (SIL OFL 1.1, `main/font/OFL.txt`). Only the needed characters are embedded, so run this again after adding new characters to the strings in `main/ui.cc` (requires Pillow).

```sh
python3 tools/gen_font.py FONT_DIR   # folder with BIZUDPGothic-Regular.ttf and -Bold.ttf
```

### Tests

```sh
test/run.sh        # host unit tests
```

Enable **B-Fox Receiver → Enable debug console** in `idf.py menuconfig` to show simulated beacons and take screenshots with `tools/debug_console.py`.
