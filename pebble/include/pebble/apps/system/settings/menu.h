/* SPDX-FileCopyrightText: 2024 Google LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#pragma once

#include <stdint.h>

#include <pebble/applib/graphics/gtypes.h>
#include <pebble/graphics/ui/layer.h>
#include <pebble/graphics/ui/window.h>
#include <pebble/shell/prefs.h>

typedef enum {
  SettingsMenuItemBluetooth = 0,
  SettingsMenuItemNotifications,
#if defined(CONFIG_HAPTICS) || defined(CONFIG_SPEAKER)
  SettingsMenuItemVibrations,
#endif
  SettingsMenuItemQuietTime,
  SettingsMenuItemButtonsGestures,
  SettingsMenuItemDisplay,
  SettingsMenuItemHealth,
  SettingsMenuItemTimeline,
  SettingsMenuItemDateTime,
  SettingsMenuItemBattery,
  SettingsMenuItemSystem,
  //! Quick Actions has its own top-level entry and can also be pushed by the
  //! watchface setup app.
  SettingsMenuItemQuickLaunch,
  SettingsMenuItem_Count,
  SettingsMenuItem_Invalid
} SettingsMenuItem;

struct SettingsCallbacks;
typedef struct SettingsCallbacks SettingsCallbacks;

typedef void (*SettingsDeinit)(SettingsCallbacks *context);
typedef uint16_t (*SettingsGetInitialSelection)(SettingsCallbacks *context);
typedef void (*SettingsSelectionChangedCallback)(SettingsCallbacks *context, uint16_t new_row,
                                                 uint16_t old_row);
typedef void (*SettingsSelectionWillChangeCallback)(SettingsCallbacks *context, uint16_t *new_row,
                                                    uint16_t old_row);
typedef void (*SettingsSelectClickCallback)(SettingsCallbacks *context, uint16_t row);
typedef void (*SettingsDrawRowCallback)(SettingsCallbacks *context, GContext *ctx,
                                        const Layer *cell_layer, uint16_t row, bool selected);
typedef uint16_t (*SettingsNumRowsCallback)(SettingsCallbacks *context);
typedef int16_t (*SettingsRowHeightCallback)(SettingsCallbacks *context, uint16_t row,
                                             bool is_selected);
typedef void (*SettingsExpandCallback)(SettingsCallbacks *context);
typedef void (*SettingsAppearCallback)(SettingsCallbacks *context);
typedef void (*SettingsHideCallback)(SettingsCallbacks *context);

struct SettingsCallbacks {
  SettingsDeinit deinit;
  SettingsDrawRowCallback draw_row;
  SettingsGetInitialSelection get_initial_selection;
  SettingsSelectionChangedCallback selection_changed;
  SettingsSelectionWillChangeCallback selection_will_change;
  SettingsSelectClickCallback select_click;
  SettingsNumRowsCallback num_rows;
  SettingsRowHeightCallback row_height;
  SettingsExpandCallback expand;
  SettingsAppearCallback appear;
  SettingsHideCallback hide;
};

typedef Window *(*SettingsInitFunction)(void);

typedef struct {
  const char *name;
  SettingsInitFunction init;
} SettingsModuleMetadata;

typedef const SettingsModuleMetadata *(*SettingsModuleGetMetadata)(void);

void settings_menu_mark_dirty(SettingsMenuItem category);
void settings_menu_reload_data(SettingsMenuItem category);
int16_t settings_menu_get_selected_row(SettingsMenuItem category);
//! Reload the menu of \a category and select \a row, keeping it centered.
void settings_menu_set_selected_row(SettingsMenuItem category, uint16_t row);

//! Number of entries in the top-level Settings list.
uint16_t settings_menu_get_top_level_count(void);

//! Top-level Settings list entry for \a row, in display order.
SettingsMenuItem settings_menu_get_top_level_item(uint16_t row);

const SettingsModuleMetadata *settings_menu_get_submodule_info(SettingsMenuItem category);
void settings_menu_push(SettingsMenuItem category);
