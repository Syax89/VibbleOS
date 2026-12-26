/* SPDX-FileCopyrightText: 2026 Core Devices LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#include <string.h>

#include <pbl/i18n/i18n.h>
#include <pbl/util/size.h>
#include <pbl/util/utf8_string.h>

#include <pebble/services/timeline/attribute.h>
#include <pebble/services/timeline/item.h>

#include <pebble/popups/notifications/notification_strip.h>

#define STRIP_SWIPE_RIGHT_PX 30
#define STRIP_TAP_SLOP_PX    20

static const char *prv_attr_string(const TimelineItem *item, AttributeId id) {
  const char *text = attribute_get_string(&item->attr_list, id, NULL);
  if (!text) {
    return NULL;
  }
  while (*text == ' ' || *text == '\t') {
    text++;
  }
  return (*text != '\0') ? text : NULL;
}

static void prv_copy_utf8(char *dst, size_t dst_size, const char *src) {
  if (!src || dst_size == 0) {
    if (dst_size > 0) {
      dst[0] = '\0';
    }
    return;
  }
  const size_t len = pbl_utf8_get_size_truncate(src, dst_size);
  memcpy(dst, src, len);
  dst[len] = '\0';
}

static void prv_copy_first_line(char *dst, size_t dst_size, const char *src) {
  if (!src || dst_size == 0) {
    if (dst_size > 0) {
      dst[0] = '\0';
    }
    return;
  }
  char tmp[128];
  size_t len = 0;
  while (src[len] != '\0' && src[len] != '\r' && src[len] != '\n' &&
         len + 1 < PBL_ARRAY_SIZE(tmp)) {
    len++;
  }
  memcpy(tmp, src, len);
  tmp[len] = '\0';
  prv_copy_utf8(dst, dst_size, tmp);
}

void notification_strip_resolve_text(const TimelineItem *item, char *title_out,
                                     size_t title_size, char *line_out, size_t line_size) {
  const char *sender = prv_attr_string(item, AttributeIdSender);
  const char *title = prv_attr_string(item, AttributeIdTitle);
  const char *subtitle = prv_attr_string(item, AttributeIdSubtitle);
  const char *body = prv_attr_string(item, AttributeIdBody);
  const char *app_name = prv_attr_string(item, AttributeIdAppName);

  const char *top = sender ? sender : title ? title : app_name;
  if (top) {
    prv_copy_utf8(title_out, title_size, top);
  } else {
    pbl_i18n_get_with_buffer("Notification", title_out, title_size);
  }

  const char *next = NULL;
  if (body) {
    next = body;
  } else if (subtitle) {
    next = subtitle;
  } else if (title && (!sender || strcmp(title, sender) != 0)) {
    next = title;
  } else if (app_name && (!top || strcmp(app_name, top) != 0)) {
    next = app_name;
  }
  if (next) {
    prv_copy_first_line(line_out, line_size, next);
  } else if (line_size > 0) {
    line_out[0] = '\0';
  }
}

NotificationStripGesture notification_strip_classify_gesture(int16_t dx, int16_t dy) {
  const int16_t abs_dx = dx < 0 ? -dx : dx;
  const int16_t abs_dy = dy < 0 ? -dy : dy;
  if (dx >= STRIP_SWIPE_RIGHT_PX && abs_dy <= STRIP_SWIPE_RIGHT_PX) {
    return NotificationStripGestureDismiss;
  }
  if (abs_dx <= STRIP_TAP_SLOP_PX && abs_dy <= STRIP_TAP_SLOP_PX) {
    return NotificationStripGestureOpen;
  }
  return NotificationStripGestureNone;
}
