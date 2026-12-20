# Project Mercury Security Core — Architecture and Implementation Plan

Status: design baseline; no device firmware has been changed or flashed by this document.
Target: Heltec WiFi LoRa 32 V3.4 (ESP32-S3 + SX1262), MeshCore Companion BLE.
Working branch: `feature/mercury-security-core`

## 1. Goals

- Preserve MeshCore packet routing, radio operation, standard adverts, and compatibility with ordinary MeshCore nodes.
- Add a firmware-enforced security boundary for Mercury-specific functions.
- Treat the mobile application as an untrusted client: the firmware independently authenticates privileged requests.
- Keep the security implementation modular and compile-time selectable.
- Do not change upstream MeshCore behaviour for devices/builds that do not enable Mercury security.

## 2. Security boundaries

### A. Local device control (BLE/USB)

A phone connection is not proof of authorisation. Mercury-capable firmware will use a challenge-response session before accepting privileged Mercury commands. The device will:
- issue a fresh unpredictable challenge;
- authenticate the paired client using a vetted cryptographic protocol;
- derive fresh session keys;
- authenticate each protected command and bind it to the session, command type, and sequence number;
- reject invalid MACs, stale sequence numbers, expired sessions, and unknown command identifiers.

The first implementation must be additive. Existing MeshCore companion commands and normal third-party client access must not silently change. Mercury-only operations are gated first; a later explicit secure-only policy can require authenticated sessions for broader device administration.

### B. Mercury data over LoRa

Mercury application payloads should be carried as opaque, authenticated ciphertext using MeshCore's custom raw payload facility (`PAYLOAD_TYPE_RAW_CUSTOM`) after confirming the current packet-size and routing constraints. Intermediate MeshCore nodes should only need to route the packet; they do not need Mercury keys.

Ordinary MeshCore packet types remain unchanged. Ordinary MeshCore nodes will route the packet but will not understand or display Mercury-specific content.

### C. Device and firmware integrity

ESP32-S3 hardware capabilities can support a later production-hardening stage:
- Secure Boot V2, after a tested signing and recovery process exists;
- flash encryption, after key provisioning and recovery procedures are proven;
- production key storage and debug/logging lockdown.

These are separate from LoRa payload encryption. Do not burn eFuses or enable irreversible security settings during development.

## 3. Cryptographic design rules

- Do not invent cryptographic algorithms, combine primitives manually, or use a static BLE PIN as the security protocol.
- Use vetted ESP32/ESP-IDF mbedTLS primitives available in the selected PlatformIO framework; confirm exact API and algorithm support before implementation.
- Use authenticated encryption (AEAD) for message confidentiality and integrity.
- Use fresh random challenges and session keys; use unique nonces per key.
- Include protocol version, sender/device identity, message type, and sequence number in authenticated data.
- Implement replay protection with bounded counters/windows and safe persistence behaviour across reboot.
- A device identifier (including the ESP32 MAC address) is public identity metadata, never a secret.
- Never log private keys, session keys, plaintext sensitive payloads, or authentication material.
- Key import/export must be disabled in the Mercury production build unless a reviewed recovery workflow explicitly requires it.

## 4. Staged implementation

### Stage 0 — Baseline and audit (current)
1. Pin the exact upstream base and the existing Mercury animation branch.
2. Identify the Companion BLE command parser, connection lifecycle, key import/export handlers, packet creation path, and current crypto APIs.
3. Record a clean PlatformIO build result for the exact Heltec Companion BLE environment.
4. Do not flash either working radio.

### Stage 1 — Firmware security framework
1. Add isolated `src/helpers/mercury_security/` interfaces.
2. Add a compile-time feature flag that is off for all standard MeshCore builds.
3. Add deterministic native tests for framing, sequence validation, session state transitions, and rejection paths.
4. Add a Mercury-specific command gate without changing standard packet routing.

### Stage 2 — Authenticated pairing and commands
1. Implement challenge-response pairing with vetted cryptographic primitives.
2. Derive session keys and authenticate protected commands.
3. Add timeout, disconnect cleanup, replay protection, and credential revocation.
4. Integrate only with Mercury-specific privileged commands initially.

### Stage 3 — Mercury encrypted LoRa payloads
1. Define a versioned, bounded payload envelope.
2. Encrypt/authenticate end-to-end before passing it to MeshCore's raw custom packet path.
3. Add interoperability tests showing ordinary MeshCore nodes can forward the packet unchanged.
4. Test MTU, fragmentation, routing, loss, and replay behaviour.

### Stage 4 — Production hardening
1. Remove private-key import/export from the production Mercury build.
2. Establish signed firmware release and recovery procedures.
3. Validate Secure Boot and flash encryption on spare hardware.
4. Only then consider irreversible eFuse configuration.

## 5. Compatibility and safety constraints

- No changes to standard MeshCore packet formats or routing semantics.
- No global security changes to standard MeshCore builds.
- Mercury-specific functionality is explicitly versioned and capability-negotiated.
- Unknown Mercury command versions fail closed; ordinary MeshCore traffic continues normally.
- Never make the two currently working Heltec devices experimental test targets until a known-good recovery image and build are available.

## 6. Immediate audit findings

- The Heltec V3 variant is based on `esp32-s3-devkitc-1` and the SX1262 radio.
- The initial Mercury security target is BLE-only: it explicitly undefines the inherited Wi-Fi interface, and a compile-time check rejects accidental re-enabling. This avoids leaving an alternate network interface outside the first security boundary.
- The ESP32 BLE transport is implemented in `src/helpers/esp32/SerialBLEInterface.*`. It configures encrypted/MITM BLE security and a passkey, but the BLE link-security callback is not a substitute for application command authorization. The RX callback copies received frames into a queue; it does not authenticate Mercury command semantics.
- Companion command dispatch occurs in `examples/companion_radio/MyMesh.cpp` (`MyMesh::checkSerialInterface()` -> `handleCmdFrame()`). This is the correct enforcement boundary for firmware-side command authorization because commands arriving over the serial abstraction are handled here, independent of the phone UI.
- `CMD_EXPORT_PRIVATE_KEY` and `CMD_IMPORT_PRIVATE_KEY` are explicitly guarded by `ENABLE_PRIVATE_KEY_EXPORT` and `ENABLE_PRIVATE_KEY_IMPORT`; when the macros are disabled the firmware returns `RESP_CODE_DISABLED`. The shared `arduino_base` flags currently enable both, so the Mercury-specific environment must override them and verify the preprocessor configuration.
- `CMD_FACTORY_RESET`, radio configuration, key import/export, and other administration commands need an explicit privilege classification before the command gate is integrated. Do not blanket-block normal read-only MeshCore companion commands in the first compatibility-preserving increment.
- The shared Arduino build flags currently include `ENABLE_PRIVATE_KEY_IMPORT` and `ENABLE_PRIVATE_KEY_EXPORT` with a comment warning that they should be disabled for more secure firmware. The Mercury-specific build must explicitly disable these capabilities and verify the resulting preprocessor configuration.
- MeshCore defines `PAYLOAD_TYPE_RAW_CUSTOM` for application-specific custom payloads. Its practical payload budget and forwarding behaviour must be confirmed before designing the Mercury envelope.
- The existing `feature/mercury-heltec-boot-animation` branch contains the boot animation work. This security branch is based on it and keeps those changes isolated from the upstream/default branch.

## 7. Definition of done for Stage 0

- Exact build environment and board variant identified.
- BLE command parser and private-key import/export paths mapped.
- Current packet-size limits and raw-custom forwarding behaviour verified.
- Clean build recorded before security code is introduced.
- No device flashed and no irreversible hardware security settings changed.


## 8. Initial code increment (session core)

Added `src/helpers/mercury_security/MercurySecurityCore.*`:
- bounded, wrap-safe session expiry (15-minute absolute maximum per authenticated BLE connection);
- access levels for paired and administrator sessions;
- strict, wrap-safe per-session sequence monotonicity;
- explicit session clear/revocation.

The class does not implement cryptographic authentication by itself. Its `establishAuthenticatedSession()` entry point is currently reached only after the ESP32 BLE stack reports successful encrypted MITM authentication. The session is then enforced in the existing companion command processor. Independent app-level public-key authentication is a later increment.

Twelve native tests cover empty state, invalid session parameters, expiry, access levels, duplicate/out-of-order commands, sequence rollover, revocation, millis() rollover and the unbiased six-digit BLE passkey mapper.

The Mercury-specific Heltec BLE environment:
- compiles the new component;
- undefines private-key import and export;
- disables the Wi-Fi serial interface and excludes its implementation files for this initial BLE-only security target;
- disables BLE passkey debug logging;
- has compile-time guards against accidentally re-enabling these exposures.

## 9. Verification and release gate

A Mercury firmware package is considered CI-verified only when the workflows associated with the **same source commit** all complete successfully:

- Native PlatformIO tests pass.
- The dedicated `Heltec_v3_companion_radio_ble_mercury` firmware compiles.
- ESP32 flash-image merging succeeds.
- The workflow confirms that both `firmware.bin` and `firmware-merged.bin` exist and are non-empty.
- SHA-256 checksums are generated and verified with `sha256sum -c`.
- The firmware package is uploaded with this architecture document, boot-animation notes and the Heltec V3 hardware acceptance checklist.

The workflow run, commit SHA and artifact metadata in GitHub Actions identify the exact tested revision. Do not use an artifact from a different commit or a failed/incomplete run.

CI success verifies compilation, image merging and package integrity. It does **not** prove successful physical-device operation, BLE pairing interoperability, display behaviour, radio operation or field reliability. Those require the hardware acceptance checklist on one test board. No firmware has been flashed to hardware, and no irreversible eFuse settings have been enabled.

## 10. BLE session enforcement

The Mercury Companion BLE command path now has an explicit firmware session boundary:
- `SerialBLEInterface::deviceConnected` becomes true only after the ESP32 BLE security authentication callback reports success.
- The GATT RX characteristic requires encrypted MITM access (`ESP_GATT_PERM_WRITE_ENC_MITM`).
- The Mercury build is BLE-only; Wi-Fi is compiled out, so the generic multi-interface serial manager cannot provide an unauthenticated alternate command path.
- `MyMesh::checkSerialInterface()` creates one PAIRED session after BLE authentication. The session has a 15-minute absolute lifetime and is not silently renewed by the main loop; expiry blocks further commands until the BLE connection is disconnected and authenticated again.
- BLE connection-generation changes are forwarded through `MultiSerialInterface`; a rapid disconnect/reconnect therefore revokes the old session even if the main loop does not observe the brief disconnected state. The BLE transport rejects a second simultaneous central and only queues writes from the authenticated connection ID.
- `MyMesh::handleCmdFrame()` rejects all app command frames without that active session.
- For MeshCore protocol compatibility, `CMD_GET_CHANNEL` returns the channel name and its 16-byte channel secret to an authenticated PAIRED client. This is protected by the encrypted, MITM-authenticated BLE link; pairing therefore grants the phone access to those channel keys. The firmware does not silently redact this field and break the standard channel-read response.
- Reboot, device BLE PIN changes, factory reset and remote CLI execution are disabled until a separate administrator authorisation flow exists.
- BLE debug logging is disabled and guarded at compile time so the pairing passkey is not written to the debug log.

This is transport-authenticated access control, not yet independent app-level public-key authentication. The session's sequence/replay API is implemented and tested, but the legacy MeshCore command frame format has no per-command authenticated sequence envelope; that protocol extension is a later increment. Standard MeshCore LoRa routing remains unchanged.

## 11. Verified limitations before cryptographic identity work

The following limitations are explicit and must not be described as completed security features:

- The existing MeshCore LocalIdentity private key is written by IdentityStore into the ESP32 filesystem as ordinary key bytes. The current Mercury build does not enable filesystem encryption or ESP32 flash encryption. Disabling the companion key-export command prevents that protocol route; it does **not** encrypt the key at rest or protect it from someone with physical flash access.
- BLE Secure Connections with MITM and bonding protects the BLE link and allows the operating system to retain a bonded peer. This is not yet a Mercury application-level client identity, a reviewed trusted-device allowlist, or a signed challenge-response protocol.
- MercurySecurityCore provides session state and sequence-number logic, but the legacy MeshCore companion frame format does not carry an authenticated sequence/MAC envelope. Its replay API is not yet applied to each command.
- The current 15-minute session is an absolute limit for a single authenticated BLE connection. It is not silently renewed by the firmware loop; after expiry, commands remain blocked until the BLE link is disconnected and authenticated again.
- Secure Boot, flash encryption, key-block provisioning and irreversible eFuse settings remain disabled.

Before implementing a dedicated Mercury device identity, define a separate key purpose and lifecycle rather than reusing the MeshCore network identity as an authentication key. The app and firmware must share a versioned handshake, canonical message encoding, signature verification, freshness/replay rules, revocation behaviour and failure recovery. Build and test both sides together before enabling privileged commands.

## 12. BLE passkey entropy

For the Mercury Heltec V3 target, both a newly-created MeshCore network identity seed and the six-digit BLE pairing passkey are generated from ESP32-S3 hardware RNG output. The temporary ESP-IDF bootloader entropy source is enabled before identity loading/creation and remains enabled until the passkey has been drawn; it is disabled once, immediately before BLE startup and sensor initialisation. A rejection-sampling mapper avoids modulo bias when mapping a 32-bit random word into the six-digit range. Native tests cover the mapping boundaries and rejected tail values.

The passkey is freshly generated on every boot and shown by the existing Heltec display/UI; the Mercury build does not reuse a saved legacy BLE PIN or fall back to the inherited static PIN. If the display cannot initialise, startup halts before BLE pairing is enabled. This change does not replace BLE Secure Connections, MITM pairing or bonding; it strengthens the random source used for the displayed passkey. Hardware validation must still confirm the passkey is visible and the phone can pair successfully.

## 13. Paired versus administrator command policy

A BLE-authenticated PAIRED session can use the ordinary companion read and messaging surface. Until a distinct administrator-authentication exchange is implemented and verified by both firmware and app, the firmware rejects these operations with the existing disabled-command response: reboot, factory reset, CLI execution, BLE PIN changes, advert name/location changes, device clock changes, radio frequency/parameters/transmit power/tuning changes, other device parameters, path-hash changes, channel writes, custom-variable writes, flood-scope key/default changes, auto-add configuration, raw-packet/raw-data transmission, control-data transmission and direct signing requests using the device identity.

The legacy DEVICE_QUERY response retains the four-byte PIN field for wire compatibility but sends four zero bytes in the Mercury build. The actual per-boot passkey is displayed locally and is not disclosed through this protocol response.
