# Project Mercury — Mobile App Foundation

## Purpose

Build a Mercury-branded mobile companion client for MeshCore radios. Android is the first delivery target; the architecture should avoid Android-only business logic so iOS can be added later.

The mobile app is a separate product layer from the MeshCore firmware. It communicates with a Companion Radio over BLE and must not implement its own LoRa networking stack.

## Technology direction

**Proposed framework: Flutter (Dart).**

Why:
- One application codebase can target Android first and iOS later.
- Suitable for a highly customised, polished interface.
- UI, state, protocol, and BLE transport can be kept in separate layers.
- The same design system can be tested without a radio connected.

This is a proposed direction, not yet a generated or compiled app. Confirm package versions and Android/iOS support when the app repository is created.

## Repository separation

Keep the existing `GitGudNomad/MeshCore` repository focused on firmware and protocol-compatible changes.

Create a separate private repository for the app, suggested name:

`GitGudNomad/Project-Mercury-App`

Do not place the Flutter app inside the firmware repository. This avoids mixing PlatformIO firmware builds with Flutter/Gradle builds and allows each product to have independent releases.

## App architecture

Use a layered structure:

- **Presentation:** screens, reusable widgets, theme, navigation.
- **Application/state:** connection state, selected radio, contacts, conversations, channels, notifications.
- **Domain:** device, contact, message, channel, node and alert models.
- **Protocol:** MeshCore frame encoding/decoding, command queue, response matching, version capabilities.
- **Transport:** BLE scanning, GATT connection, characteristic notifications/writes, reconnect handling.
- **Storage:** secure storage for secrets and local persistence for non-secret app data.

The UI must not send raw BLE frames directly. It calls application services, which use protocol and transport layers.

## First screen and navigation

Initial navigation proposal:

1. **Dashboard** — selected radio, connection status, battery/radio summary, quick actions.
2. **Chats** — direct and channel conversations.
3. **Map** — nodes and location data when available and permission is granted.
4. **Network** — contacts, repeaters and node details.
5. **Settings** — radio connection, identity, privacy, alerts and diagnostics.

The first clickable prototype should use mock data. BLE is introduced only after the dashboard and navigation are stable.

## BLE integration baseline

The official MeshCore Companion Protocol document currently specifies:

- Service UUID: `6E400001-B5A3-F393-E0A9-E50E24DCCA9E`
- App-to-radio RX characteristic: `6E400002-B5A3-F393-E0A9-E50E24DCCA9E`
- Radio-to-app TX characteristic: `6E400003-B5A3-F393-E0A9-E50E24DCCA9E`

Connection flow:
1. Request the required Android Bluetooth permissions at runtime.
2. Scan for the MeshCore service.
3. Connect to the selected Companion device.
4. Discover the service and both characteristics.
5. Subscribe to TX notifications.
6. Start the MeshCore app session and query device information.
7. Negotiate/record supported capabilities before enabling features.
8. Fetch contacts, channels and queued messages in a controlled sequence.

Protocol reliability requirements:
- Use a single command queue initially; do not issue conflicting commands concurrently.
- Match responses to commands and implement bounded timeouts.
- Handle notifications that arrive independently of a command response.
- Support BLE MTU negotiation but correctly handle the default MTU.
- Reconnect with bounded exponential backoff.
- Persist the user's explicit device choice, not an assumed or hard-coded device address.
- Treat protocol documentation as evolving; validate frame formats against the exact firmware source used for the build.

## Security and privacy

- Never hard-code pairing PINs, channel secrets, private keys or credentials.
- Store sensitive material using platform secure storage.
- Never log private keys, channel secrets or message contents in diagnostic logs.
- Ask for location permission only when the user enables a location-dependent feature.
- Make SOS recipients and message contents explicit and user-configurable.
- Clearly distinguish public channels, hashtag-derived channels and private channels. A hashtag channel name is not a private secret.
- Provide a confirmation step before sending an SOS or other high-impact broadcast.
- Do not claim BLE pairing alone provides end-to-end protection for app data.

## Visual direction

Use the established Project Mercury identity:
- Mercury winged hat in front of a globe as the app mark.
- Dark appearance as the initial theme.
- Minimal, high-contrast interface with clear status hierarchy.
- Military-inspired restraint without making the UI visually cluttered.
- Readability and quick access take priority over decorative effects.

## Milestones

### App 0 — Project setup
- Create the separate private app repository.
- Create the Flutter project and verify an Android debug build.
- Add app theme, navigation shell and placeholder screens.
- Add the Mercury logo assets when the final source artwork is available.

### App 1 — Dashboard prototype
- Implement mock radio status, battery, contacts and message summaries.
- Validate layout and navigation on Android-sized screens.
- No BLE writes or radio transmissions.

### App 2 — BLE discovery and connection
- Add scanning, permissions, GATT connection and disconnect states.
- Show the connected device and connection diagnostics.
- Do not send user messages yet.

### App 3 — Read-only protocol session
- Start session, query device info, read contacts/channels and sync messages.
- Add protocol tests using captured/synthetic frames.
- Verify compatibility with the selected Companion firmware.

### App 4 — Messaging
- Implement direct and channel messaging with clear send/failure states.
- Add local conversation history and unread indicators.

### App 5 — Maps, alerts and advanced functions
- Add node/map views, location sharing and SOS only after their data sources, privacy controls and protocol behaviour are verified.

## Current status

- [x] Android-first direction established
- [x] Cross-platform Flutter proposed
- [x] BLE service and characteristic UUIDs identified from the official protocol document
- [ ] Separate private app repository created
- [ ] Flutter project created
- [ ] Dashboard prototype built
- [ ] BLE discovery and connection tested
- [ ] Read-only protocol session verified
