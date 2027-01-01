/**
 * @file glass.c
 * @brief The glass over a cover: its reflection, the shade on it, and the sign with two arrows.
 */
#include "motion.h"
#include <controls/glass.h>
#include <kit/number.h>

/** @brief Opacity of the reflection at the upper edge. */
#define SHINE_TOP 0.17F
/** @brief Its opacity where it begins to end. */
#define SHINE_LOW 0.035F
/** @brief Where that is, as a share of the height. */
#define SHINE_LOW_AT 0.609375F
/** @brief Where it ends, as a share of the height. */
#define SHINE_END_AT 0.8125F

/** @brief Opacity of the shade that the upper edge of the slot throws onto the glass. */
#define SHADE 0.5F
/** @brief How far it falls, in points. */
#define SHADE_FALL 1.8F
/** @brief Its blur in points, twice the standard deviation. */
#define SHADE_BLUR 6.0F

/** @brief Opacity of the black behind the arrows. */
#define SIGN_GROUND (2.0F / 3.0F)
/** @brief Side of both arrows together in points. */
#define SIGN_SIDE 30.0F
/** @brief Side of the area the numbers of the arrows lie in. */
#define ARROW_AREA 24.0F
/** @brief Thickness of their lines in that area. */
#define ARROW_LINE 2.4F
/** @brief Strokes of both arrows together: two heads and two shafts. */
#define STROKES 4
/** @brief The most points of a stroke. */
#define STROKE_POINTS 3

/** @brief A line from point to point. */
typedef struct {
    ui_point points[STROKE_POINTS]; /**< @brief Its points in the area of the arrows. */
    int count;                      /**< @brief Their number. */
} stroke;

/** @brief The strokes of the arrows for each ::control_glass_arrows. */
static const stroke ARROWS[][STROKES] = {
    [CONTROL_GLASS_LARGER] = {{{{14.0F, 4.0F}, {20.0F, 4.0F}, {20.0F, 10.0F}}, 3},
                              {{{10.0F, 20.0F}, {4.0F, 20.0F}, {4.0F, 14.0F}}, 3},
                              {{{20.0F, 4.0F}, {13.0F, 11.0F}}, 2},
                              {{{4.0F, 20.0F}, {11.0F, 13.0F}}, 2}},
    [CONTROL_GLASS_SMALLER] = {{{{20.0F, 10.0F}, {14.0F, 10.0F}, {14.0F, 4.0F}}, 3},
                               {{{4.0F, 14.0F}, {10.0F, 14.0F}, {10.0F, 20.0F}}, 3},
                               {{{14.0F, 10.0F}, {21.0F, 3.0F}}, 2},
                               {{{10.0F, 14.0F}, {3.0F, 21.0F}}, 2}},
};

/** @brief What a glass remembers. */
typedef struct {
    control_glass shown;                        /**< @brief The last state. */
    uint32_t shine;                             /**< @brief Number of its picture, #UI_PICTURE_NONE before the first state. */
    uint32_t sign;                              /**< @brief Number of the picture of its sign. */
    ui_moment moments[CONTROL_PASSAGE_MOMENTS]; /**< @brief The moments of `course`. */
    ui_course course; /**< @brief How much of the sign is seen. Empty until a pointer was on the glass. */
} remembered;

/**
 * @brief Whether a state can be shown, as ui_kind::fits says.
 * @param given the state, a ::control_glass
 * @return false when a number of it is out of range
 */
static bool fits(const void *given) {
    const control_glass *const state = given;
    const bool named = state->arrows == CONTROL_GLASS_LARGER || state->arrows == CONTROL_GLASS_SMALLER;
    return named && ui_side_fits(state->width, 0.0F) && ui_side_fits(state->height, 0.0F) && ui_length_fits(state->corner);
}

/**
 * @brief Lets the sign come or go. One that is on its way turns back from where it is.
 * @param glass the glass with its last state
 * @param state the new state
 * @param time  now
 */
static void move_sign(remembered *glass, const control_glass *state, double time) {
    const bool first = glass->shine == UI_PICTURE_NONE;
    const bool there = glass->course.count > 0;
    if ((state->pointed ? 1 : 0) == (glass->shown.pointed ? 1 : 0)) {
        return;
    }
    const float end = state->pointed ? 1.0F : 0.0F;
    const float before = there ? ui_course_at(&glass->course, time).opacity : 0.0F;
    const control_passage passage = {.from = control_moment(0.0, first || state->still ? end : before),
                                     .to = control_moment(CONTROL_GLASS_SECONDS, end),
                                     .pace = CONTROL_PACE_GLIDE};
    control_passage_moments(&passage, glass->moments);
    glass->course = (ui_course){glass->moments, CONTROL_PASSAGE_MOMENTS, time, false};
}

/**
 * @brief Arranges a glass, as ui_kind::arrange says.
 * @param memory  the glass
 * @param given   its new state, a ::control_glass
 * @param time    now
 * @param letters not needed, because a glass has no text
 * @param parts   receives the glass and its sign
 * @return the parts
 */
static ui_arranged arrange(void *memory, const void *given, double time, const ui_letters *letters, ui_part *parts) {
    (void)letters;
    remembered *const glass = memory;
    const control_glass *const state = given;
    const control_glass *const shown = &glass->shown;
    const bool resized = fabsf(state->width - shown->width) > 0.0F || fabsf(state->height - shown->height) > 0.0F ||
                         fabsf(state->corner - shown->corner) > 0.0F;
    move_sign(glass, state, time);
    glass->shine = ui_picture_number(glass->shine, resized);
    glass->sign = ui_picture_number(glass->sign, resized || state->arrows != shown->arrows);
    glass->shown = *state;
    const ui_rect place = {0.0F, 0.0F, state->width, state->height};
    parts[0] = (ui_part){.name = CONTROL_GLASS_SHINE, .picture = glass->shine, .place = place};
    if (glass->course.count == 0) {
        return (ui_arranged){1, INFINITY};
    }
    parts[1] = (ui_part){.name = CONTROL_GLASS_SIGN, .picture = glass->sign, .place = place, .course = &glass->course};
    return (ui_arranged){2, INFINITY};
}

/**
 * @brief Draws the reflection and the shade.
 * @param target the target, as large as the glass
 * @param corner radius of its corners
 */
static void draw_shine(ui_target *target, float corner) {
    const ui_rect area = ui_target_area(target);
    const ui_stop stops[] = {{0.0F, ui_color_rgb(UI_WHITE, SHINE_TOP)},
                             {area.h * SHINE_LOW_AT, ui_color_rgb(UI_WHITE, SHINE_LOW)},
                             {area.h * SHINE_END_AT, ui_color_rgb(UI_WHITE, 0.0F)}};
    ui_draw_round_ramp(target, area, corner, stops, UI_COUNT(stops));
    ui_draw_rim(target, area, ui_rect_moved(area, 0.0F, SHADE_FALL), corner, SHADE_BLUR, ui_color_rgb(UI_BLACK, SHADE));
}

/**
 * @brief Draws the sign: both arrows in the middle of a dark ground.
 * @param target the target, as large as the glass
 * @param state  the state
 */
static void draw_sign(ui_target *target, const control_glass *state) {
    plutovg_canvas_t *const canvas = target->canvas;
    const float scale = SIGN_SIDE / ARROW_AREA;
    ui_draw_round_rect(target, ui_target_area(target), state->corner, ui_color_rgb(UI_BLACK, SIGN_GROUND));
    plutovg_canvas_save(canvas);
    plutovg_canvas_translate(canvas, (target->w - SIGN_SIDE) / 2.0F, (target->h - SIGN_SIDE) / 2.0F);
    plutovg_canvas_scale(canvas, scale, scale);
    plutovg_canvas_set_line_cap(canvas, PLUTOVG_LINE_CAP_ROUND);
    plutovg_canvas_set_line_join(canvas, PLUTOVG_LINE_JOIN_ROUND);
    for (int index = 0; index < STROKES; index++) {
        const stroke *const line = &ARROWS[state->arrows][index];
        plutovg_canvas_move_to(canvas, line->points[0].x, line->points[0].y);
        for (int point = 1; point < line->count; point++) {
            plutovg_canvas_line_to(canvas, line->points[point].x, line->points[point].y);
        }
    }
    ui_draw_outline(target, ARROW_LINE, ui_color_rgb(UI_WHITE, 1.0F));
    plutovg_canvas_restore(canvas);
}

/**
 * @brief Paints a part of a glass, as ui_kind::paint says.
 * @param memory the glass
 * @param part   the part
 * @param target its clear picture
 */
static void paint(const void *memory, const ui_part *part, ui_target *target) {
    const control_glass *const state = &((const remembered *)memory)->shown;
    if (part->name == CONTROL_GLASS_SIGN) {
        draw_sign(target, state);
    } else {
        draw_shine(target, state->corner);
    }
}

const ui_kind *control_glass_kind(void) {
    static const ui_kind kind = {.memory = sizeof(remembered), .most_parts = 2, .fits = fits, .arrange = arrange, .paint = paint};
    return &kind;
}
