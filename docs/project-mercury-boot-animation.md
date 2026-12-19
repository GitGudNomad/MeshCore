# Project Mercury firmware — Heltec V3 winged-foot boot animation

Project Mercury is a working project codename, not the final application or product name.

## Target
- Heltec WiFi LoRa 32 V3: ESP32-S3, SX1262 and 128x64 SSD1306 OLED.
- Build profile: `Heltec_v3_companion_radio_ble_mercury`, inheriting the existing BLE companion-radio environment.

## Animation
30 frames at 100 ms per frame:
1. Frames 0–7: globe circumference, meridian and latitude lines assemble.
2. Frames 8–16: winged sandal enters from the right with cubic easing.
3. Frames 17–21: emblem holds.
4. Frames 22–29: ordered Bayer-matrix pixel dissolve.

The OLED is 1-bit monochrome. The final transition removes pixels in a controlled spatial pattern; it does not simulate unsupported greyscale.

## Compatibility boundaries
- Animation is compiled only when `MERCURY_BOOT_ANIMATION` is defined.
- Standard MeshCore builds retain the original splash.
- Uses the existing DisplayDriver interface and a static 1 KiB framebuffer.
- Bitmap data is MSB-first, matching the SSD1306 adapter's Adafruit_GFX drawBitmap call.
- No radio, packet, routing, cryptography, contact, message, BLE companion protocol or home-screen code is intentionally modified.

## Build
```sh
pio run -e Heltec_v3_companion_radio_ble_mercury
```

This is build-only. Do not flash a working module until the complete build succeeds. Test one development module and retain the second as a known-good MeshCore reference.

## Hardware acceptance checklist
- [ ] Full PlatformIO build succeeds.
- [ ] OLED orientation and emblem legibility verified on the exact Heltec revision.
- [ ] Animation completes and BLE starts normally.
- [ ] Android pairing and reconnection work.
- [ ] Private messaging, adverts, contacts and home-screen controls work.
- [ ] Standard MeshCore build remains unchanged and buildable.
- [ ] Restart and low-battery boot paths are reliable.

No full PlatformIO build or physical hardware test is claimed by this source change.
