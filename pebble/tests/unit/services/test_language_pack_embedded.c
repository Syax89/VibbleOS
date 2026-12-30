/* SPDX-FileCopyrightText: 2026 VibbleOS contributors */
/* SPDX-License-Identifier: Apache-2.0 */

#include <string.h>

#include <pbl/i18n/i18n.h>
#include <pbl/wire/wire.h>

#include <pbl_test.h>
#include <pebble/resource/language_pack.h>
#include <pebble/services/language_pack.h>
#include <pebble/shell/prefs.h>
#include <resource/resource_ids.auto.h>
#include <support/fixtures/load_test_resources.h>

#include <fake_pfs.h>
#include <fake_spi_flash.h>

static bool s_is_english;
static ShellLanguage s_language;

bool shell_prefs_get_language_english(void) {
  return s_is_english;
}

void shell_prefs_set_language_english(bool english) {
  s_is_english = english;
}

ShellLanguage shell_prefs_get_language(void) {
  return s_language;
}

void shell_prefs_set_language(ShellLanguage language) {
  s_language = language;
  s_is_english = language == ShellLanguageEnglish;
}

void main_work_call(void (*callback)(void *data), void *data) {
  callback(data);
}

PBL_TEST_SETUP(language_pack_embedded) {
  load_system_resources_fixture();
  s_language = ShellLanguageEmbedded;
  s_is_english = false;
}

PBL_TEST(language_pack_embedded, exposes_italian_catalog) {
  struct pbl_i18n_catalog_info info;
  pbl_test_assert(language_pack_has_embedded());
  pbl_test_assert(language_pack_get_embedded_info(&info));
  pbl_test_assert_str_eq(info.locale, "it_CH");
  pbl_test_assert_str_eq(info.name, "Italiano");
  pbl_test_assert_eq(info.version, 1);
  pbl_test_assert(language_pack_embedded_resource_id() != 0);
  pbl_test_assert(language_pack_embedded_resource_id() != RESOURCE_ID_STRINGS);
}

PBL_TEST(language_pack_embedded, selected_catalog_translates) {
  language_pack_set_resource(language_pack_embedded_resource_id());
  pbl_test_assert_str_eq(pbl_i18n_get_locale(), "it_CH");
  pbl_test_assert_str_eq(pbl_i18n_get_lang_name(), "Italiano");
  pbl_test_assert_str_eq(pbl_i18n_get("Music", __FILE__), "Musica");
  pbl_test_assert_str_eq(pbl_i18n_get("Choose an action…", __FILE__), "Scegli un'azione…");
  pbl_test_assert_str_eq(pbl_i18n_get("Choose an app…", __FILE__), "Scegli un'app…");
  pbl_i18n_free_all(__FILE__);
}

PBL_TEST(language_pack_embedded, english_toggle_leaves_and_restores_italian) {
  language_pack_set_resource(language_pack_embedded_resource_id());
  language_pack_enable(false);
  pbl_test_assert_str_eq(pbl_i18n_get_locale(), "en_US");
  pbl_test_assert_str_eq(pbl_i18n_get("Music", __FILE__), "Music");
  pbl_i18n_free_all(__FILE__);

  language_pack_enable(true);
  pbl_test_assert_str_eq(pbl_i18n_get_locale(), "it_CH");
  pbl_test_assert_str_eq(pbl_i18n_get("Music", __FILE__), "Musica");
  pbl_i18n_free_all(__FILE__);
}

PBL_TEST(language_pack_embedded, removing_old_italian_pack_keeps_embedded) {
  load_resource_fixture_on_pfs(RESOURCES_FIXTURE_PATH, "it_CH.pbpack", "/lang");
  pbl_test_assert(language_pack_slot_is_embedded(0));
  s_language = ShellLanguageEmbedded;
  s_is_english = false;
  pbl_test_assert(language_pack_remove(0));
  pbl_test_assert_eq(s_language, ShellLanguageEmbedded);
}

PBL_TEST(language_pack_embedded, old_italian_pack_matches_embedded) {
  load_resource_fixture_on_pfs(RESOURCES_FIXTURE_PATH, "it_CH.pbpack", "/lang");
  load_resource_fixture_on_pfs(RESOURCES_FIXTURE_PATH, FRENCH_FIXTURE_NAME, "/lang1");
  struct pbl_i18n_catalog_info pack;
  pbl_test_assert(language_pack_get_info(0, &pack));
  pbl_test_assert_str_eq(pack.locale, "it_CH");
  pbl_test_assert_str_eq(pack.name, "Italiano");
  pbl_test_assert(language_pack_slot_is_embedded(0));
  pbl_test_assert(language_pack_get_info(1, &pack));
  pbl_test_assert_str_eq(pack.locale, "fr_FR");
  pbl_test_assert(!language_pack_slot_is_embedded(1));
  pbl_test_assert(!language_pack_slot_is_embedded(2));

  // An official it_IT pack is the same language, so it is not offered twice either.
  struct pbl_i18n_catalog_info official = {.locale = "it_IT"};
  pbl_test_assert(language_pack_info_is_embedded(&official));
  struct pbl_i18n_catalog_info other = {.locale = "fr_FR"};
  pbl_test_assert(!language_pack_info_is_embedded(&other));

  // The embedded catalog is read from the system resources, not from the old pack file.
  language_pack_set_resource(language_pack_embedded_resource_id());
  pbl_test_assert_str_eq(pbl_i18n_get_locale(), "it_CH");
  pbl_test_assert_str_eq(pbl_i18n_get("Music", __FILE__), "Musica");
  pbl_i18n_free_all(__FILE__);
}
