# Project Mercury

Project Mercury is a custom MeshCore-compatible companion experience. This repository remains based on upstream MeshCore; Mercury-specific work must preserve upstream mesh, routing, identity, and radio compatibility unless a deliberate, documented change is approved.

## Development baseline

- Repository: `GitGudNomad/MeshCore`
- Working branch: `mercury-dev`
- Hardware: 2 × Heltec WiFi LoRa 32 V3.4
- MCU: ESP32-S3
- LoRa radio: SX1262
- Intended region: UK/EU 868 MHz
- Initial firmware role: Companion Radio
- Initial phone platform: Android
- Initial connection: Bluetooth Low Energy (BLE)

The hardware target is the existing `variants/heltec_v3` definition. Do not create a duplicate board variant unless a verified hardware difference requires it.

## First firmware target

PlatformIO environment:

`Heltec_v3_companion_radio_ble`

This environment extends the Heltec V3 board configuration and includes the Companion Radio example, BLE-related support, display support, and the existing MeshCore protocol implementation.

The USB Companion environment, `Heltec_v3_companion_radio_usb`, is retained as a secondary diagnostic/build target.

## Product direction

Mercury is intended to provide a cleaner, purpose-built interface for personal MeshCore use, with planned areas including:

- A branded dashboard and device status
- Messaging and contact workflows
- Network and node visibility
- Location sharing where supported and deliberately enabled
- SOS/emergency messaging with explicit recipient configuration
- Diagnostics and connection status
- Custom notifications and quality-of-life improvements

These are product goals, not claims that the features are implemented.

## Engineering rules

1. Keep upstream MeshCore functionality intact; isolate Mercury additions in clearly named modules where practical.
2. Prefer small, reviewable commits on `mercury-dev`.
3. Do not modify upstream branches or the user's default branch.
4. Build and inspect firmware before any device is flashed.
5. Do not transmit until the regional frequency, bandwidth, spreading factor, power, and duty-cycle configuration has been checked for the intended UK operating conditions.
6. Do not put private keys, passwords, Wi-Fi credentials, or personal location data in source control.
7. Keep BLE pairing and device identity/security decisions explicit; do not ship a fixed pairing PIN as a production security measure.

## Milestones

### 0 — Baseline and build
- Confirm the Heltec V3 target and Companion BLE environment.
- Set up the Windows development environment with VS Code and PlatformIO.
- Build the unmodified Companion BLE firmware.
- Record the build result and artifact location.

### 1 — Safe device trial
- Flash one board only after the build and target have been verified.
- Confirm boot, display, BLE discovery, pairing, and basic Companion connectivity.
- Keep the second board untouched as a fallback.

### 2 — Mercury firmware foundation
- Add a small Mercury identity/version layer.
- Add structured diagnostics without changing MeshCore packet behavior.
- Define extension points for SOS and notification workflows.

### 3 — Android companion experience
- Establish the BLE connection and protocol compatibility.
- Implement the Mercury-branded Android interface.
- Add features incrementally, testing against the known-good firmware baseline.

## Current status

- [x] User fork and `mercury-dev` branch established
- [x] Existing Heltec V3 target located
- [x] Existing Companion BLE and USB environments located
- [ ] Local development environment configured
- [ ] Baseline Companion BLE build verified
- [ ] First-board bench test completed
- [ ] Mercury-specific code started
