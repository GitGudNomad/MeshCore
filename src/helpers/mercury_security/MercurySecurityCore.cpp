#include "MercurySecurityCore.h"

// Required by C++11 when this constexpr member is odr-used.
constexpr uint32_t MercurySecurityCore::MAX_SESSION_LIFETIME_MS;

MercurySecurityCore::MercurySecurityCore()
  : _active(false),
    _has_sequence(false),
    _level(AccessLevel::NONE),
    _expires_at_ms(0),
    _last_sequence(0) {
}

void MercurySecurityCore::clear() {
  _active = false;
  _has_sequence = false;
  _level = AccessLevel::NONE;
  _expires_at_ms = 0;
  _last_sequence = 0;
}

bool MercurySecurityCore::establishAuthenticatedSession(AccessLevel level,
                                                        uint32_t now_ms,
                                                        uint32_t lifetime_ms) {
  if (level == AccessLevel::NONE ||
      level > AccessLevel::ADMIN ||
      lifetime_ms == 0 ||
      lifetime_ms > MAX_SESSION_LIFETIME_MS) {
    clear();
    return false;
  }

  _active = true;
  _has_sequence = false;
  _level = level;
  _expires_at_ms = now_ms + lifetime_ms;
  _last_sequence = 0;
  return true;
}

bool MercurySecurityCore::isSessionActive(uint32_t now_ms) const {
  if (!_active) {
    return false;
  }

  // Unsigned subtraction handles millis() rollover for bounded durations.
  // A delta in the upper half of uint32_t means now is before expiry.
  return static_cast<uint32_t>(now_ms - _expires_at_ms) >= 0x80000000UL;
}

bool MercurySecurityCore::refreshAuthenticatedSession(uint32_t now_ms) {
  if (!isSessionActive(now_ms)) {
    return false;
  }

  _expires_at_ms = now_ms + MAX_SESSION_LIFETIME_MS;
  return true;
}

MercurySecurityCore::AccessLevel MercurySecurityCore::accessLevel(uint32_t now_ms) const {
  return isSessionActive(now_ms) ? _level : AccessLevel::NONE;
}

bool MercurySecurityCore::sequenceIsNewer(uint32_t candidate) const {
  if (!_has_sequence) {
    return true;
  }

  const uint32_t delta = candidate - _last_sequence;
  return delta != 0 && delta < 0x80000000UL;
}

bool MercurySecurityCore::authorise(AccessLevel required,
                                    uint32_t sequence,
                                    uint32_t now_ms) {
  if (required == AccessLevel::NONE) {
    return true;
  }

  if (!isSessionActive(now_ms) ||
      static_cast<uint8_t>(_level) < static_cast<uint8_t>(required) ||
      !sequenceIsNewer(sequence)) {
    return false;
  }

  _last_sequence = sequence;
  _has_sequence = true;
  return true;
}
