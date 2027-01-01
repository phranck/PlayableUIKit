/**
 * @file test-area.c
 * @brief An area without a picture: what a press on it asks for, and which ones are refused.
 */
#include "check.h"
#include <controls/area.h>
#include <math.h>

/** @brief Any time. */
#define NOW 100.0
/** @brief Width of the area in these tests. */
#define WIDTH 200.0F
/** @brief Its height. */
#define HEIGHT 40.0F
/** @brief A place in it, downwards. */
#define WITHIN 20.0F
/** @brief A place below it. */
#define BELOW 90.0F
/** @brief How much two numbers may differ. */
#define EXACT 0.001F

/**
 * @brief Opens an area.
 * @param state its state
 * @return the view, which ui_view_close() releases
 */
static ui_view *open_area(const control_area *state) {
    ui_view *const view = ui_view_open(control_area_kind(), NULL);
    CHECK(ui_view_update(view, state, NOW), "an area was refused");
    return view;
}

/**
 * @brief Reports a press.
 * @param view the area
 * @param step what happened
 * @param x    where, on the surface
 * @param y    the same downwards
 * @return the action
 */
static ui_action press(ui_view *view, ui_press_step step, float x, float y) {
    const ui_press done = {.step = step, .x = x, .y = y, .part = CONTROL_AREA_PLACE, .time = NOW};
    return ui_view_press(view, &done);
}

/** @brief An area acts when a finger lifts within it, and for a key. */
static void an_area_acts(void) {
    const control_area state = {.width = WIDTH, .height = HEIGHT};
    ui_view *const view = open_area(&state);
    int count = 0;
    const ui_part *const parts = ui_view_parts(view, &count);
    CHECK(count == 1 && parts[0].picture == UI_PICTURE_NONE && parts[0].aid.role == UI_AID_BUTTON, "it has %d parts", count);
    CHECK(press(view, UI_PRESS_DOWN, WITHIN, WITHIN).name == UI_ACTION_NONE, "it acts before it is let go");
    CHECK(press(view, UI_PRESS_UP, WITHIN, WITHIN).name == CONTROL_AREA_PRESSED, "it does not act");
    (void)press(view, UI_PRESS_DOWN, WITHIN, WITHIN);
    CHECK(press(view, UI_PRESS_UP, WITHIN, BELOW).name == UI_ACTION_NONE, "it acts for a finger that left it");
    CHECK(press(view, UI_PRESS_DOWN, WITHIN, BELOW).name == UI_ACTION_NONE, "it takes a press beside it");
    CHECK(press(view, UI_PRESS_CHOSEN, 0.0F, 0.0F).name == CONTROL_AREA_PRESSED, "a key does nothing");
    CHECK(press(view, UI_PRESS_RAISED, 0.0F, 0.0F).name == UI_ACTION_NONE, "it has a next place");
    ui_view_close(view);
}

/** @brief An area that is slid along tells each place, also beside its ends. */
static void an_area_is_slid_along(void) {
    const control_area state = {.use = CONTROL_AREA_SLIDES, .width = WIDTH, .height = HEIGHT, .value = 0.25F};
    ui_view *const view = open_area(&state);
    int count = 0;
    const ui_aid aid = ui_view_parts(view, &count)[0].aid;
    CHECK(aid.role == UI_AID_SLIDER && fabsf(aid.value - 0.25F) < EXACT && fabsf(aid.high - 1.0F) < EXACT, "aids read %g",
          (double)aid.value);
    const ui_action down = press(view, UI_PRESS_DOWN, CONTROL_RING_ROOM + WIDTH / 2.0F, WITHIN);
    CHECK(down.name == CONTROL_AREA_SLID && fabsf(down.value - 0.5F) < EXACT, "it goes to %g", (double)down.value);
    const ui_action moved = press(view, UI_PRESS_MOVED, 2.0F * WIDTH, BELOW);
    CHECK(moved.name == CONTROL_AREA_SLID && fabsf(moved.value - 1.0F) < EXACT, "beyond its end it goes to %g",
          (double)moved.value);
    const ui_action let_go = press(view, UI_PRESS_UP, 0.0F, WITHIN);
    CHECK(let_go.name == CONTROL_AREA_SET && let_go.value <= 0.0F, "it stays at %g", (double)let_go.value);
    (void)press(view, UI_PRESS_DOWN, WITHIN, WITHIN);
    CHECK(press(view, UI_PRESS_CANCELED, WITHIN, WITHIN).name == CONTROL_AREA_LEFT, "a press that was taken away counts");
    CHECK(press(view, UI_PRESS_RAISED, 0.0F, 0.0F).name == CONTROL_AREA_RAISED &&
              press(view, UI_PRESS_LOWERED, 0.0F, 0.0F).name == CONTROL_AREA_LOWERED,
          "a key does not move it");
    ui_view_close(view);
}

/** @brief A locked area takes no press. */
static void a_locked_area_does_nothing(void) {
    const control_area state = {.width = WIDTH, .height = HEIGHT, .focused = true, .locked = true};
    ui_view *const view = open_area(&state);
    CHECK(press(view, UI_PRESS_CHOSEN, 0.0F, 0.0F).name == UI_ACTION_NONE, "it acts for a key");
    (void)press(view, UI_PRESS_DOWN, WITHIN, WITHIN);
    CHECK(press(view, UI_PRESS_UP, WITHIN, WITHIN).name == UI_ACTION_NONE, "it acts for a finger");
    ui_view_close(view);
}

/** @brief Areas nobody can show are refused. */
static void an_impossible_area_is_refused(void) {
    const control_area states[] = {{.height = HEIGHT},
                                   {.width = WIDTH, .height = NAN},
                                   {.width = WIDTH, .height = HEIGHT, .corner = -1.0F},
                                   {.width = WIDTH, .height = HEIGHT, .value = 1.5F}};
    ui_view *const view = ui_view_open(control_area_kind(), NULL);
    for (int index = 0; index < 4; index++) {
        CHECK(!ui_view_update(view, &states[index], NOW), "area %d was shown", index);
    }
    ui_view_close(view);
}

void test_area(void) {
    an_area_acts();
    an_area_is_slid_along();
    a_locked_area_does_nothing();
    an_impossible_area_is_refused();
}
