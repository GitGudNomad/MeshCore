# Project Mercury — Heltec V3 Firmware UI Design

Status: design specification for the Mercury Heltec V3 firmware UI. This document does not change radio, routing, BLE protocol, or button behaviour.

## Design decisions

- Unread presentation: **priority private**. Show the private unread count as the primary value, with public/channel unread count beneath or alongside it. Retain an overall unread total as a small summary where space permits. Do not imply that a contact list must already be populated.
- Companion status: show two distinct facts: Bluetooth radio enabled/disabled, and companion phone connection connected/disconnected. A phone is connected only when the firmware's companion connection state says so; Bluetooth being enabled is not sufficient.
- Main screen sequence: eight pages, subject to compile-time feature availability.
- Device name remains top-left on all home pages.
- Battery remains top-right as a percentage-aware battery glyph, with fill level changing with measured battery voltage. Charging indication remains available.
- Existing MeshCore functionality and actions are preserved. This is a presentation redesign, not a protocol or radio redesign.

## Visual language

- 128×64 monochrome OLED first: high contrast, compact pixel typography, no assumed colour or greyscale.
- Consistent 12-pixel header band: node name at left, battery glyph/percentage at right.
- Content area begins below the header. A small page indicator identifies the current page.
- Use inverted selection rows, simple line separators, compact status glyphs, and short labels.
- Animations are optional and brief; never block button handling, packet processing, BLE, or radio work.

## Eight-page concept

1. **HOME / STATUS**
   - Primary private unread count.
   - Public/channel unread count secondary.
   - Overall unread total retained as a compact summary.
   - Companion connection state and Bluetooth enabled state shown separately.
   - Device name and battery always visible in header.

2. **ACTIVITY**
   - Recent message previews.
   - Each entry identifies PRIVATE or PUBLIC/channel, sender/contact or channel name, short message text, and relative age.
   - Preserve the existing received-message preview behaviour and avoid presenting an incomplete history as a complete inbox.

3. **RADIO**
   - Frequency, spreading factor, bandwidth, coding rate, TX power, noise floor.
   - Add last RSSI and SNR only when reliable current readings are available.
   - Use existing configured values and radio-driver telemetry; do not fabricate readings.

4. **BLUETOOTH**
   - Bluetooth enabled/disabled.
   - Companion phone connected/disconnected as a separate status.
   - Preserve existing toggle action and confirmation.

5. **ADVERT**
   - Clear advert action prompt and recent advert state where available.
   - Preserve existing long-press advert action and rate limits.

6. **GPS** (when compiled)
   - GPS enabled/disabled, fix/no-fix, satellites, fix age, and position/altitude only when available.
   - Keep current GPS toggle/trigger actions and hardware-state distinctions.

7. **DISCOVERY** (when compiled)
   - Discovery action prompt, discovered-node count, node identity/type, and available SNR information.
   - Preserve existing discovery request rate limiting and response handling.

8. **HIBERNATE / POWER**
   - Explain the existing hibernation action and provide a clear confirmation state if compatible with the existing button event flow.
   - Preserve current shutdown/hibernate semantics. Do not remap physical buttons as part of visual work without verifying the Heltec V3 board configuration.

## Unread-count data requirements

The existing aggregate message count is not enough to draw private/public counts. The UI implementation must maintain category-aware unread accounting from the existing message callbacks:
- private/contact messages increment the private unread counter;
- channel/public messages increment the public unread counter;
- the overall total is derived from the two counters;
- counters decrement/clear consistently with the existing unread-preview acknowledgement behaviour;
- avoid double-counting when a message preview is refreshed or revisited;
- define overflow behaviour for the bounded preview queue;
- if the current firmware cannot distinguish a message category at a particular point, show an unknown/aggregate value rather than guessing.

The message preview callback paths already distinguish private contact messages from channel messages, so this is the correct place to capture the category. The current aggregate queue-size callback should not be treated as a private/public breakdown.

## Button and navigation constraints

- Preserve the current Heltec V3 physical-button mapping until the board configuration and event mapping are verified against the actual hardware.
- The intended interaction from the hardware brief is: top button navigates/operates the menu; bottom button short press wakes/sleeps the display; bottom long press powers down. These are requirements to verify, not permission to silently remap existing controls.
- Long-press advert and discovery actions remain long-press actions if that is what the current board mapping provides.
- Hibernation must remain distinct from display-only sleep.
- Display sleep must not stop the radio or BLE companion connection.

## Implementation sequence

1. Confirm the exact Heltec V3 button mapping and feature macros used by the Mercury build profile.
2. Add category-aware unread counters with tests or explicit counter invariants.
3. Implement the HOME layout and header first.
4. Restyle ACTIVITY and RADIO without changing their data sources.
5. Restyle Bluetooth, Advert, GPS, Discovery, and Hibernate pages while preserving actions.
6. Build the exact PlatformIO environment, inspect warnings, and test on the development Heltec only.
7. Verify unread counts, phone connection state, battery display, page navigation, display sleep, hibernation, advert, discovery, GPS, and radio diagnostics on hardware.

## Acceptance criteria

- Private and public/channel unread counts are correct and reconcile with the aggregate total.
- A connected phone is not inferred merely from Bluetooth being enabled.
- Device name and battery indicator remain visible across all eight home pages.
- Existing radio, routing, BLE companion, messaging, discovery, GPS, and power behaviour remains intact.
- Display-only sleep leaves the device/network running.
- No physical button mapping is changed without an explicit hardware-verified decision.
- No build or physical test is claimed until it has actually passed.
