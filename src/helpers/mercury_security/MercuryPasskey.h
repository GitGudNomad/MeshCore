#pragma once

#include <stdint.h>

namespace mercury {

// Keep the pairing PIN within the six-digit range expected by the BLE stack.
static const uint32_t BLE_PASSKEY_MIN = 100000UL;
static const uint32_t BLE_PASSKEY_RANGE = 900000UL;

/**
 * Convert a 32-bit hardware-random word into a uniformly distributed
 * six-digit BLE passkey. Returns false for the small rejection-sampling
 * tail so the caller can obtain another random word without modulo bias.
 */
inline bool passkeyFromRandomWord(uint32_t random_word, uint32_t& passkey) {
  const uint64_t sample_space = 0x100000000ULL;
  const uint64_t usable_space =
      (sample_space / BLE_PASSKEY_RANGE) * BLE_PASSKEY_RANGE;

  if (static_cast<uint64_t>(random_word) >= usable_space) {
    return false;
  }

  passkey = BLE_PASSKEY_MIN + (random_word % BLE_PASSKEY_RANGE);
  return true;
}

}  // namespace mercury
