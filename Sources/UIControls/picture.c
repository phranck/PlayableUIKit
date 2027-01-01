/**
 * @file picture.c
 * @brief A picture of the host with round corners, and one that is a key.
 */
#include "picture-key.h"
#include "shades.h"
#include <controls/picture.h>
#include <kit/kind.h>
#include <kit/picture.h>

/** @brief Width of the dark wall around a picture that is a key, in points. */
#define WALL 2.0F
/** @brief Color of that wall as 0xRRGGBB. */
#define WALL_COLOR 0x0D0F11U
/** @brief Points the corner at the upper right of such a key lacks on both of its sides. */
#define CUT 10.0F
/** @brief The same for the picture in it, so that the wall is as wide along the cut as at the sides. */
#define PICTURE_CUT 8.8F
/** @brief How much a picture that is down is dimmed. */
#define PRESS_DIM 0.2F
/** @brief Opacity of the shade that the upper edge of its hole throws onto it. */
#define PRESS_SHADE 0.522F
/** @brief How far that shade falls, in points. */
#define PRESS_FALL 7.0F
/** @brief Its blur in points, twice the standard deviation. */
#define PRESS_BLUR 6.0F
/** @brief How far the hole is wider than the key. */
#define PRESS_BEYOND 3.0F

/** @brief Width of the dark line around a picture that is let in, in points. */
#define EDGE 0.5F
/** @brief Its opacity. */
#define EDGE_SHADE 0.4F
/** @brief Opacity of the shade that the upper edge of its hole throws onto the picture. */
#define HOLE_SHADE 0.733F
/** @brief How far that shade falls, in points. */
#define HOLE_FALL 2.0F
/** @brief Its blur in points, twice the standard deviation. */
#define HOLE_BLUR 3.0F
/** @brief Opacity of the shade along all edges of the picture. */
#define AROUND_SHADE 0.6F
/** @brief Its blur in points, twice the standard deviation. */
#define AROUND_BLUR 1.5F

/** @brief What a picture remembers. */
typedef struct {
    control_picture shown; /**< @brief The last state. */
    uint32_t face;         /**< @brief Number of its image, #UI_PICTURE_NONE before the first state. */
} remembered;

/**
 * @brief Fills a rectangle with round corners, whose upper right one may be cut off, with a picture or a color.
 * @param target  the target
 * @param rect    the rectangle
 * @param corner  radius of its corners in points
 * @param cut     points that corner lacks on both of its sides, 0 for none
 * @param picture the picture, or NULL for the color
 * @param color   the color
 */
static void fill_shape(ui_target *target, ui_rect rect, float corner, float cut, const ui_picture *picture, ui_color color) {
    plutovg_canvas_t *const canvas = target->canvas;
    const float right = rect.x + rect.w;
    const float bottom = rect.y + rect.h;
    plutovg_canvas_save(canvas);
    plutovg_canvas_move_to(canvas, rect.x, rect.y);
    plutovg_canvas_line_to(canvas, right - cut, rect.y);
    plutovg_canvas_line_to(canvas, right, rect.y + cut);
    plutovg_canvas_line_to(canvas, right, bottom);
    plutovg_canvas_line_to(canvas, rect.x, bottom);
    plutovg_canvas_close_path(canvas);
    plutovg_canvas_clip(canvas);
    plutovg_canvas_round_rect(canvas, rect.x, rect.y, rect.w, rect.h, corner, corner);
    if (picture != NULL) {
        ui_picture_fill(target, picture, rect, color.a);
    } else {
        ui_draw_path(target, color);
    }
    plutovg_canvas_restore(canvas);
}

/**
 * @brief Takes everything out of the corner at the upper right of a rectangle.
 * @param target the target
 * @param rect   the rectangle
 */
static void cut_corner(ui_target *target, ui_rect rect) {
    const float right = rect.x + rect.w;
    plutovg_canvas_save(target->canvas);
    plutovg_canvas_set_operator(target->canvas, PLUTOVG_OPERATOR_DST_OUT);
    plutovg_canvas_move_to(target->canvas, right - CUT, rect.y);
    plutovg_canvas_line_to(target->canvas, right, rect.y);
    plutovg_canvas_line_to(target->canvas, right, rect.y + CUT);
    plutovg_canvas_close_path(target->canvas);
    ui_draw_path(target, ui_color_rgb(UI_BLACK, 1.0F));
    plutovg_canvas_restore(target->canvas);
}

void control_draw_picture_key(ui_target *target, ui_rect cap, const control_key *state, bool down) {
    ui_draw_rim(target, ui_rect_moved(cap, 0.0F, PICTURE_KEY_ROOM), cap, PICTURE_KEY_CORNER, 0.0F,
                control_seam_light(state->metal));
    ui_draw_round_rect(target, cap, PICTURE_KEY_CORNER, ui_color_rgb(WALL_COLOR, 1.0F));
    const ui_rect inside = ui_rect_grown(cap, -WALL);
    const float corner = PICTURE_KEY_CORNER - WALL;
    fill_shape(target, inside, corner, PICTURE_CUT, state->picture, ui_color_rgb(UI_BLACK, 1.0F));
    if (down) {
        fill_shape(target, inside, corner, PICTURE_CUT, NULL, ui_color_rgb(UI_BLACK, PRESS_DIM));
        ui_draw_rim(target, cap, ui_rect_moved(ui_rect_grown(cap, PRESS_BEYOND), 0.0F, PRESS_FALL), PICTURE_KEY_CORNER,
                    PRESS_BLUR, ui_color_rgb(UI_BLACK, PRESS_SHADE));
    }
    cut_corner(target, cap);
}

/**
 * @brief Points a picture has around it.
 * @param state its state
 * @return #CONTROL_PICTURE_ROOM for one that is let in, 0 for the others
 */
static float room_of(const control_picture *state) { return state->let_in ? CONTROL_PICTURE_ROOM : 0.0F; }

/**
 * @brief Whether a state can be shown, as ui_kind::fits says.
 * @param given the state, a ::control_picture
 * @return false when a number of it is out of range or the picture is missing
 */
static bool fits(const void *given) {
    const control_picture *const state = given;
    const float room = room_of(state);
    return state->picture != NULL && ui_side_fits(state->width, room) && ui_side_fits(state->height, room) &&
           ui_length_fits(state->corner) && (!state->let_in || control_is_metal(state->metal));
}

/**
 * @brief Whether two states look different.
 * @param one   a state
 * @param other another one
 * @return true when they do
 */
static bool differ(const control_picture *one, const control_picture *other) {
    return one->picture != other->picture || fabsf(one->width - other->width) > 0.0F ||
           fabsf(one->height - other->height) > 0.0F || fabsf(one->corner - other->corner) > 0.0F ||
           one->dimmed != other->dimmed || one->let_in != other->let_in || one->metal != other->metal;
}

/**
 * @brief Arranges a picture, as ui_kind::arrange says.
 * @param memory  the picture
 * @param given   its new state, a ::control_picture
 * @param time    not needed, because a picture changes at once
 * @param letters not needed, because a picture has no text
 * @param parts   receives the picture
 * @return its one part
 */
static ui_arranged arrange(void *memory, const void *given, double time, const ui_letters *letters, ui_part *parts) {
    (void)time;
    (void)letters;
    remembered *const own = memory;
    const control_picture *const state = given;
    own->face = ui_picture_number(own->face, differ(state, &own->shown));
    own->shown = *state;
    const float around = 2.0F * room_of(state);
    parts[0] = (ui_part){
        .name = CONTROL_PICTURE_FACE, .picture = own->face, .place = {0.0F, 0.0F, state->width + around, state->height + around}};
    return (ui_arranged){1, INFINITY};
}

/**
 * @brief Paints a picture, as ui_kind::paint says.
 * @param memory the picture
 * @param part   its only part
 * @param target its clear image
 */
static void paint(const void *memory, const ui_part *part, ui_target *target) {
    (void)part;
    const control_picture *const state = &((const remembered *)memory)->shown;
    const ui_rect face = ui_rect_grown(ui_target_area(target), -room_of(state));
    if (state->let_in) {
        ui_draw_rim(target, ui_rect_moved(face, 0.0F, LIGHT_FALL), face, state->corner, 0.0F, control_low_light(state->metal));
        ui_draw_rim(target, ui_rect_grown(face, EDGE), face, state->corner + EDGE, 0.0F, ui_color_rgb(UI_BLACK, EDGE_SHADE));
    }
    fill_shape(target, face, state->corner, 0.0F, state->picture, ui_color_rgb(UI_BLACK, state->dimmed ? DIMMED_SHARE : 1.0F));
    if (state->let_in) {
        ui_draw_rim(target, face, ui_rect_moved(face, 0.0F, HOLE_FALL), state->corner, HOLE_BLUR,
                    ui_color_rgb(UI_BLACK, HOLE_SHADE));
        ui_draw_rim(target, face, face, state->corner, AROUND_BLUR, ui_color_rgb(UI_BLACK, AROUND_SHADE));
    }
}

const ui_kind *control_picture_kind(void) {
    static const ui_kind kind = {.memory = sizeof(remembered), .most_parts = 1, .fits = fits, .arrange = arrange, .paint = paint};
    return &kind;
}
