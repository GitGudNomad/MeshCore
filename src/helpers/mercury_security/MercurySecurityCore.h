#pragma once

#include <stdint.h>

/**
 * Small, platform-independent session and replay-protection primitive.
 *
 * IMPORTANT: establishAuthenticatedSession() must only be called by a future
 * authentication handler AFTER its cryptographic proof has been verified.
 * This class does not perform cryptography and does not authenticate a peer.
 */
class MercurySecurityCore {
public:
  enum class AccessLevel : uint8_t {
    NONE = 0,
    PAIRED = 1,
    ADMIN = 2
  };

  // Keep sessions short. This also keeps wrap-safe time comparisons unambiguous.
  static constexpr uint32_t MAX_SESSION_LIFETIME_MS = 15UL * 60UL * 1000UL;

  MercurySecurityCore();

  void clear();

  /**
   * Mark a session active after an external, vetted authentication exchange
   * has completed successfully. Invalid levels/lifetimes fail closed.
   */
  bool establishAuthenticatedSession(AccessLevel level,
                                     uint32_t now_ms,
                                     uint32_t lifetime_ms);

  bool isSessionActive(uint32_t now_ms) const;
  bool refreshAuthenticatedSession(uint32_t now_ms);
  AccessLevel accessLevel(uint32_t now_ms) const;

  /**
   * Authorise a protected operation and consume its strictly increasing
   * per-session sequence number. Sequence arithmetic is wrap-safe.
   */
  bool authorise(AccessLevel required,
                 uint32_t sequence,
                 uint32_t now_ms);

private:
  bool _active;
  bool _has_sequence;
  AccessLevel _level;
  uint32_t _expires_at_ms;
  uint32_t _last_sequence;

  bool sequenceIsNewer(uint32_t candidate) const;
};
