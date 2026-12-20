# Project Mercury — Heltec Firmware hardware acceptance checklist

This checklist is required before treating the Mercury BLE firmware as field-ready. Passing a compiler build is not a substitute for testing on the actual Heltec V3 hardware.

## Build source traceability

- The firmware artifact must be matched to the exact GitHub Actions workflow run, branch and source commit shown in the artifact's workflow metadata.
- The package must contain both `firmware.bin` and `firmware-merged.bin`, plus `SHA256SUMS.txt`. Verify the archive digest and the internal manifest before flashing.
- Do not mix files from the normal firmware package and the RX-only bench package.

## Before flashing

- [ ] Confirm the exact board model/revision and flash size match the Heltec WiFi LoRa 32 V3 target (ESP32-S3FN8, SX1262, 8 MB flash).
- [ ] Keep the second Heltec device untouched as a known-good fallback.
- [ ] Save the current firmware image and note the current MeshCore settings.
- [ ] Confirm the merged firmware image and SHA-256 manifest came from the same successful CI run and commit.
- [ ] Connect the correct LoRa antenna before powering the board.
- [ ] Do not enable Secure Boot, flash encryption or burn eFuses during this test.
- [ ] Do not initiate LoRa transmission until the region, frequency, bandwidth, spreading factor, power, antenna gain and duty-cycle/channel-access configuration has been checked for the intended operating location.

## Radio behaviour — distinguish the two targets

- **Normal Mercury BLE firmware** (`Heltec_v3_companion_radio_ble_mercury`): inherits `ENABLE_ADVERT_ON_BOOT=1`; treat startup as potentially radio-active because it may send a MeshCore advert. It is not the image for the first BLE-only bench test.
- **RX-only bench firmware** (`Heltec_v3_companion_radio_ble_mercury_bench_rx_only`): compiled with `MERCURY_BENCH_RX_ONLY=1`. The guard in `Dispatcher::checkSend()` prevents the current MeshCore Dispatcher from dequeuing or transmitting queued MeshCore packets (including boot adverts, ACKs, replies and forwarded traffic). LoRa receive remains enabled.
- The RX-only bench image is intended for initial BLE/UI and receive-side bench checks. It is not a normal mesh node and must not be used to assess normal mesh transmission or routing.
- The interlock blocks the current MeshCore Dispatcher transmit path; it is not a hardware-level RF disable or a guarantee against every possible future or separately added transmit path. Do not treat it as regulatory approval or as proof that the radio is physically incapable of transmitting.
- The current PlatformIO base configuration sets `LORA_FREQ=869.618`, `LORA_BW=62.5`, `LORA_SF=8` and `LORA_TX_POWER=22`. These are firmware defaults, not a regulatory approval or confirmation that the complete RF configuration is compliant.
- For the first Android/BLE checks, use the RX-only bench package and do not initiate LoRa messaging.

## First boot

- [ ] Flash only the test device.
- [ ] Confirm the board boots without a reset loop.
- [ ] Confirm the existing Project Mercury boot animation completes.
- [ ] Confirm the OLED displays the fresh six-digit BLE pairing PIN.
- [ ] Confirm the BLE advertising name is visible.
- [ ] Confirm no pairing PIN is emitted on the serial/debug log.
- [ ] Confirm a missing display fails closed and does not start BLE pairing.

## BLE pairing and access control

- [ ] Pair from one Android test handset using the PIN shown on the device.
- [ ] Confirm Secure Connections, MITM protection and bonding are negotiated.
- [ ] Confirm the companion GATT service and RX/TX characteristics are present.
- [ ] Confirm notifications can be enabled after pairing.
- [ ] Confirm an unpaired or unauthenticated client cannot write command frames.
- [ ] Confirm a second simultaneous BLE central is rejected and cannot inject command frames.
- [ ] Confirm a failed authentication closes the connection and discards queued frames.
- [ ] Confirm disconnect revokes the active Mercury session.
- [ ] Confirm a rapid disconnect/reconnect revokes the old session and starts a new one.
- [ ] Confirm the session expires after its absolute 15-minute lifetime and is not renewed by traffic.
- [ ] Confirm the legacy device-info response retains its packet layout but returns zero in the BLE PIN field.
- [ ] Confirm private-key import/export, Wi-Fi and BLE debug logging are absent from the Mercury build.
- [ ] Confirm administrator-only commands are rejected for a PAIRED session.

## MeshCore compatibility

- [ ] Complete the read-only Companion Protocol handshake.
- [ ] Read self information, device information, battery/storage, channels and contacts.
- [ ] Confirm the app does not display or log channel secrets. Standard CMD_GET_CHANNEL still sends the 16-byte channel secret to the authenticated PAIRED client over the encrypted BLE link; the paired phone must be treated as trusted with those channel keys.
- [ ] Confirm private identity key export remains disabled in the firmware.
- [ ] On the RX-only bench image, verify receive-side behaviour only; do not expect normal MeshCore transmission or routing.
- [ ] Test normal MeshCore routing only later, with the normal firmware, after RF configuration and local regulatory requirements have been reviewed.
- [ ] Confirm the second Heltec device remains untouched as the fallback.

## Release decision

Do not mark the firmware production-ready until every applicable item above has been tested and recorded. Any failed item must be fixed and retested. This checklist does not claim that flash-resident MeshCore identity private keys are encrypted; hardware-backed key-at-rest protection is a separate, later provisioning milestone.
