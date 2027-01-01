/**
 * @file test-fader.c
 * @brief A fader: which level a hand and a key ask for, and who moves its cap while a hand holds it.
 */
#include "check.h"
#include <controls/fader.h>
#include <kit/kind.h>
#include <math.h>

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
 * @brief The level at which the cap is seen.
 * @param view the view
 * @param time when
 * @return the level
 */
static float seen_at(const ui_view *view, double time) {
    const ui_part cap = part_named(view, CONTROL_FADER_CAP);
    const float away = cap.course != NULL ? ui_course_at(cap.course, time).x : 0.0F;
    return (cap.place.x + cap.place.w / 2.0F + away - LOWEST) / TRAVEL;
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
    CHECK(part_named(view, CONTROL_FADER_CAP).course == NULL, "it moves although it is there");
    show(view, &state, 0.1F, NOW);
    CHECK(fabsf(seen_at(view, NOW + 2.0) - 0.1F) < CLOSE, "it stays at %g", (double)seen_at(view, NOW + 2.0));
    ui_view_close(view);
}

/** @brief Beside the cap it jumps to the hand, and one on its way stops in the hand. */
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
    CHECK(part_named(view, CONTROL_FADER_AREA).aid.disabled && key(view, UI_PRESS_MOST).name == UI_ACTION_NONE, "a key moved it");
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
    a_hand_moves_the_cap();
    a_hand_catches_the_cap();
    a_cap_can_snap();
    a_key_moves_the_cap();
    a_locked_fader_leaves_the_hand();
    an_impossible_fader_is_refused();
}
