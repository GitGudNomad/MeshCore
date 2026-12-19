#include <gtest/gtest.h>
#include "helpers/mercury_security/MercurySecurityCore.h"
#include "helpers/mercury_security/MercuryPasskey.h"

TEST(MercurySecurityCore, StartsWithoutAnActiveSession) {
  MercurySecurityCore security;
  EXPECT_FALSE(security.isSessionActive(100));
  EXPECT_EQ(MercurySecurityCore::AccessLevel::NONE, security.accessLevel(100));
  EXPECT_FALSE(security.authorise(MercurySecurityCore::AccessLevel::PAIRED, 1, 100));
}

TEST(MercurySecurityCore, RejectsInvalidSessionParameters) {
  MercurySecurityCore security;
  EXPECT_FALSE(security.establishAuthenticatedSession(
      MercurySecurityCore::AccessLevel::NONE, 100, 1000));
  EXPECT_FALSE(security.isSessionActive(101));

  EXPECT_FALSE(security.establishAuthenticatedSession(
      MercurySecurityCore::AccessLevel::PAIRED, 100, 0));
  EXPECT_FALSE(security.establishAuthenticatedSession(
      MercurySecurityCore::AccessLevel::PAIRED, 100,
      MercurySecurityCore::MAX_SESSION_LIFETIME_MS + 1));
}

TEST(MercurySecurityCore, EnforcesSessionExpiry) {
  MercurySecurityCore security;
  ASSERT_TRUE(security.establishAuthenticatedSession(
      MercurySecurityCore::AccessLevel::PAIRED, 1000, 500));

  EXPECT_TRUE(security.isSessionActive(1499));
  EXPECT_FALSE(security.isSessionActive(1500));
  EXPECT_FALSE(security.authorise(MercurySecurityCore::AccessLevel::PAIRED, 1, 1500));
}

TEST(MercurySecurityCore, RefreshesOnlyAnActiveAuthenticatedSession) {
  MercurySecurityCore security;
  ASSERT_TRUE(security.establishAuthenticatedSession(
      MercurySecurityCore::AccessLevel::PAIRED, 100, 500));

  EXPECT_TRUE(security.refreshAuthenticatedSession(599));
  EXPECT_TRUE(security.isSessionActive(
      599 + MercurySecurityCore::MAX_SESSION_LIFETIME_MS - 1));
  EXPECT_FALSE(security.isSessionActive(
      599 + MercurySecurityCore::MAX_SESSION_LIFETIME_MS));
  EXPECT_FALSE(security.refreshAuthenticatedSession(
      599 + MercurySecurityCore::MAX_SESSION_LIFETIME_MS));
}

TEST(MercurySecurityCore, EnforcesAccessLevel) {
  MercurySecurityCore security;
  ASSERT_TRUE(security.establishAuthenticatedSession(
      MercurySecurityCore::AccessLevel::PAIRED, 100, 1000));

  EXPECT_FALSE(security.authorise(MercurySecurityCore::AccessLevel::ADMIN, 1, 101));
  EXPECT_TRUE(security.authorise(MercurySecurityCore::AccessLevel::PAIRED, 1, 102));
  EXPECT_TRUE(security.authorise(MercurySecurityCore::AccessLevel::NONE, 0, 103));
}

TEST(MercurySecurityCore, RejectsReplayedAndOutOfOrderSequences) {
  MercurySecurityCore security;
  ASSERT_TRUE(security.establishAuthenticatedSession(
      MercurySecurityCore::AccessLevel::ADMIN, 100, 1000));

  EXPECT_TRUE(security.authorise(MercurySecurityCore::AccessLevel::ADMIN, 10, 101));
  EXPECT_FALSE(security.authorise(MercurySecurityCore::AccessLevel::ADMIN, 10, 102));
  EXPECT_FALSE(security.authorise(MercurySecurityCore::AccessLevel::ADMIN, 9, 103));
  EXPECT_TRUE(security.authorise(MercurySecurityCore::AccessLevel::ADMIN, 11, 104));
}

TEST(MercurySecurityCore, HandlesSequenceNumberRollover) {
  MercurySecurityCore security;
  ASSERT_TRUE(security.establishAuthenticatedSession(
      MercurySecurityCore::AccessLevel::ADMIN, 100, 1000));

  EXPECT_TRUE(security.authorise(MercurySecurityCore::AccessLevel::ADMIN, 0xFFFFFFFEUL, 101));
  EXPECT_TRUE(security.authorise(MercurySecurityCore::AccessLevel::ADMIN, 0xFFFFFFFFUL, 102));
  EXPECT_TRUE(security.authorise(MercurySecurityCore::AccessLevel::ADMIN, 1, 103));
  EXPECT_FALSE(security.authorise(MercurySecurityCore::AccessLevel::ADMIN, 0xFFFFFFFFUL, 104));
}

TEST(MercurySecurityCore, ClearRevokesTheSessionAndSequenceState) {
  MercurySecurityCore security;
  ASSERT_TRUE(security.establishAuthenticatedSession(
      MercurySecurityCore::AccessLevel::ADMIN, 100, 1000));
  ASSERT_TRUE(security.authorise(MercurySecurityCore::AccessLevel::ADMIN, 50, 101));

  security.clear();

  EXPECT_FALSE(security.isSessionActive(102));
  EXPECT_EQ(MercurySecurityCore::AccessLevel::NONE, security.accessLevel(102));
  EXPECT_FALSE(security.authorise(MercurySecurityCore::AccessLevel::ADMIN, 51, 103));
}

TEST(MercurySecurityCore, HandlesMillisRollover) {
  MercurySecurityCore security;
  const uint32_t start = 0xFFFFFF00UL;
  ASSERT_TRUE(security.establishAuthenticatedSession(
      MercurySecurityCore::AccessLevel::PAIRED, start, 500));

  EXPECT_TRUE(security.isSessionActive(start + 499));
  EXPECT_FALSE(security.isSessionActive(start + 500));
}


TEST(MercuryPasskey, MapsSixDigitBoundariesUniformly) {
  uint32_t passkey = 0;

  ASSERT_TRUE(mercury::passkeyFromRandomWord(0, passkey));
  EXPECT_EQ(100000UL, passkey);

  ASSERT_TRUE(mercury::passkeyFromRandomWord(899999UL, passkey));
  EXPECT_EQ(999999UL, passkey);

  ASSERT_TRUE(mercury::passkeyFromRandomWord(900000UL, passkey));
  EXPECT_EQ(100000UL, passkey);
}

TEST(MercuryPasskey, RejectsModuloBiasTail) {
  uint32_t passkey = 0;
  const uint64_t sample_space = 0x100000000ULL;
  const uint64_t usable_space =
      (sample_space / mercury::BLE_PASSKEY_RANGE) * mercury::BLE_PASSKEY_RANGE;

  ASSERT_LT(usable_space, sample_space);
  EXPECT_FALSE(mercury::passkeyFromRandomWord(
      static_cast<uint32_t>(usable_space), passkey));
  EXPECT_FALSE(mercury::passkeyFromRandomWord(0xFFFFFFFFUL, passkey));
}

TEST(MercuryPasskey, AllAcceptedWordsProduceSixDigitPasskeys) {
  const uint32_t samples[] = {1, 123456, 899998, 900000, 123456789, 3000000000UL};
  for (uint32_t sample : samples) {
    uint32_t passkey = 0;
    if (mercury::passkeyFromRandomWord(sample, passkey)) {
      EXPECT_GE(passkey, 100000UL);
      EXPECT_LE(passkey, 999999UL);
    }
  }
}

int main(int argc, char** argv) {
  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
