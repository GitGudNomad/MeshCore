#include <Arduino.h>
#include "target.h"

#ifdef MERCURY_SECURITY_CORE_ENABLED
  #include <esp_random.h>

  // MeshCore network identity creation must use the ESP32-S3 hardware RNG
  // while the temporary entropy source is enabled by companion_radio setup().
  class MercuryHardwareRNG : public mesh::RNG {
  public:
    void random(uint8_t* dest, size_t sz) override {
      esp_fill_random(dest, sz);
    }
  };
#endif

HeltecV3Board board;

#if defined(P_LORA_SCLK)
  static SPIClass spi;
  RADIO_CLASS radio = new Module(P_LORA_NSS, P_LORA_DIO_1, P_LORA_RESET, P_LORA_BUSY, spi);
#else
  RADIO_CLASS radio = new Module(P_LORA_NSS, P_LORA_DIO_1, P_LORA_RESET, P_LORA_BUSY);
#endif

WRAPPER_CLASS radio_driver(radio, board);

ESP32RTCClock fallback_clock;
AutoDiscoverRTCClock rtc_clock(fallback_clock);

#if ENV_INCLUDE_GPS
  #include <helpers/sensors/MicroNMEALocationProvider.h>
  NmeaGpsDriver gps_driver(Serial1);
  MicroNMEALocationProvider nmea(gps_driver, &rtc_clock);
  EnvironmentSensorManager sensors = EnvironmentSensorManager(nmea);
#else
  EnvironmentSensorManager sensors;
#endif

bool radio_init() {
  fallback_clock.begin();
  rtc_clock.begin(Wire);
  
#if defined(P_LORA_SCLK)
  return radio.std_init(&spi);
#else
  return radio.std_init();
#endif
}

mesh::LocalIdentity radio_new_identity() {
#ifdef MERCURY_SECURITY_CORE_ENABLED
  MercuryHardwareRNG rng;
  return mesh::LocalIdentity(&rng);  // ESP32-S3 hardware entropy
#else
  RadioNoiseListener rng(radio);
  return mesh::LocalIdentity(&rng);  // create new random identity
#endif
}
