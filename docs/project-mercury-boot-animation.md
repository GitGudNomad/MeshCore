# Firmware animation prototype (working codename: Project Mercury)

This document records the first isolated firmware change. "Project Mercury" is a development codename only; it is not a final application, firmware, or product name.

## Target

- Board family: Heltec WiFi LoRa 32 V3 (ESP32-S3 / SX1262 / 128x64 SSD1306 OLED).
- Firmware role: MeshCore companion radio over BLE, matching the Android application workflow.
- PlatformIO environment: `Heltec_v3_companion_radio_ble_mercury`.

## Design

The OLED intro is a 30-frame, 100 ms-per-frame animation (approximately 3 seconds):

1. A central seed appears, then the globe circumference, meridian and latitude lines assemble.
2. A stylised winged petasos enters from the right and eases into position over the globe.
3. The completed globe-and-hat emblem holds briefly.
4. The emblem dissolves using a one-bit ordered-dither pattern before the normal companion UI appears.

The display is monochrome. The dissolve is therefore a pixel-density fade, not a greyscale or hardware brightness fade.

## Implementation boundaries

- The custom animation is included only when `MERCURY_BOOT_ANIMATION` is defined.
- The new PlatformIO environment inherits the existing BLE companion-radio environment and adds that one compile flag.
- The standard MeshCore environments retain the original splash screen.
- The existing `SplashScreen` lifecycle is reused; the animation is scheduled from the UI loop and does not use blocking delays.
- Rendering calls only the existing `DisplayDriver` interface.
- No LoRa packet, routing, cryptography, key storage, BLE companion protocol, contacts, message handling, or home-screen code is modified by the animation helper.
- The framebuffer is statically allocated (1 KiB); the animation helper does not allocate heap memory.

## Build

From the firmware repository root:

```sh
pio run -e Heltec_v3_companion_radio_ble_mercury
```

Do not flash a working device until the complete PlatformIO build has succeeded and the resulting binary has been tested on a designated development module. Keep one known-good module on the standard MeshCore firmware as a recovery/reference device.

## Validation still required

- Complete PlatformIO build against the repository's pinned dependencies.
- Confirm the OLED orientation and emblem legibility on the exact Heltec board revision.
- Confirm BLE advertising, Android pairing, MeshCore messaging, adverts, and normal home-screen input after the animation.
- Confirm the stock MeshCore environment remains buildable and unchanged.
- Confirm restart and low-battery flows still enter the existing UI lifecycle correctly.

This is an initial animation implementation, not a claim that hardware testing or an end-to-end firmware build has already passed.
