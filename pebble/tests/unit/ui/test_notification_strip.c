/* SPDX-FileCopyrightText: 2026 Core Devices LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#include <string.h>

#include <pbl/i18n/i18n.h>
#include <pbl_test.h>

#include <pebble/popups/notifications/notification_strip.h>
#include <pebble/services/timeline/attribute.h>
#include <pebble/services/timeline/item.h>

static const char *s_attributes[NumAttributeIds];

const char *attribute_get_string(const AttributeList *attr_list, AttributeId id,
                                 char *default_value) {
  return (id < NumAttributeIds) ? s_attributes[id] : default_value;
}

void pbl_i18n_get_with_buffer(const char *string, char *buffer, size_t length) {
  if (length == 0) {
    return;
  }
  strncpy(buffer, string ? string : "", length - 1);
  buffer[length - 1] = '\0';
}

PBL_TEST_SETUP(notification_strip) {
  memset(s_attributes, 0, sizeof(s_attributes));
}

PBL_TEST_TEARDOWN(notification_strip) {
}

PBL_TEST(notification_strip, uses_sender_and_first_body_line) {
  s_attributes[AttributeIdSender] = "Alice";
  s_attributes[AttributeIdTitle] = "Alice";
  s_attributes[AttributeIdBody] = "First line\nSecond line";
  TimelineItem item = {};
  char title[ATTRIBUTE_TITLE_MAX_LEN + 1] = {};
  char line[128] = {};
  notification_strip_resolve_text(&item, title, sizeof(title), line, sizeof(line));
  pbl_test_assert_str_eq(title, "Alice");
  pbl_test_assert_str_eq(line, "First line");
}

PBL_TEST(notification_strip, falls_back_to_app_name_and_notification) {
  s_attributes[AttributeIdTitle] = "Gmail";
  s_attributes[AttributeIdBody] = "Newsletter";
  s_attributes[AttributeIdAppName] = "Gmail";
  TimelineItem item = {};
  char title[ATTRIBUTE_TITLE_MAX_LEN + 1] = {};
  char line[128] = {};
  notification_strip_resolve_text(&item, title, sizeof(title), line, sizeof(line));
  pbl_test_assert_str_eq(title, "Gmail");
  pbl_test_assert_str_eq(line, "Newsletter");

  s_attributes[AttributeIdTitle] = NULL;
  s_attributes[AttributeIdBody] = NULL;
  s_attributes[AttributeIdAppName] = NULL;
  notification_strip_resolve_text(&item, title, sizeof(title), line, sizeof(line));
  pbl_test_assert_str_eq(title, "Notification");
  pbl_test_assert_str_eq(line, "");
}

PBL_TEST(notification_strip, title_is_not_repeated_as_preview) {
  TimelineItem item = {};
  char title[ATTRIBUTE_TITLE_MAX_LEN + 1] = {};
  char line[128] = {};
  s_attributes[AttributeIdTitle] = "Delivery";
  s_attributes[AttributeIdAppName] = "Parcels";
  notification_strip_resolve_text(&item, title, sizeof(title), line, sizeof(line));
  pbl_test_assert_str_eq(title, "Delivery");
  pbl_test_assert_str_eq(line, "Parcels");

  s_attributes[AttributeIdAppName] = "Delivery";
  notification_strip_resolve_text(&item, title, sizeof(title), line, sizeof(line));
  pbl_test_assert_str_eq(line, "");

  s_attributes[AttributeIdAppName] = nullptr;
  notification_strip_resolve_text(&item, title, sizeof(title), line, sizeof(line));
  pbl_test_assert_str_eq(line, "");

  s_attributes[AttributeIdSender] = "Sam";
  notification_strip_resolve_text(&item, title, sizeof(title), line, sizeof(line));
  pbl_test_assert_str_eq(title, "Sam");
  pbl_test_assert_str_eq(line, "Delivery");
}

PBL_TEST(notification_strip, keeps_utf8_whole_when_truncating) {
  s_attributes[AttributeIdTitle] = "Citt\xc3\xa0";
  TimelineItem item = {};
  char title[5] = {};
  char line[8] = {};
  notification_strip_resolve_text(&item, title, sizeof(title), line, sizeof(line));
  pbl_test_assert_str_eq(title, "Citt");
}

PBL_TEST(notification_strip, touch_gestures) {
  pbl_test_assert_eq(notification_strip_classify_gesture(0, 0),
                     NotificationStripGestureOpen);
  pbl_test_assert_eq(notification_strip_classify_gesture(20, -20),
                     NotificationStripGestureOpen);
  pbl_test_assert_eq(notification_strip_classify_gesture(25, 0),
                     NotificationStripGestureNone);
  pbl_test_assert_eq(notification_strip_classify_gesture(30, 10),
                     NotificationStripGestureDismiss);
  pbl_test_assert_eq(notification_strip_classify_gesture(-40, 0),
                     NotificationStripGestureNone);
  pbl_test_assert_eq(notification_strip_classify_gesture(40, 40),
                     NotificationStripGestureNone);
}
