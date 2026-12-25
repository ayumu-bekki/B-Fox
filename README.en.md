[日本語版ドキュメントはこちら](./README.md)

# B-Fox
![B-Fox logo](./docs/logo.svg)

# B-Fox Beacon Control Panel
https://ayumu-bekki.github.io/B-Fox/bfox_beacon/web_client/

## Overview
B-Fox is an open-source project that recreates and realizes the fun of Fox Hunting using Bluetooth Low Energy (BLE).
The goal is to lower the barriers to entry and participation, making it easy to realize the core enjoyment of radio direction finding: "finding hidden locations by radio signal strength."

When starting this project, we felt that existing Fox Hunting and ARDF had the following challenges that made it not easily accessible:
- High cost of transmitters and receivers
- Requires a license for operating beacons
- Cannot be used commercially as it uses amateur radio bands
- ARDF has strict rules due to its competitive nature

Therefore, we are realizing an easily accessible radio direction finding activity using BLE, which anyone can use without a license.

## About Operations
We have created operation documentation (draft) with relaxed rules based on Park ARDF, assuming that this is basically recreation with potential development into ARDF competitions.
[B-Fox Operations & Rules Draft](./operation/OPERATION.md)

## About Transmitters and Receivers
Please refer to the [Transmitter/Receiver Device Documentation](./docs/README.md).
This project includes a complete set of programs and data that can be fabricated with PCB manufacturing and 3D printing.

Since the protocol uses iBeacon (BLE), you can play by installing apps like LightBlue (https://punchthrough.com/lightblue/).

A dedicated receiver app for iOS is also available.
![B-Fox Receiver for iOS](./docs/ios_app.png)

### Receiver for M5Stack StopWatch
An off-the-shelf [M5Stack StopWatch](https://docs.m5stack.com/en/core/StopWatch) becomes a receiver just by flashing the program. No PCB or case is needed.

![B-Fox Receiver for M5Stack StopWatch](./docs/stopwatch_app.png)

- **Radar**: shows the strongest beacon in the center. Circle size and the outer gauge show signal strength
- **List**: shows detected beacons, strongest first
- **Settings**: change the Major ID (0–9), display and guidance options on the device itself
- **Voice and haptic guidance**: periodically announces the beacon number and signal strength by speech and vibration (Japanese / English)

See the [M5Stack StopWatch documentation](./BFoxM5StackStopwatch/README.en.md) for controls and flashing instructions.

Note: The device has no camera, so the QR code configuration below is not supported. The UUID is fixed to the B-Fox default.

### Beacon Configuration via QR Code
The iOS receiver app supports scanning QR codes to configure beacon targets (UUID + Major ID).

**QR Code Format:**
```
BFOX:<UUID>:<MajorID>
```

| Element | Description | Constraints |
|---------|-------------|-------------|
| `BFOX` | Fixed prefix (case-insensitive) | Required |
| `UUID` | iBeacon UUID | Standard UUID format |
| `MajorID` | iBeacon Major ID | Integer 0–65535 |

**Example:**
```
BFOX:C65B2C5D-9E53-46EC-8B8E-54D9E2F21188:100
```

### Comparison

|                           | ARDF                                                                   | B-Fox              |
| ------------------------- | ---------------------------------------------------------------------- | ------------------ |
| Receiver                  | Dedicated or AM receiver required                                      | Smartphones work   |
| Qualification             | Third-class amateur radio operator or higher required for beacon setup | Not required       |
| Radio Station License     | Required                                                               | Not required       |
| Detection Method          | Sound, S-meter                                                         | dBm value          |
| Competitiveness           | Established as a competition with world championships                  | Recreation         |
| DIY Receiver Antenna      | Possible                                                               | Generally not      |
| Frequency Used            | 3.5MHz / 144MHz                                                        | 2.4GHz             |
| Antenna Output Power      | 3.5MHz(3-5W) / 144MHz(0.25-1.5W) approx.                               | 0.06-8mW           |
| Activity Range            | Several kilometers                                                     | Several hundred m  |

## Repository Contents
Contains transmitter/receiver programs, mechanical design, and operation methods.

- bfox_receiver
  - Receiver program suite
- bfox_beacon
  - Transmitter program suite
- BFoxReceiverForIOS
  - iOS receiver app
- BFoxM5StackStopwatch
  - Receiver program for M5Stack StopWatch
- docs
  - Technical documentation, PCB, Case (for 3D printer)
- operation
  - Operation guidelines and documentation

## License

This project is licensed under the **CERN-OHL-P v2** (CERN Open Hardware Licence Version 2 - Permissive). For more details, please see the [LICENSE](./LICENSE) file.

Copyright (c) 2025 Ayumu Bekki

