/**
 * @file sign.c
 * @brief A sign in one tone from an outline of the host.
 */
#include "shades.h"
#include <controls/sign.h>
#include <kit/kind.h>
#include <kit/text.h>
#include <limits.h>
#include <stdlib.h>

/** @brief What a sign remembers. */
typedef struct {
    control_drawing shown; /**< @brief The last state, without its path. */
    char *path;            /**< @brief The path of that state, or NULL before the first one. */
    uint32_t picture;      /**< @brief Number of the picture, #UI_PICTURE_NONE before the first state. */
} remembered;

/**
 * @brief Whether a state can be shown, as ui_kind::fits says.
 * @param given the state, a ::control_drawing
 * @return false when a number of it is out of range or the outline is missing
 */
static bool fits(const void *given) {
    const control_drawing *const state = given;
    const control_outline *const outline = &state->outline;
    return control_is_metal(state->metal) && control_is_ink(state->ink) && control_is_cap_color(state->cap) &&
           ui_side_fits(state->width, 0.0F) && ui_side_fits(state->height, 0.0F) && outline->path != NULL &&
           strlen(outline->path) <= (size_t)INT_MAX && ui_side_fits(outline->width, 0.0F) && ui_side_fits(outline->height, 0.0F);
}

/**
 * @brief The color of the sign.
 * @param state its state
 * @return the color
 */
static ui_color ink_of(const control_drawing *state) {
    return control_ink_color(state->ink, state->cap, state->metal, state->dimmed);
}

/**
 * @brief Whether two states look different, apart from their paths.
 * @param one   a state
 * @param other another one
 * @return true when they do
 */
static bool differ(const control_drawing *one, const control_drawing *other) {
    return !control_same_color(ink_of(one), ink_of(other)) || fabsf(one->width - other->width) > 0.0F ||
           fabsf(one->height - other->height) > 0.0F || fabsf(one->outline.width - other->outline.width) > 0.0F ||
           fabsf(one->outline.height - other->outline.height) > 0.0F;
}

/**
 * @brief Arranges a sign, as ui_kind::arrange says.
 * @param memory  the sign
 * @param given   its new state, a ::control_drawing
 * @param time    not needed, because a sign changes at once
 * @param letters not needed, because a sign has no text
 * @param parts   receives the sign
 * @return its one part, or #UI_ARRANGED_NOT when memory runs out
 */
static ui_arranged arrange(void *memory, const void *given, double time, const ui_letters *letters, ui_part *parts) {
    (void)time;
    (void)letters;
    remembered *const sign = memory;
    const control_drawing *const state = given;
    bool changed = differ(state, &sign->shown);
    if (!ui_text_keep(&sign->path, state->outline.path, &changed)) {
        return (ui_arranged){UI_ARRANGED_NOT, INFINITY};
    }
    sign->picture = ui_picture_number(sign->picture, changed);
    sign->shown = *state;
    sign->shown.outline.path = NULL;
    parts[0] =
        (ui_part){.name = CONTROL_SIGN_SHAPE, .picture = sign->picture, .place = {0.0F, 0.0F, state->width, state->height}};
    return (ui_arranged){1, INFINITY};
}

/**
 * @brief Paints a sign, as ui_kind::paint says. A path nobody can read leaves the picture clear.
 * @param memory the sign
 * @param part   its only part
 * @param target its clear picture
 */
static void paint(const void *memory, const ui_part *part, ui_target *target) {
    (void)part;
    const remembered *const sign = memory;
    const control_drawing *const state = &sign->shown;
    plutovg_path_t *const path = plutovg_path_create();
    if (path == NULL) {
        return;
    }
    if (plutovg_path_parse(path, sign->path, (int)strlen(sign->path))) {
        const float scale = fminf(target->w / state->outline.width, target->h / state->outline.height);
        plutovg_canvas_save(target->canvas);
        plutovg_canvas_translate(target->canvas, (target->w - state->outline.width * scale) / 2.0F,
                                 (target->h - state->outline.height * scale) / 2.0F);
        plutovg_canvas_scale(target->canvas, scale, scale);
        plutovg_canvas_add_path(target->canvas, path);
        ui_draw_path(target, ink_of(state));
        plutovg_canvas_restore(target->canvas);
    }
    plutovg_path_destroy(path);
}

/**
 * @brief Releases what a sign holds, as ui_kind::close says.
 * @param memory the sign
 */
static void close(void *memory) { free(((remembered *)memory)->path); }

const ui_kind *control_sign_kind(void) {
    static const ui_kind kind = {
        .memory = sizeof(remembered), .most_parts = 1, .fits = fits, .arrange = arrange, .paint = paint, .close = close};
    return &kind;
}
