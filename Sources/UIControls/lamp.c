/**
 * @file lamp.c
 * @brief A lamp: the dark spot it is without a light, the light over it, and how that comes and goes.
 */
#include "lights.h"
#include "motion.h"
#include "shades.h"
#include <controls/lamp.h>

/** @brief Passages of a blinking light: it stays lit, goes out, stays out and comes back. */
#define BLINK_FADES 4

/** @brief When a blinking light changes, in seconds. */
typedef struct {
    double times[BLINK_FADES + 1]; /**< @brief Begin of each passage, and the end of the last one. */
    control_pace pace;             /**< @brief How each passage runs. */
} rhythm;

/** @brief The light of a lamp that waits for something. */
static const rhythm QUICK_RHYTHM = {{0.0, 0.5, 0.56, 0.94, 1.0}, CONTROL_PACE_EVEN};
/** @brief The light of a calm lamp. */
static const rhythm CALM_RHYTHM = {{0.0, 1.5, 2.04, 2.4, 3.0}, CONTROL_PACE_SOFT};
/** @brief Opacity of a blinking light at the times of its rhythm. */
static const float BLINK[BLINK_FADES + 1] = {1.0F, 1.0F, 0.0F, 0.0F, 1.0F};

/** @brief What a lamp remembers. */
typedef struct {
    control_lamp shown; /**< @brief The last state. */
    uint32_t bulb;      /**< @brief Number of the picture of the lamp, #UI_PICTURE_NONE before the first state. */
    uint32_t light;     /**< @brief Number of the picture of its light. */
    ui_moment moments[BLINK_FADES * CONTROL_PASSAGE_MOMENTS]; /**< @brief The moments of `course`. */
    ui_course course;                                         /**< @brief How much of its light is seen. */
} remembered;

/**
 * @brief Whether a state can be shown, as ui_kind::fits says.
 * @param given the state, a ::control_lamp
 * @return false when a number of it is out of range
 */
static bool fits(const void *given) {
    const control_lamp *const state = given;
    const bool bedded = state->bed == CONTROL_LAMP_IN_PLATE || state->bed == CONTROL_LAMP_IN_OVAL ||
                        state->bed == CONTROL_LAMP_IN_CAP || state->bed == CONTROL_LAMP_IN_TILE;
    return control_is_metal(state->metal) && bedded && ui_side_fits(state->width, CONTROL_LAMP_ROOM) &&
           ui_side_fits(state->height, CONTROL_LAMP_ROOM) && state->strength >= 0.0F && state->strength <= 1.0F;
}

/**
 * @brief Whether a lamp blinks.
 * @param state its state
 * @return true for one that shines, unless less motion is wanted
 */
static bool is_blinking(const control_lamp *state) { return state->blinks && !state->still && state->strength > 0.0F; }

/**
 * @brief Lets the light blink from now on.
 * @param lamp the lamp
 * @param how  its rhythm
 * @param time now
 */
static void blink(remembered *lamp, const rhythm *how, double time) {
    for (int index = 0; index < BLINK_FADES; index++) {
        const control_passage passage = {control_moment(how->times[index], BLINK[index]),
                                         control_moment(how->times[index + 1], BLINK[index + 1]), how->pace};
        control_passage_moments(&passage, &lamp->moments[(size_t)index * CONTROL_PASSAGE_MOMENTS]);
    }
    lamp->course = (ui_course){lamp->moments, BLINK_FADES * CONTROL_PASSAGE_MOMENTS, time, true};
}

/**
 * @brief Lets the light pass into another strength.
 * @param lamp  the lamp
 * @param from  opacity at the beginning
 * @param state the new state
 * @param time  now
 */
static void change(remembered *lamp, float from, const control_lamp *state, double time) {
    control_change_light(lamp->moments, from, state->strength, state->still);
    lamp->course = (ui_course){lamp->moments, CONTROL_PASSAGE_MOMENTS, time, false};
}

/**
 * @brief Gives the light the course a new state asks for. One that is on its way already goes on.
 * @param lamp  the lamp with its last state
 * @param state the new state
 * @param time  now
 */
static void follow(remembered *lamp, const control_lamp *state, double time) {
    const bool first = lamp->bulb == UI_PICTURE_NONE;
    const bool blinking = is_blinking(state);
    if (blinking && (first || !is_blinking(&lamp->shown) || state->calm != lamp->shown.calm)) {
        blink(lamp, state->calm ? &CALM_RHYTHM : &QUICK_RHYTHM, time);
    } else if (first && !blinking) {
        change(lamp, state->strength, state, time);
    } else if (!blinking && (is_blinking(&lamp->shown) || fabsf(state->strength - lamp->shown.strength) > 0.0F)) {
        change(lamp, ui_course_at(&lamp->course, time).opacity, state, time);
    }
}

/**
 * @brief Numbers the pictures for a new state.
 * @param lamp  the lamp with its last state
 * @param state the new state
 */
static void number_pictures(remembered *lamp, const control_lamp *state) {
    const control_lamp *const shown = &lamp->shown;
    const bool resized = fabsf(state->width - shown->width) > 0.0F || fabsf(state->height - shown->height) > 0.0F;
    lamp->bulb = ui_picture_number(lamp->bulb, resized || state->metal != shown->metal || state->bed != shown->bed);
    lamp->light = ui_picture_number(lamp->light, resized || state->color != shown->color);
}

/**
 * @brief Arranges a lamp, as ui_kind::arrange says.
 * @param memory  the lamp
 * @param given   its new state, a ::control_lamp
 * @param time    now
 * @param letters not needed, because a lamp has no text
 * @param parts   receives the lamp and its light
 * @return both parts
 */
static ui_arranged arrange(void *memory, const void *given, double time, const ui_letters *letters, ui_part *parts) {
    (void)letters;
    remembered *const lamp = memory;
    const control_lamp *const state = given;
    follow(lamp, state, time);
    number_pictures(lamp, state);
    lamp->shown = *state;
    const ui_rect place = control_lamp_place((ui_rect){CONTROL_LAMP_ROOM, CONTROL_LAMP_ROOM, state->width, state->height});
    parts[0] = (ui_part){.name = CONTROL_LAMP_BULB, .picture = lamp->bulb, .place = place};
    parts[1] = (ui_part){.name = CONTROL_LAMP_LIGHT, .picture = lamp->light, .place = place, .course = &lamp->course};
    return (ui_arranged){2, INFINITY};
}

/**
 * @brief Paints a part of a lamp, as ui_kind::paint says.
 * @param memory the lamp
 * @param part   the part
 * @param target its clear picture
 */
static void paint(const void *memory, const ui_part *part, ui_target *target) {
    const control_lamp *const state = &((const remembered *)memory)->shown;
    if (part->name == CONTROL_LAMP_LIGHT) {
        control_draw_light(target, state->color);
    } else {
        control_draw_bulb(target, state->metal, state->bed);
    }
}

const ui_kind *control_lamp_kind(void) {
    static const ui_kind kind = {.memory = sizeof(remembered), .most_parts = 2, .fits = fits, .arrange = arrange, .paint = paint};
    return &kind;
}
