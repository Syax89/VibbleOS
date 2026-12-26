/* SPDX-FileCopyrightText: 2026 VibbleOS */
/* SPDX-License-Identifier: Apache-2.0 */

#include "spo2_icon.h"

#include <pbl/util/size.h>

#include <pebble/applib/graphics/graphics.h>
#include <pebble/graphics/draw/gpath.h>

static GPoint s_spo2_ring_outer[] = {
  {84, 48}, {116, 48}, {139, 71}, {139, 103}, {116, 126}, {84, 126}, {61, 103}, {61, 71},
};

static GPoint s_spo2_ring_inner[] = {
  {88, 57}, {112, 57}, {130, 75}, {130, 99}, {112, 117}, {88, 117}, {70, 99}, {70, 75},
};

static GPoint s_spo2_trachea[] = {
  {98, 68}, {102, 68}, {102, 82}, {108, 88}, {105, 91}, {100, 86}, {95, 91}, {92, 88}, {98, 82},
};

static GPoint s_spo2_lung_left[] = {
  {97, 92}, {97, 99}, {94, 102}, {83, 105}, {80, 102}, {80, 94}, {84, 83},
  {91, 75}, {95, 75}, {95, 82},  {88, 89},  {90, 91},  {95, 86}, {95, 90},
};

static GPoint s_spo2_lung_right[] = {
  {103, 92}, {103, 99}, {106, 102}, {117, 105}, {120, 102}, {120, 94}, {116, 83},
  {109, 75}, {105, 75}, {105, 82},  {112, 89},  {110, 91},  {105, 86}, {105, 90},
};

static void prv_fill_spo2_polygon(GContext *ctx, const GPoint *points, size_t num_points,
                                  GPoint offset) {
  GPath path;
  GPathInfo info = {
    .num_points = num_points,
    .points = (GPoint *)points,
  };
  gpath_init(&path, &info);
  gpath_move_to(&path, offset);
  gpath_draw_filled(ctx, &path);
}

void health_spo2_icon_draw(GContext *ctx, GPoint offset, GColor ring_color, GColor bg_color,
                           GColor lungs_color) {
  graphics_context_set_fill_color(ctx, ring_color);
  prv_fill_spo2_polygon(ctx, s_spo2_ring_outer, PBL_ARRAY_SIZE(s_spo2_ring_outer), offset);

  // Cut out the octagon and draw the lungs in the card colour and text colour
  graphics_context_set_fill_color(ctx, bg_color);
  prv_fill_spo2_polygon(ctx, s_spo2_ring_inner, PBL_ARRAY_SIZE(s_spo2_ring_inner), offset);

  graphics_context_set_fill_color(ctx, lungs_color);
  prv_fill_spo2_polygon(ctx, s_spo2_trachea, PBL_ARRAY_SIZE(s_spo2_trachea), offset);
  prv_fill_spo2_polygon(ctx, s_spo2_lung_left, PBL_ARRAY_SIZE(s_spo2_lung_left), offset);
  prv_fill_spo2_polygon(ctx, s_spo2_lung_right, PBL_ARRAY_SIZE(s_spo2_lung_right), offset);
}
