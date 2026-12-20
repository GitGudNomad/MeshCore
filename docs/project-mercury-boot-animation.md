# Project Mercury firmware — cinematic Heltec V3 OLED boot animation

Project Mercury is a working project codename, not the final application or product name.

## Target
- Heltec WiFi LoRa 32 V3: ESP32-S3, SX1262 and 128x64 SSD1306 OLED.
- Build profile: `Heltec_v3_companion_radio_ble_mercury`, inheriting the existing BLE companion-radio environment.

## Animation
96 frames at 100 ms per frame (9.6 seconds), followed by a short handoff to the normal firmware UI:
1. Frames 0–11: starfield reveals; distant planet and crescent moon establish depth.
2. Frames 12–28: Earth's curved horizon rises into view with monochrome stipple, surface texture and stylised landmasses.
3. Frames 29–56: a distinct spacecraft crosses the scene. It has a pointed nose, fuselage, cockpit, fins and animated engine exhaust. It is not the Mercury winged-foot emblem.
4. Frames 53–56: exhaust particles linger after the rocket leaves. Frames 57–64: the complete scene dissolves using an ordered Bayer pattern.
5. Frames 65–72: clean black pause between the space scene and the title.
6. Frames 73–80: the globe resolves first, followed by the winged-cap Mercury insignia, drawn progressively in native-resolution vector strokes. Frames 81–83 reveal the PROJECT label; frames 84–87 reveal and hold MERCURY. Frames 88–91 perform the scanline handoff.
7. Frames 92–95: black handoff before the normal firmware interface.

## Display constraints
- The target OLED is 1-bit monochrome. All apparent shading is pixel stipple/dithering; no greyscale or colour is claimed.
- Animation artwork is authored for the native 128x64 resolution.
- A static 1 KiB framebuffer is used. No dynamic frame allocation.
- The final identity card uses a compact globe-and-winged-cap insignia, not a generic rocket or stock logo; the spacecraft remains a separate story element.
- Bitmap data is MSB-first, matching the SSD1306 adapter's Adafruit_GFX drawBitmap call.
- Rendering uses the existing DisplayDriver and does not alter radio/network logic.

## Compatibility boundaries
- Animation is compiled only when `MERCURY_BOOT_ANIMATION` is defined.
- Standard MeshCore builds retain the original splash.
- No radio, packet, routing, cryptography, contact, message, BLE companion protocol or home-screen code is intentionally modified.

## Build
```sh
pio run -e Heltec_v3_companion_radio_ble_mercury
```

This is build-only. Do not flash a working module until the complete build succeeds. Test one development module and retain the second as a known-good MeshCore reference.

## Hardware acceptance checklist
- [ ] Full PlatformIO build succeeds, including the combined security + animation Heltec target.
- [ ] CI artifact contains both the security architecture guide and boot-animation guide alongside both firmware images and SHA-256 checksums.
- [ ] OLED orientation, rocket legibility and title-card alignment verified on the exact Heltec revision.
- [ ] Full 9.6-second animation completes without stutter or watchdog resets.
- [ ] BLE starts normally and Android pairing/reconnection work.
- [ ] Private messaging, adverts, contacts and home-screen controls work.
- [ ] Standard MeshCore build remains unchanged and buildable.
- [ ] Restart and low-battery boot paths are reliable.

No full PlatformIO build or physical hardware test is claimed by this source change.
