/* SPDX-FileCopyrightText: 2026 VibbleOS contributors */
/* SPDX-License-Identifier: Apache-2.0 */

#include <apps/normal/system/settings/firmware_version.h>
#include <pbl_test.h>

static char s_buffer[64];

static const char *prv_shown(const char *tag) {
  return settings_firmware_version(tag, "v0", s_buffer, sizeof(s_buffer));
}

PBL_TEST(settings_firmware_version, release_tag_shows_the_vibbleos_number) {
  pbl_test_assert_str_eq(prv_shown("v5.0.0-vibble1.0.0"), "1.0.0");
}

PBL_TEST(settings_firmware_version, build_after_a_release_is_told_apart) {
  pbl_test_assert_str_eq(prv_shown("v5.0.0-vibble1.0.0-3-g1234567"), "1.0.0-3-g1234567");
}

PBL_TEST(settings_firmware_version, other_builds_show_their_tag) {
  pbl_test_assert_str_eq(prv_shown("v4.48.0-1692-g1234567"), "v4.48.0-1692-g1234567");
  pbl_test_assert_str_eq(prv_shown("v5.0.0-vibble"), "v5.0.0-vibble");
}

PBL_TEST(settings_firmware_version, empty_tag_falls_back_to_the_short_version) {
  pbl_test_assert_str_eq(prv_shown(""), "v0");
}

PBL_TEST(settings_firmware_version, experimental_flag_follows_build) {
#ifdef CONFIG_EXPERIMENTAL_FEATURES
  pbl_test_assert(settings_experimental_enabled());
#else
  pbl_test_assert(!settings_experimental_enabled());
#endif
}
