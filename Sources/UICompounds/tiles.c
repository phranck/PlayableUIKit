/**
 * @file tiles.c
 * @brief Puts tiles and keys into the columns of a field, and recesses around what lies in them.
 */
#include "tiles.h"
#include <controls/tile.h>

/** @brief Points between a picture and each edge of its tile. */
#define AROUND_PICTURE 12.0F

bool compound_raster_fits(const compound_raster *raster) {
    return raster->columns >= COMPOUND_LEAST_COLUMNS && raster->columns <= COMPOUND_MOST_COLUMNS &&
           ui_side_fits(raster->unit, 0.0F);
}

float compound_column_start(const compound_raster *raster, int column) { return (float)column * (raster->unit + CONTROL_SEAM); }

void compound_add_tile(ui_gathering *gathering, uint32_t number, control_metal metal, ui_rect place) {
    const control_tile tile = {.metal = metal,
                               .width = place.w,
                               .height = place.h,
                               .left_corner = CONTROL_INNER_CORNER,
                               .right_corner = CONTROL_INNER_CORNER};
    ui_members_add(gathering, number, control_tile_kind(), &tile, place.x, place.y);
}

void compound_add_key(ui_gathering *gathering, uint32_t number, const compound_key *key, control_metal metal, ui_rect place) {
    compound_key state = *key;
    const bool pictured = key->key.picture != NULL;
    state.tile_width = place.w;
    state.tile_height = place.h;
    state.key.metal = metal;
    state.key.shape = pictured ? CONTROL_PICTURE_KEY : CONTROL_ROUND;
    state.key.width = pictured ? place.w - 2.0F * AROUND_PICTURE : CONTROL_CAP_SIDE;
    state.key.height = state.key.width;
    ui_members_add(gathering, number, compound_key_kind(), &state, place.x, place.y);
}

void compound_add_recess(ui_gathering *gathering, uint32_t number, control_recess recess, ui_rect place) {
    recess.width = place.w;
    recess.height = place.h;
    ui_members_add(gathering, number, control_recess_kind(), &recess, place.x - CONTROL_RECESS_ROOM,
                   place.y - CONTROL_RECESS_ROOM);
}

void compound_add_display(ui_gathering *gathering, compound_display_numbers numbers, control_metal metal,
                          const display_screen *screen, float x, float y) {
    compound_add_recess(gathering, numbers.recess,
                        (control_recess){.metal = metal, .form = CONTROL_SEAMED_RECESS, .corner = DISPLAY_CORNER},
                        (ui_rect){x, y, screen->pane.width, screen->pane.height});
    ui_members_add(gathering, numbers.screen, display_screen_kind(), screen, x, y);
}
