/**
 * @file fader.c
 * @brief A motor fader: where its cap stands, how the motor and a hand move it, and how its lamps follow.
 */
#include "caps.h"
#include "lights.h"
#include "motion.h"
#include "openings.h"
#include "ring.h"
#include "shades.h"
#include <controls/fader.h>
#include <kit/kind.h>

/** @brief Diameter of the cap in points. */
#define CAP_SIZE 14.0F
/** @brief How far the cap stays away from the ends of its track, in points. */
#define CAP_WALL 1.5F
/** @brief Points around the cap for its shadow. */
#define CAP_ROOM 10.0F
/** @brief How far beside its middle a hand still takes hold of the cap, in points. */
#define CAP_REACH 12.0F
/** @brief Distance between the middles of two lamps in points. */
#define LAMP_STEP 11.0F
/** @brief The metal between the track and the first lamp in points. */
#define LAMP_GAP 12.0F
/** @brief Points beside the area in the picture of the track, for its light. */
#define TRACK_ROOM 2.0F
/** @brief Seconds the motor takes from one end to the other. It always runs at the same speed. */
#define MOTOR_SECONDS 1.1
/** @brief Levels a hand can set, counted from 0. */
#define HAND_LEVELS 100.0F
/** @brief Levels a key can set, counted from 0. */
#define KEY_LEVELS 20.0F
/** @brief What a level loses as a floating point number. It is no step of light. */
#define LEVEL_LOSS 1e-4F
/** @brief Steps of light of one lamp. */
#define LAMP_STEPS (CONTROL_FADER_STEPS / CONTROL_FADER_LAMPS)
/** @brief Number of the pictures that never change. */
#define PICTURE_ALWAYS 1U

_Static_assert(CONTROL_FADER_ROOM >= CONTROL_RING_ROOM &&
                   CONTROL_FADER_ROOM >= CAP_ROOM - (CONTROL_FADER_HEIGHT - CAP_SIZE) / 2.0F,
               "Ring and shadow of a fader lie within its surface");
_Static_assert(2 * LAMP_STEPS + 2 <= CONTROL_PASSAGE_MOMENTS, "The course of a lamp has room for all of its steps");

/** @brief How strongly a lamp shines at each of its steps. */
static const float STRENGTHS[LAMP_STEPS + 1] = {0.0F, 0.3F, 0.6F, 1.0F};

/** @brief The light of one lamp. */
typedef struct {
    ui_moment moments[CONTROL_PASSAGE_MOMENTS]; /**< @brief The moments of `course`. */
    ui_course course;                           /**< @brief How strongly it shines. */
} lamp_light;

/** @brief What a fader remembers. */
typedef struct {
    control_fader shown;                   /**< @brief The last state. */
    uint32_t metal;                        /**< @brief Number of the pictures that follow the metal, #UI_PICTURE_NONE at first. */
    float level;                           /**< @brief Where the cap stands or goes to, 0 to 1. */
    bool held;                             /**< @brief True while a hand holds the cap. */
    float grip;                            /**< @brief How far beside the middle of the cap the hand holds it, in points. */
    ui_moment way[2];                      /**< @brief The moments of `motor`. */
    ui_course motor;                       /**< @brief The way of the cap, without a moment while it rests. */
    lamp_light lamps[CONTROL_FADER_LAMPS]; /**< @brief Its lamps from the left. */
} remembered;

/**
 * @brief Length of the track, and of the area above it.
 * @param width width of the fader in points
 * @return the length in whole points
 */
static float track_length(float width) {
    const float lamps = (float)(CONTROL_FADER_LAMPS - 1) * LAMP_STEP + CONTROL_LAMP_SIZE;
    return floorf(width - lamps - LAMP_GAP);
}

/**
 * @brief How far the cap can go.
 * @param width width of the fader in points
 * @return the way in points
 */
static float travel(float width) { return track_length(width) - 2.0F * CAP_WALL - CAP_SIZE; }

/**
 * @brief Where the middle of the cap is at a level.
 * @param width width of the fader in points
 * @param level the level, 0 to 1
 * @return its place on the surface
 */
static float cap_middle(float width, float level) {
    return CONTROL_FADER_ROOM + CAP_WALL + CAP_SIZE / 2.0F + level * travel(width);
}

/**
 * @brief The level the cap is seen at, on its way or at rest.
 * @param fader the fader
 * @param time  now
 * @return the level, 0 to 1
 */
static float seen_level(const remembered *fader, double time) {
    const float away = fader->motor.count > 0 ? ui_course_at(&fader->motor, time).x : 0.0F;
    return fader->level + away / travel(fader->shown.width);
}

/**
 * @brief The step of light of a level. It is rounded up, so that every sound gives light.
 * @param level the level, 0 to 1
 * @return 0 to #CONTROL_FADER_STEPS
 */
static int light_of(float level) { return (int)ceilf(level * (float)CONTROL_FADER_STEPS - LEVEL_LOSS); }

/**
 * @brief How strongly a lamp shines at a step of light. The next lamp begins when it has reached its last strength.
 * @param lamp  the lamp, counted from 0
 * @param light the step of light of all lamps
 * @return 0 to 1
 */
static float strength_of(int lamp, int light) {
    const int before = LAMP_STEPS * lamp;
    if (light <= before) {
        return STRENGTHS[0];
    }
    return STRENGTHS[light - before < LAMP_STEPS ? light - before : LAMP_STEPS];
}

/**
 * @brief Lets the lamps change in a moment, wherever they are.
 * @param fader the fader with its new level
 * @param first true for the first state, which has nothing to change from
 * @param still true for whoever wants less motion
 * @param time  now
 */
static void change_lamps(remembered *fader, bool first, bool still, double time) {
    for (int index = 0; index < CONTROL_FADER_LAMPS; index++) {
        lamp_light *const lamp = &fader->lamps[index];
        const float strength = strength_of(index, light_of(fader->level));
        const float from = first ? strength : ui_course_at(&lamp->course, time).opacity;
        // Behind a motor the lamps follow its way, which ends now.
        const bool driven = fader->motor.count > 0;
        if (first || driven || fabsf(strength - lamp->moments[lamp->course.count - 1].opacity) > 0.0F) {
            control_change_light(lamp->moments, from, strength, still);
            lamp->course = (ui_course){lamp->moments, CONTROL_PASSAGE_MOMENTS, time, false};
        }
    }
}

/**
 * @brief Lets a lamp change whenever the cap passes a step on the way of the motor.
 * @param fader   the fader with its new level
 * @param index   the lamp, counted from 0
 * @param from    the level the cap comes from
 * @param seconds how long the way takes
 */
static void pass_lamp(remembered *fader, int index, float from, double seconds) {
    lamp_light *const lamp = &fader->lamps[index];
    const int first = light_of(from);
    const int last = light_of(fader->level);
    const bool rises = last > first;
    int count = 0;
    lamp->moments[count++] = control_moment(0.0, strength_of(index, first));
    for (int step = 0; step < LAMP_STEPS; step++) {
        // On the way up a step begins where the one below it ends. On the way down it ends there.
        const int below = LAMP_STEPS * index + (rises ? step : LAMP_STEPS - 1 - step);
        if (below < (rises ? first : last) || below >= (rises ? last : first)) {
            continue;
        }
        const float edge = (float)below / (float)CONTROL_FADER_STEPS;
        const double at = seconds * (double)ui_number_share((edge - from) / (fader->level - from));
        lamp->moments[count++] = control_moment(at, strength_of(index, rises ? below : below + 1));
        lamp->moments[count++] = control_moment(at, strength_of(index, rises ? below + 1 : below));
    }
    lamp->moments[count++] = control_moment(seconds, strength_of(index, last));
    lamp->course.count = count;
}

/**
 * @brief Lets the motor drive the cap to its new level.
 * @param fader the fader with its new level
 * @param from  the level the cap is seen at
 * @param width width of the fader in points
 * @param time  now
 */
static void drive(remembered *fader, float from, float width, double time) {
    const float away = from - fader->level;
    const double seconds = (double)fabsf(away) * MOTOR_SECONDS;
    fader->way[0] = control_moment(0.0, 1.0F);
    fader->way[0].x = away * travel(width);
    fader->way[1] = control_moment(seconds, 1.0F);
    fader->motor = (ui_course){fader->way, UI_COUNT(fader->way), time, false};
    for (int index = 0; index < CONTROL_FADER_LAMPS; index++) {
        lamp_light *const lamp = &fader->lamps[index];
        pass_lamp(fader, index, from, seconds);
        lamp->course.moments = lamp->moments;
        lamp->course.start = time;
        lamp->course.repeats = false;
    }
}

/**
 * @brief Puts the cap to a level at once. The lamps follow in a moment.
 * @param fader the fader
 * @param level the level, 0 to 1
 * @param still true for whoever wants less motion
 * @param time  now
 */
static void put(remembered *fader, float level, bool still, double time) {
    fader->level = level;
    change_lamps(fader, false, still, time);
    fader->motor.count = 0;
}

/**
 * @brief Takes up the level of a new state, unless a hand holds the cap.
 * @param fader the fader with its last state
 * @param state the new state
 * @param time  now
 */
static void follow(remembered *fader, const control_fader *state, double time) {
    if (fader->metal == UI_PICTURE_NONE) {
        fader->level = state->level;
        change_lamps(fader, true, state->still, time);
        return;
    }
    const bool same = fabsf(state->level - fader->level) <= 0.0F;
    // The way of the motor holds for the width it began with.
    const bool ends = fader->motor.count > 0 && (state->still || fabsf(state->width - fader->shown.width) > 0.0F);
    if (fader->held || (same && !ends)) {
        return;
    }
    const float from = seen_level(fader, time);
    if (same || state->by_hand || state->still || fabsf(from - state->level) <= 0.0F) {
        put(fader, state->level, state->still, time);
        return;
    }
    fader->level = state->level;
    drive(fader, from, state->width, time);
}

/**
 * @brief Whether a state can be shown, as ui_kind::fits says.
 * @param given the state, a ::control_fader
 * @return false when a number of it is out of range
 */
static bool fits(const void *given) {
    const control_fader *const state = given;
    return control_is_metal(state->metal) && state->width >= CONTROL_FADER_NARROWEST &&
           state->width <= UI_LONGEST - 2.0F * CONTROL_FADER_ROOM && state->level >= 0.0F && state->level <= 1.0F;
}

/**
 * @brief Arranges a lamp of a fader.
 * @param fader the fader
 * @param index the lamp, counted from 0
 * @param parts receives the lamp and its light
 */
static void arrange_lamp(const remembered *fader, int index, ui_part *parts) {
    const float right = CONTROL_FADER_ROOM + fader->shown.width - CONTROL_LAMP_SIZE;
    const ui_rect bulb = {right - (float)(CONTROL_FADER_LAMPS - 1 - index) * LAMP_STEP,
                          CONTROL_FADER_ROOM + (CONTROL_FADER_HEIGHT - CONTROL_LAMP_SIZE) / 2.0F, CONTROL_LAMP_SIZE,
                          CONTROL_LAMP_SIZE};
    const ui_rect place = control_lamp_place(bulb);
    parts[0] = (ui_part){.name = CONTROL_FADER_BULB + (uint32_t)index, .picture = fader->metal, .place = place};
    parts[1] = (ui_part){.name = CONTROL_FADER_LIGHT + (uint32_t)index,
                         .picture = PICTURE_ALWAYS,
                         .place = place,
                         .course = &fader->lamps[index].course};
}

/**
 * @brief Arranges a fader, as ui_kind::arrange says.
 * @param memory  the fader
 * @param given   its new state, a ::control_fader
 * @param time    now
 * @param letters not needed, because a fader has no text
 * @param parts   receives track, lamps, cap and, while it is focused, its ring
 * @return the parts
 */
static ui_arranged arrange(void *memory, const void *given, double time, const ui_letters *letters, ui_part *parts) {
    (void)letters;
    remembered *const fader = memory;
    const control_fader *const state = given;
    follow(fader, state, time);
    fader->metal =
        ui_picture_number(fader->metal, state->metal != fader->shown.metal || fabsf(state->width - fader->shown.width) > 0.0F);
    fader->shown = *state;
    const ui_rect area = {CONTROL_FADER_ROOM, CONTROL_FADER_ROOM, track_length(state->width), CONTROL_FADER_HEIGHT};
    int count = 0;
    parts[count++] = (ui_part){.name = CONTROL_FADER_AREA,
                               .picture = fader->metal,
                               .place = {area.x - TRACK_ROOM, area.y, area.w + 2.0F * TRACK_ROOM, area.h},
                               .touch = UI_TOUCH_TAKES,
                               .aid = {UI_AID_SLIDER, state->locked, fader->level, 0.0F, 1.0F}};
    for (int index = 0; index < CONTROL_FADER_LAMPS; index++) {
        arrange_lamp(fader, index, &parts[count]);
        count += 2;
    }
    const float size = CAP_SIZE + 2.0F * CAP_ROOM;
    parts[count++] =
        (ui_part){.name = CONTROL_FADER_CAP,
                  .picture = PICTURE_ALWAYS,
                  .place = {cap_middle(state->width, fader->level) - size / 2.0F, area.y + (area.h - size) / 2.0F, size, size},
                  .course = fader->motor.count > 0 ? &fader->motor : NULL};
    if (state->focused) {
        parts[count++] =
            (ui_part){.name = CONTROL_FADER_RING, .picture = fader->metal, .place = ui_rect_grown(area, CONTROL_RING_ROOM)};
    }
    return (ui_arranged){count, INFINITY};
}

/**
 * @brief Paints a part of a fader, as ui_kind::paint says.
 * @param memory the fader
 * @param part   the part
 * @param target its clear picture
 */
static void paint(const void *memory, const ui_part *part, ui_target *target) {
    const control_fader *const state = &((const remembered *)memory)->shown;
    const ui_rect whole = ui_target_area(target);
    if (part->name == CONTROL_FADER_AREA) {
        const ui_rect track = {TRACK_ROOM, (whole.h - CONTROL_FADER_TRACK) / 2.0F, whole.w - 2.0F * TRACK_ROOM,
                               CONTROL_FADER_TRACK};
        control_draw_track(target, track, state->metal);
    } else if (part->name == CONTROL_FADER_CAP) {
        control_draw_fader_cap(target, ui_rect_grown(whole, -CAP_ROOM));
    } else if (part->name == CONTROL_FADER_RING) {
        control_draw_ring(target, state->metal, CONTROL_RING_AREA_CORNER);
    } else if (part->name < CONTROL_FADER_LIGHT) {
        control_draw_bulb(target, state->metal, CONTROL_LAMP_IN_PLATE);
    } else {
        control_draw_light(target, CONTROL_WHITE_LIGHT);
    }
}

/**
 * @brief Moves the cap to a level somebody wants.
 * @param fader the fader
 * @param level the level. One beyond the ends becomes the one at that end
 * @param time  now
 * @return the action that asks the host for it
 */
static ui_action want(remembered *fader, float level, double time) {
    put(fader, ui_number_share(level), fader->shown.still, time);
    return (ui_action){CONTROL_FADER_MOVED, fader->level};
}

/**
 * @brief Moves the held cap to where the hand is, in whole hundredths or to the nearest step of light.
 * @param fader the fader
 * @param press where the hand is
 * @return the action that asks the host for it
 */
static ui_action drag(remembered *fader, const ui_press *press) {
    const float width = fader->shown.width;
    const float steps = fader->shown.snaps ? (float)CONTROL_FADER_STEPS : HAND_LEVELS;
    const float place = (press->x - fader->grip - cap_middle(width, 0.0F)) / travel(width);
    return want(fader, roundf(place * steps) / steps, press->time);
}

/**
 * @brief Lets a hand take hold of the cap. One caught on its way stops where it is. Beside the cap, it jumps to the hand.
 * @param fader the fader
 * @param press where the hand is
 * @return the action that asks the host for the level
 */
static ui_action take_hold(remembered *fader, const ui_press *press) {
    const float beside = press->x - cap_middle(fader->shown.width, seen_level(fader, press->time));
    fader->held = true;
    fader->grip = fabsf(beside) <= CAP_REACH ? beside : 0.0F;
    return drag(fader, press);
}

/**
 * @brief Goes to the next level for keys, so that the numbers stay even.
 * @param fader the fader
 * @param by    1 upwards and -1 downwards
 * @param time  now
 * @return the action that asks the host for it, or none while a hand holds the cap
 */
static ui_action step(remembered *fader, float by, double time) {
    return fader->held ? (ui_action){UI_ACTION_NONE, 0.0F}
                       : want(fader, (roundf(fader->level * KEY_LEVELS) + by) / KEY_LEVELS, time);
}

/**
 * @brief Answers a press, as ui_kind::press says.
 * @param memory the fader
 * @param part   its area, or NULL for a pointer beside it
 * @param press  what happened
 * @return #CONTROL_FADER_MOVED with the new level, or no action
 */
static ui_action press_fader(void *memory, const ui_part *part, const ui_press *press) {
    (void)part;
    remembered *const fader = memory;
    switch (press->step) {
    case UI_PRESS_DOWN:
        return take_hold(fader, press);
    case UI_PRESS_MOVED:
        return drag(fader, press);
    case UI_PRESS_UP:
        fader->held = false;
        return (ui_action){CONTROL_FADER_MOVED, fader->level};
    case UI_PRESS_CANCELED:
        fader->held = false;
        break;
    case UI_PRESS_RAISED:
        return step(fader, 1.0F, press->time);
    case UI_PRESS_LOWERED:
        return step(fader, -1.0F, press->time);
    case UI_PRESS_MOST:
        return step(fader, KEY_LEVELS, press->time);
    case UI_PRESS_LEAST:
        return step(fader, -KEY_LEVELS, press->time);
    case UI_PRESS_OVER:
    case UI_PRESS_AWAY:
    case UI_PRESS_ROLLED:
    case UI_PRESS_NOTCHED:
    case UI_PRESS_CHOSEN:
    case UI_PRESS_RAISED_FAR:
    case UI_PRESS_LOWERED_FAR:
        break;
    }
    return (ui_action){UI_ACTION_NONE, 0.0F};
}

const ui_kind *control_fader_kind(void) {
    static const ui_kind kind = {.memory = sizeof(remembered),
                                 .most_parts = 3 + 2 * CONTROL_FADER_LAMPS,
                                 .fits = fits,
                                 .arrange = arrange,
                                 .paint = paint,
                                 .press = press_fader};
    return &kind;
}
