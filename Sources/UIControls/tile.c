/**
 * @file tile.c
 * @brief A tile in the field of the settings.
 */
#include "shades.h"
#include "slabs.h"
#include <controls/recess.h>
#include <kit/kind.h>

/** @brief What a tile remembers. */
typedef struct {
    control_tile shown; /**< @brief The last state. */
    uint32_t face;      /**< @brief Number of its picture, #UI_PICTURE_NONE before the first state. */
} remembered;

/**
 * @brief Whether a state can be shown, as ui_kind::fits says.
 * @param given the state, a ::control_tile
 * @return false when a number of it is out of range
 */
static bool fits(const void *given) {
    const control_tile *const state = given;
    const bool formed = state->form == CONTROL_METAL_TILE || state->form == CONTROL_HEAD_TILE;
    return control_is_metal(state->metal) && formed && ui_side_fits(state->width, 0.0F) && ui_side_fits(state->height, 0.0F) &&
           ui_length_fits(state->left_corner) && ui_length_fits(state->right_corner);
}

/**
 * @brief Whether two states look different.
 * @param one   a state
 * @param other another one
 * @return true when they do
 */
static bool differ(const control_tile *one, const control_tile *other) {
    return one->metal != other->metal || one->form != other->form || one->floats != other->floats ||
           fabsf(one->width - other->width) > 0.0F || fabsf(one->height - other->height) > 0.0F ||
           fabsf(one->left_corner - other->left_corner) > 0.0F || fabsf(one->right_corner - other->right_corner) > 0.0F;
}

/**
 * @brief Arranges a tile, as ui_kind::arrange says.
 * @param memory  the tile
 * @param given   its new state, a ::control_tile
 * @param time    not needed, because a tile changes at once
 * @param letters not needed, because a tile has no text
 * @param parts   receives the tile
 * @return its one part
 */
static ui_arranged arrange(void *memory, const void *given, double time, const ui_letters *letters, ui_part *parts) {
    (void)time;
    (void)letters;
    remembered *const tile = memory;
    const control_tile *const state = given;
    tile->face = ui_picture_number(tile->face, differ(state, &tile->shown));
    tile->shown = *state;
    const float below = state->floats ? CONTROL_SEAM : 0.0F;
    parts[0] = (ui_part){.name = CONTROL_TILE_FACE,
                         .picture = tile->face,
                         .place = {0.0F, 0.0F, state->width, state->height + below},
                         .touch = state->form == CONTROL_HEAD_TILE ? UI_TOUCH_BLOCKS : UI_TOUCH_PASSES};
    return (ui_arranged){1, INFINITY};
}

/**
 * @brief Paints a tile, as ui_kind::paint says.
 * @param memory the tile
 * @param part   its only part
 * @param target its clear picture
 */
static void paint(const void *memory, const ui_part *part, ui_target *target) {
    (void)part;
    const control_tile *const state = &((const remembered *)memory)->shown;
    if (state->floats) {
        ui_draw_round_rect(target, ui_target_area(target), 0.0F, ui_color_rgb(control_seam_color(state->metal), 1.0F));
    }
    const ui_rect tile = {0.0F, 0.0F, state->width, state->height};
    control_draw_tile(target, tile, (control_corners){state->left_corner, state->right_corner}, state->metal, state->form);
}

const ui_kind *control_tile_kind(void) {
    static const ui_kind kind = {.memory = sizeof(remembered), .most_parts = 1, .fits = fits, .arrange = arrange, .paint = paint};
    return &kind;
}
