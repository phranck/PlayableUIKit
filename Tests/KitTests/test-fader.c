/**
 * @file test-fader.c
 * @brief A fader: where its cap stands, how its motor, a hand and a key move it, and how its lamps follow.
 */
#include "check.h"
#include <controls/fader.h>
#include <controls/lamp.h>
#include <kit/kind.h>
#include <math.h>

/** @brief Pixels per point in these tests. */
#define SCALE 2.0F
/** @brief Most pixels of a part in these tests. */
#define PIXELS (300 * 100)
/** @brief The time of these tests in seconds. */
#define NOW 100.0
/** @brief Width of the fader in these tests. The way of its cap is then 100 points, one for each hundredth. */
#define WIDTH 181.0F
/** @brief Where the middle of its cap is at level 0, on the surface. */
#define LOWEST 20.5F
/** @brief Way of the cap in points. */
#define TRAVEL 100.0F
/** @brief How far two levels may be apart and still count as the same. */
#define CLOSE 0.001F

/** @brief Memory of a picture. Only one thread runs these tests. */
static uint32_t pixels[PIXELS];

/** @brief A fader in the middle of its way, in light metal. */
static const control_fader HALF = {.width = WIDTH, .level = 0.5F};

/**
 * @brief Opens a fader and shows a state.
 * @param state the state
 * @return the view, which ui_view_close() releases
 */
static ui_view *opened(const control_fader *state) {
    ui_view *view = ui_view_open(control_fader_kind(), NULL);
    CHECK(ui_view_update(view, state, NOW), "a fader was refused");
    return view;
}

/**
 * @brief Shows another level.
 * @param view  the view
 * @param state the state, which receives the level
 * @param level the level
 * @param time  when
 */
static void show(ui_view *view, control_fader *state, float level, double time) {
    state->level = level;
    CHECK(ui_view_update(view, state, time), "level %g was refused", (double)level);
}

/**
 * @brief A part of a fader.
 * @param view the view
 * @param name name of the part
 * @return the part, or an empty one when it is not shown
 */
static ui_part part_of(const ui_view *view, uint32_t name) {
    int count = 0;
    const ui_part *const parts = ui_view_parts(view, &count);
    for (int index = 0; index < count; index++) {
        if (parts[index].name == name) {
            return parts[index];
        }
    }
    return (ui_part){.name = UI_PART_NONE};
}

/**
 * @brief The level at which the cap is seen.
 * @param view the view
 * @param time when
 * @return the level
 */
static float seen_at(const ui_view *view, double time) {
    const ui_part cap = part_of(view, CONTROL_FADER_CAP);
    const float away = cap.course != NULL ? ui_course_at(cap.course, time).x : 0.0F;
    return (cap.place.x + cap.place.w / 2.0F + away - LOWEST) / TRAVEL;
}

/**
 * @brief How strongly a lamp shines.
 * @param view  the view
 * @param index the lamp, counted from 0
 * @param time  when
 * @return 0 to 1
 */
static float light_at(const ui_view *view, uint32_t index, double time) {
    const ui_part light = part_of(view, CONTROL_FADER_LIGHT + index);
    return light.course != NULL ? ui_course_at(light.course, time).opacity : -1.0F;
}

/**
 * @brief Claims how strongly all lamps shine.
 * @param view  the view
 * @param time  when
 * @param light the strength of each lamp
 */
static void check_lights(const ui_view *view, double time, const float light[CONTROL_FADER_LAMPS]) {
    for (uint32_t index = 0U; index < CONTROL_FADER_LAMPS; index++) {
        const float found = light_at(view, index, time);
        CHECK(fabsf(found - light[index]) < CLOSE, "lamp %u shines with %g", index, (double)found);
    }
}

/**
 * @brief Reports a step of a pointer above the track.
 * @param view  the view
 * @param step  what it did
 * @param level the level it is at
 * @param time  when
 * @return the action
 */
static ui_action point(ui_view *view, ui_press_step step, float level, double time) {
    return ui_view_press(view, &(ui_press){.step = step, .x = LOWEST + level * TRAVEL, .y = 24.0F, .time = time});
}

/**
 * @brief Claims that an action asks for a level.
 * @param action the action
 * @param level  the level
 */
static void check_wanted(ui_action action, float level) {
    CHECK(action.name == CONTROL_FADER_MOVED && fabsf(action.value - level) < CLOSE, "action %u with %g instead of %g",
          action.name, (double)action.value, (double)level);
}

/** @brief The first state is there at once: the cap at its level, and every started step of light lit. */
static void a_fader_begins_at_rest(void) {
    ui_view *const view = opened(&HALF);
    CHECK(part_of(view, CONTROL_FADER_CAP).course == NULL && fabsf(seen_at(view, NOW) - 0.5F) < CLOSE, "the cap is at %g",
          (double)seen_at(view, NOW));
    check_lights(view, NOW, (float[]){1.0F, 1.0F, 0.6F, 0.0F, 0.0F});
    const ui_part area = part_of(view, CONTROL_FADER_AREA);
    CHECK(area.aid.role == UI_AID_SLIDER && area.aid.value == 0.5F && area.aid.high == 1.0F, "an aid hears %g",
          (double)area.aid.value);
    ui_view_close(view);
}

/** @brief The motor always drives at the same speed, and the lamps change as the cap passes their steps. */
static void the_motor_drives_the_cap(void) {
    control_fader state = HALF;
    state.level = 0.0F;
    ui_view *const view = opened(&state);
    show(view, &state, 1.0F, NOW);
    CHECK(fabsf(seen_at(view, NOW)) < CLOSE, "it jumped to %g", (double)seen_at(view, NOW));
    CHECK(fabsf(seen_at(view, NOW + 0.55) - 0.5F) < CLOSE, "half way it is at %g", (double)seen_at(view, NOW + 0.55));
    check_lights(view, NOW + 0.55, (float[]){1.0F, 1.0F, 0.6F, 0.0F, 0.0F});
    CHECK(fabsf(seen_at(view, NOW + 1.1) - 1.0F) < CLOSE, "it stops at %g", (double)seen_at(view, NOW + 1.1));
    check_lights(view, NOW + 1.1, (float[]){1.0F, 1.0F, 1.0F, 1.0F, 1.0F});
    // Halfway back down the same lamps shine
    show(view, &state, 0.0F, NOW + 2.0);
    check_lights(view, NOW + 2.55, (float[]){1.0F, 1.0F, 0.6F, 0.0F, 0.0F});
    // Turned around on its way, it starts from where it is
    show(view, &state, 0.75F, NOW + 2.55);
    CHECK(fabsf(seen_at(view, NOW + 2.55) - 0.5F) < CLOSE, "it turned at %g", (double)seen_at(view, NOW + 2.55));
    CHECK(fabsf(seen_at(view, NOW + 2.825) - 0.75F) < CLOSE, "it then came to %g", (double)seen_at(view, NOW + 2.825));
    ui_view_close(view);
}

/** @brief A level somebody set with the hand elsewhere, and one for whoever wants less motion, is there at once. */
static void a_cap_can_jump(void) {
    control_fader state = HALF;
    ui_view *const view = opened(&state);
    state.by_hand = true;
    show(view, &state, 1.0F, NOW);
    CHECK(fabsf(seen_at(view, NOW) - 1.0F) < CLOSE, "set by hand it is at %g", (double)seen_at(view, NOW));
    CHECK(light_at(view, 4U, NOW) < CLOSE && light_at(view, 4U, NOW + 0.05) > 0.1F, "the last lamp does not fade in");
    check_lights(view, NOW + 0.18, (float[]){1.0F, 1.0F, 1.0F, 1.0F, 1.0F});
    state.by_hand = false;
    state.still = true;
    show(view, &state, 0.0F, NOW + 1.0);
    CHECK(fabsf(seen_at(view, NOW + 1.0)) < CLOSE, "without motion it is at %g", (double)seen_at(view, NOW + 1.0));
    ui_view_close(view);
}

/** @brief A fader that gets another width, or whose user suddenly wants less motion, ends the way of its motor. */
static void a_run_ends_with_its_way(void) {
    control_fader wider = HALF;
    wider.width += 40.0F;
    control_fader still = HALF;
    still.still = true;
    control_fader changed[] = {wider, still};
    for (int index = 0; index < UI_COUNT(changed); index++) {
        control_fader state = HALF;
        ui_view *const view = opened(&state);
        show(view, &state, 1.0F, NOW);
        show(view, &changed[index], 1.0F, NOW + 0.1);
        CHECK(part_of(view, CONTROL_FADER_CAP).course == NULL, "the cap of fader %d drives on", index);
        check_lights(view, NOW + 0.3, (float[]){1.0F, 1.0F, 1.0F, 1.0F, 1.0F});
        ui_view_close(view);
    }
}

/** @brief A hand takes hold of the cap beside its middle and moves it by hundredths, not beyond the ends. */
static void a_hand_moves_the_cap(void) {
    control_fader state = HALF;
    ui_view *const view = opened(&state);
    check_wanted(point(view, UI_PRESS_DOWN, 0.55F, NOW), 0.5F);
    check_wanted(point(view, UI_PRESS_MOVED, 0.653F, NOW), 0.6F);
    // Another level from elsewhere waits while the hand holds the cap
    show(view, &state, 0.1F, NOW);
    CHECK(fabsf(seen_at(view, NOW) - 0.6F) < CLOSE, "it left the hand for %g", (double)seen_at(view, NOW));
    check_wanted(point(view, UI_PRESS_MOVED, 1.5F, NOW), 1.0F);
    check_wanted(point(view, UI_PRESS_UP, 1.5F, NOW), 1.0F);
    show(view, &state, 1.0F, NOW);
    CHECK(part_of(view, CONTROL_FADER_CAP).course == NULL, "it moves although it is there");
    show(view, &state, 0.1F, NOW);
    CHECK(fabsf(seen_at(view, NOW + 2.0) - 0.1F) < CLOSE, "it stays at %g", (double)seen_at(view, NOW + 2.0));
    ui_view_close(view);
}

/** @brief Beside the cap it jumps to the hand, and one on its way stops in the hand. The lamps leave the way of the motor. */
static void a_hand_catches_the_cap(void) {
    control_fader state = HALF;
    ui_view *const view = opened(&state);
    check_wanted(point(view, UI_PRESS_DOWN, 0.8F, NOW), 0.8F);
    check_wanted(point(view, UI_PRESS_UP, 0.8F, NOW), 0.8F);
    show(view, &state, 0.8F, NOW);
    show(view, &state, 0.0F, NOW + 1.0);
    check_wanted(point(view, UI_PRESS_DOWN, 0.33F, NOW + 1.55), 0.3F);
    CHECK(ui_view_update(view, &state, NOW + 1.55), "a valid state was refused");
    CHECK(fabsf(seen_at(view, NOW + 2.0) - 0.3F) < CLOSE, "it went on to %g", (double)seen_at(view, NOW + 2.0));
    check_lights(view, NOW + 2.0, (float[]){1.0F, 0.6F, 0.0F, 0.0F, 0.0F});
    (void)point(view, UI_PRESS_UP, 0.33F, NOW + 2.0);
    ui_view_close(view);
}

/** @brief While it snaps, a hand moves it from one step of light to the next. */
static void a_cap_can_snap(void) {
    control_fader state = HALF;
    state.snaps = true;
    ui_view *const view = opened(&state);
    check_wanted(point(view, UI_PRESS_DOWN, 0.5F, NOW), 8.0F / 15.0F);
    check_wanted(point(view, UI_PRESS_MOVED, 0.41F, NOW), 6.0F / 15.0F);
    ui_view_close(view);
}

/**
 * @brief Lets a key ask for a step.
 * @param view the view
 * @param step the step
 * @return the action
 */
static ui_action key(ui_view *view, ui_press_step step) {
    return ui_view_press(view, &(ui_press){.step = step, .part = CONTROL_FADER_AREA, .time = NOW});
}

/** @brief A key goes to the next even level or to an end, and does nothing while a hand holds the cap. */
static void a_key_moves_the_cap(void) {
    control_fader state = HALF;
    state.level = 0.52F;
    ui_view *const view = opened(&state);
    check_wanted(key(view, UI_PRESS_RAISED), 0.55F);
    check_wanted(key(view, UI_PRESS_LOWERED), 0.5F);
    CHECK(key(view, UI_PRESS_RAISED_FAR).name == UI_ACTION_NONE, "it has pages");
    check_wanted(key(view, UI_PRESS_MOST), 1.0F);
    check_wanted(key(view, UI_PRESS_RAISED), 1.0F);
    check_wanted(key(view, UI_PRESS_LEAST), 0.0F);
    (void)point(view, UI_PRESS_DOWN, 0.0F, NOW);
    CHECK(key(view, UI_PRESS_RAISED).name == UI_ACTION_NONE, "a key took it out of the hand");
    ui_view_close(view);
}

/** @brief A fader that is locked in the hand leaves it, so that levels from elsewhere count again. */
static void a_locked_fader_leaves_the_hand(void) {
    control_fader state = HALF;
    ui_view *const view = opened(&state);
    (void)point(view, UI_PRESS_DOWN, 0.5F, NOW);
    state.locked = true;
    show(view, &state, 0.5F, NOW);
    show(view, &state, 0.2F, NOW);
    CHECK(fabsf(seen_at(view, NOW + 2.0) - 0.2F) < CLOSE, "it stays at %g", (double)seen_at(view, NOW + 2.0));
    CHECK(part_of(view, CONTROL_FADER_AREA).aid.disabled && key(view, UI_PRESS_MOST).name == UI_ACTION_NONE, "a key moved it");
    ui_view_close(view);
}

/**
 * @brief Paints a part and returns the pixel in its middle.
 * @param view the view
 * @param name name of the part
 * @return the pixel as 0xAARRGGBB
 */
static uint32_t middle_of(const ui_view *view, uint32_t name) {
    const ui_part part = part_of(view, name);
    CHECK(ui_view_paint(view, name, SCALE, (uint8_t *)pixels), "part %u was refused", name);
    const int wide = ui_pixels_of(part.place.w, SCALE);
    return pixels[ui_pixels_of(part.place.h, SCALE) / 2 * wide + wide / 2];
}

/** @brief The cap has a red dot, the track is a hollow darker than the metal, and a lamp shines nearly white. */
static void a_fader_is_painted(void) {
    ui_view *const view = opened(&HALF);
    const uint32_t dot = middle_of(view, CONTROL_FADER_CAP);
    CHECK(dot == 0xFFE51917U, "the dot is 0x%08X", dot);
    const uint32_t track = middle_of(view, CONTROL_FADER_AREA);
    CHECK(track >> 24U == 0xFFU && (track & 0xFFU) < 0x7CU, "the track is 0x%08X", track);
    const uint32_t bulb = middle_of(view, CONTROL_FADER_BULB);
    CHECK(bulb >> 24U == 0xFFU && (bulb & 0xFFU) < 0x7CU, "a lamp without its light is 0x%08X", bulb);
    const uint32_t light = middle_of(view, CONTROL_FADER_LIGHT);
    CHECK(light >> 24U == 0xFFU && (light >> 16U & 0xFFU) > 0xF0U, "its light is 0x%08X", light);
    ui_view_close(view);
}

/** @brief Only a focused fader has a ring, within the surface, and nothing else is painted anew for it. */
static void a_focused_fader_has_a_ring(void) {
    control_fader state = HALF;
    ui_view *const view = opened(&state);
    CHECK(part_of(view, CONTROL_FADER_RING).name == UI_PART_NONE, "it has a ring");
    const uint32_t before = part_of(view, CONTROL_FADER_AREA).picture;
    state.focused = true;
    CHECK(ui_view_update(view, &state, NOW), "a focused fader was refused");
    CHECK(part_of(view, CONTROL_FADER_RING).place.x >= 0.0F && middle_of(view, CONTROL_FADER_RING) == 0U, "the ring covers it");
    CHECK(part_of(view, CONTROL_FADER_AREA).picture == before, "painted anew for a ring");
    state.metal = CONTROL_DARK;
    CHECK(ui_view_update(view, &state, NOW) && part_of(view, CONTROL_FADER_AREA).picture != before, "the old track");
    ui_view_close(view);
}

/** @brief A state nobody can show is refused. */
static void an_impossible_fader_is_refused(void) {
    ui_view *const view = opened(&HALF);
    control_fader wrong[] = {HALF, HALF, HALF, HALF};
    wrong[0].width = CONTROL_FADER_NARROWEST - 1.0F;
    wrong[1].width = UI_LONGEST;
    wrong[2].level = NAN;
    wrong[3].level = 1.1F;
    for (int index = 0; index < UI_COUNT(wrong); index++) {
        CHECK(!ui_view_update(view, &wrong[index], NOW), "state %d was shown", index);
    }
    ui_view_close(view);
}

void test_fader(void) {
    a_fader_begins_at_rest();
    the_motor_drives_the_cap();
    a_cap_can_jump();
    a_run_ends_with_its_way();
    a_hand_moves_the_cap();
    a_hand_catches_the_cap();
    a_cap_can_snap();
    a_key_moves_the_cap();
    a_locked_fader_leaves_the_hand();
    a_fader_is_painted();
    a_focused_fader_has_a_ring();
    an_impossible_fader_is_refused();
}
