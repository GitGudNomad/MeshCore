# Project Mercury firmware — cinematic Heltec V3 OLED boot animation

Project Mercury is a working project codename, not the final application or product name.

## Target
- Heltec WiFi LoRa 32 V3: ESP32-S3, SX1262 and 128x64 SSD1306 OLED.
- Build profile: `Heltec_v3_companion_radio_ble_mercury`, inheriting the existing BLE companion-radio environment.

## Approved animation
96 frames at 100 ms per frame (9.6 seconds), followed by a short handoff to the normal firmware UI:
1. Frames 0–11: starfield reveals; distant planet and crescent moon establish depth.
2. Frames 12–28: Earth's curved horizon rises into view with monochrome stipple, surface texture and stylised landmasses.
3. Frames 29–56: a distinct spacecraft crosses the scene. It has a pointed nose, fuselage, cockpit, fins and animated engine exhaust.
4. Frames 53–56: exhaust particles linger after the spacecraft leaves. Frames 57–64: the complete scene dissolves using an ordered Bayer pattern.
5. Frames 65–72: clean black pause between the space scene and the title.
6. Frames 73–91: the MERCURY wordmark appears as a separate title card, holds, then cuts away.
7. Frames 92–95: black handoff before the normal firmware interface.

This is the approved animation for this build. Branding can be revisited in a later firmware update.

## Display constraints
- The target OLED is 1-bit monochrome. All apparent shading is pixel stipple/dithering; no greyscale or colour is claimed.
- Animation artwork is authored for the native 128x64 resolution.
- A static 1 KiB framebuffer is used. No dynamic frame allocation.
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

The dedicated PlatformIO build and ESP32 flash-image merge have passed in GitHub Actions. The workflow verified both output files and published a flashable package. The merged image is intended to be flashed at offset `0x0`.

## Hardware acceptance checklist
- [ ] OLED orientation, spacecraft legibility and title-card alignment verified on the exact Heltec revision.
- [ ] Full 9.6-second animation completes without stutter or watchdog resets.
- [ ] Normal MeshCore home interface appears after the animation.
- [ ] BLE starts normally and Android pairing/reconnection work.
- [ ] Private messaging, adverts, contacts and home-screen controls work.
- [ ] Radio operation remains normal.
- [ ] Standard MeshCore build remains unchanged and buildable.
- [ ] Restart and low-battery boot paths are reliable.

Physical flashing and hardware acceptance testing have not yet been completed. Test one development module first and retain the second as a known-good MeshCore reference.
