/**
 * @file slabs.c
 * @brief Tiles and flat keys, up and down. The light comes from straight above.
 */
#include "slabs.h"
#include "inlaid.h"
#include "shades.h"

/** @brief Width of the light on the upper edge of a flat piece, and of the shade on the lower one, in points. */
#define EDGE_WIDTH 1.0F
/** @brief How much a tile that is down is dimmed. */
#define TILE_PRESS_DIM 0.06F

/** @brief How far the upper and the lower edge of a flat key slope, in points. */
#define SLOPE 3.0F
/** @brief The same for a small one. */
#define SMALL_SLOPE 2.0F
/** @brief How much of the lowest shade of a cap the lower edge of a flat key has. The rest is the lower shade of its face. */
#define LOW_SHARE 0.65F
/** @brief Opacity of the shade on the lower edge of a flat key. */
#define LOW_SHADE 0.141F
/** @brief How much a flat key that is down is dimmed. */
#define KEY_PRESS_DIM 0.122F

/** @brief How far the shade of the hole falls onto a flat piece that is down, in points. */
#define PRESS_FALL 3.0F
/** @brief How far the hole is wider than the piece. */
#define PRESS_BEYOND 1.0F

/**
 * @brief Paints one half of a flat piece, so that all of its corners in reach have the same radius.
 * @param target the target, confined to the columns of that half
 * @param piece  the whole piece
 * @param corner radius of its corners in points
 * @param how    what the function reads, of the type it names
 */
typedef void draw_half(ui_target *target, ui_rect piece, float corner, const void *how);

/**
 * @brief Paints a flat piece whose ends are not equally round.
 * @param target  the target
 * @param piece   where it lies
 * @param corners how round it is
 * @param draw    paints a half of it
 * @param how     handed to `draw`
 */
static void draw_halves(ui_target *target, ui_rect piece, control_corners corners, draw_half *draw, const void *how) {
    const float middle = piece.x + piece.w / 2.0F;
    ui_target_confine(target, 0.0F, middle);
    draw(target, piece, corners.left, how);
    ui_target_release(target);
    ui_target_confine(target, middle, target->w);
    draw(target, piece, corners.right, how);
    ui_target_release(target);
}

/** @brief What a tile needs to be painted. */
typedef struct {
    control_tile_shades shades; /**< @brief Its shades. */
    bool down;                  /**< @brief Whether it is down. */
} tile_look;

/**
 * @brief Paints one half of a tile, as ::draw_half says.
 * @param target the target
 * @param tile   the whole tile
 * @param corner radius of its corners
 * @param how    a ::tile_look
 */
static void draw_tile_half(ui_target *target, ui_rect tile, float corner, const void *how) {
    const tile_look *const look = how;
    const ui_stop face[] = {{0.0F, look->shades.top}, {tile.h, look->shades.low}};
    ui_draw_round_ramp(target, tile, corner, face, UI_COUNT(face));
    if (look->down) {
        ui_draw_round_rect(target, tile, corner, ui_color_rgb(UI_BLACK, TILE_PRESS_DIM));
        control_draw_press(target, tile, corner, PRESS_FALL, PRESS_BEYOND);
    } else {
        ui_draw_rim(target, tile, ui_rect_moved(tile, 0.0F, EDGE_WIDTH), corner, 0.0F, look->shades.light);
    }
}

void control_draw_tile(ui_target *target, ui_rect tile, control_corners corners, control_metal metal, control_tile_form form) {
    const tile_look look = {.shades = form == CONTROL_HEAD_TILE ? control_shades_of_head(metal) : control_shades_of_tile(metal)};
    draw_halves(target, tile, corners, draw_tile_half, &look);
}

void control_draw_tile_key(ui_target *target, ui_rect tile, const control_key *state, bool down) {
    const tile_look look = {.shades = control_shades_of_tile(state->metal), .down = down};
    draw_halves(target, tile, (control_corners){state->left_corner, state->right_corner}, draw_tile_half, &look);
}

/** @brief What a flat key needs to be painted. */
typedef struct {
    control_metal metal; /**< @brief The metal it lies in. */
    ui_color top;        /**< @brief Its upper edge. */
    ui_color face_top;   /**< @brief Upper shade of its face. */
    ui_color face_low;   /**< @brief Lower shade of its face. */
    ui_color low;        /**< @brief Its lower edge. */
    float slope;         /**< @brief How far its edges slope, in points. */
    bool down;           /**< @brief Whether it is down. It then has no slope, because its face lies in the hole. */
} flat_look;

/**
 * @brief Paints one half of a flat key, as ::draw_half says.
 * @param target the target
 * @param cap    the whole key
 * @param corner radius of its corners
 * @param how    a ::flat_look
 */
static void draw_flat_half(ui_target *target, ui_rect cap, float corner, const void *how) {
    const flat_look *const look = how;
    const ui_rect above = ui_rect_moved(cap, 0.0F, -EDGE_WIDTH);
    if (look->down) {
        const ui_stop face[] = {{0.0F, look->face_top}, {cap.h, look->face_low}};
        ui_draw_round_ramp(target, cap, corner, face, UI_COUNT(face));
        ui_draw_round_rect(target, cap, corner, ui_color_rgb(UI_BLACK, KEY_PRESS_DIM));
        ui_draw_rim(target, cap, above, corner, 0.0F, control_soft_light(look->metal));
        control_draw_press(target, cap, corner, PRESS_FALL, PRESS_BEYOND);
        return;
    }
    const ui_stop face[] = {
        {0.0F, look->top}, {look->slope, look->face_top}, {cap.h - look->slope, look->face_low}, {cap.h, look->low}};
    ui_draw_round_ramp(target, cap, corner, face, UI_COUNT(face));
    ui_draw_rim(target, cap, above, corner, 0.0F, ui_color_rgb(UI_BLACK, LOW_SHADE));
    ui_draw_rim(target, cap, ui_rect_moved(cap, 0.0F, EDGE_WIDTH), corner, 0.0F, control_key_light(look->metal));
}

void control_draw_flat_key(ui_target *target, ui_rect cap, const control_key *state, bool down) {
    const control_cap_shades shades = control_shades_of_cap(state->color, state->metal);
    const flat_look look = {.metal = state->metal,
                            .top = shades.edge_top,
                            .face_top = shades.face_top,
                            .face_low = shades.face_low,
                            .low = ui_color_mixed(shades.edge_low, shades.face_low, LOW_SHARE),
                            .slope = cap.h > CONTROL_SMALL_FLAT_HEIGHT ? SLOPE : SMALL_SLOPE,
                            .down = down};
    draw_halves(target, cap, (control_corners){state->left_corner, state->right_corner}, draw_flat_half, &look);
}
