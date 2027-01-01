/**
 * @file test-key.c
 * @brief A key: what a press on it does, when it asks its host for something, and when it is painted again.
 */
#include "check.h"
#include <controls/key.h>
#include <math.h>
#include <string.h>

/** @brief The time of these tests in seconds. */
#define NOW 100.0

/** @brief A gray key with a dish in light metal. */
static const control_key DISH = {.width = CONTROL_DISH_SIDE, .height = CONTROL_DISH_SIDE};

/**
 * @brief Opens a key and shows a state.
 * @param state the state
 * @return the view, which ui_view_close() releases
 */
static ui_view *opened(const control_key *state) {
    ui_view *view = ui_view_open(control_key_kind(), NULL);
    CHECK(ui_view_update(view, state, NOW), "a key was refused");
    return view;
}

/**
 * @brief The key itself, which is always the first part.
 * @param view the view
 * @return the part
 */
static ui_part cap_of(const ui_view *view) {
    int count = 0;
    const ui_part *const parts = ui_view_parts(view, &count);
    CHECK(count >= 1 && parts[0].name == CONTROL_KEY_CAP, "%d parts", count);
    return parts[0];
}

/**
 * @brief Reports a step of a pointer.
 * @param view the view
 * @param step what it did
 * @param x    where, on the surface
 * @return the name of the action
 */
static uint32_t point(ui_view *view, ui_press_step step, float x) {
    const ui_press press = {.step = step, .x = x, .y = CONTROL_KEY_ROOM + 10.0F, .time = NOW};
    return ui_view_press(view, &press).name;
}

/** @brief A key looks pressed in the very next picture, follows the pointer out and back in, and acts when it is let go. */
static void a_key_acts_when_it_is_let_go(void) {
    ui_view *const view = opened(&DISH);
    const uint32_t up = cap_of(view).picture;
    CHECK(point(view, UI_PRESS_DOWN, 20.0F) == UI_ACTION_NONE, "it acted too early");
    CHECK(ui_view_update(view, &DISH, NOW) && cap_of(view).picture != up && cap_of(view).course == NULL,
          "it does not look pressed");
    const uint32_t down = cap_of(view).picture;
    (void)point(view, UI_PRESS_MOVED, 100.0F);
    CHECK(ui_view_update(view, &DISH, NOW) && cap_of(view).picture != down, "it stays down without the pointer");
    (void)point(view, UI_PRESS_MOVED, 20.0F);
    CHECK(point(view, UI_PRESS_UP, 20.0F) == CONTROL_KEY_PRESSED, "it did not act");
    CHECK(point(view, UI_PRESS_UP, 20.0F) == UI_ACTION_NONE, "it acted twice");
    ui_view_close(view);
}

/** @brief A key does nothing when the pointer is lifted beside it or the system takes the press away. */
static void a_press_can_be_taken_back(void) {
    ui_view *const view = opened(&DISH);
    (void)point(view, UI_PRESS_DOWN, 20.0F);
    (void)point(view, UI_PRESS_MOVED, 100.0F);
    CHECK(point(view, UI_PRESS_UP, 100.0F) == UI_ACTION_NONE, "it acted beside the key");
    const uint32_t up = cap_of(view).picture;
    (void)point(view, UI_PRESS_DOWN, 20.0F);
    CHECK(point(view, UI_PRESS_CANCELED, 20.0F) == UI_ACTION_NONE, "it acted for a canceled press");
    CHECK(ui_view_update(view, &DISH, NOW) && cap_of(view).picture == up, "it stays down");
    ui_view_close(view);
}

/** @brief A key that acts at once does so when it goes down, and only then. */
static void a_key_can_act_at_once(void) {
    control_key state = DISH;
    state.at_once = true;
    ui_view *const view = opened(&state);
    CHECK(point(view, UI_PRESS_DOWN, 20.0F) == CONTROL_KEY_PRESSED, "it did not act");
    (void)point(view, UI_PRESS_MOVED, 100.0F);
    CHECK(point(view, UI_PRESS_MOVED, 20.0F) == UI_ACTION_NONE, "it acted on the way back");
    CHECK(point(view, UI_PRESS_UP, 20.0F) == UI_ACTION_NONE, "it acted twice");
    ui_view_close(view);
}

/** @brief A key of the keyboard and an aid operate it as a button. A locked key takes nothing. */
static void a_key_can_be_locked(void) {
    control_key state = DISH;
    ui_view *const view = opened(&state);
    const ui_press chosen = {.step = UI_PRESS_CHOSEN, .part = CONTROL_KEY_CAP, .time = NOW};
    CHECK(cap_of(view).aid.role == UI_AID_BUTTON, "its role is %d", (int)cap_of(view).aid.role);
    CHECK(ui_view_press(view, &chosen).name == CONTROL_KEY_PRESSED, "it did not act for an aid");
    state.locked = true;
    CHECK(ui_view_update(view, &state, NOW) && cap_of(view).aid.disabled, "it is not locked");
    CHECK(ui_view_press(view, &chosen).name == UI_ACTION_NONE, "a locked key acted for an aid");
    CHECK(point(view, UI_PRESS_DOWN, 20.0F) == UI_ACTION_NONE && point(view, UI_PRESS_UP, 20.0F) == UI_ACTION_NONE,
          "a locked key acted");
    ui_view_close(view);
}

/** @brief A picture is painted again only when it looks different. */
static void a_picture_of_a_key_is_kept(void) {
    control_key state = DISH;
    ui_view *const view = opened(&state);
    const uint32_t first = cap_of(view).picture;
    state.focused = true;
    state.locked = true;
    CHECK(ui_view_update(view, &state, NOW) && cap_of(view).picture == first, "painted for a ring");
    state.metal = CONTROL_MEDIUM;
    CHECK(ui_view_update(view, &state, NOW) && cap_of(view).picture != first, "the old picture for another metal");
    ui_view_close(view);
}

/** @brief A state nobody can show is refused. */
static void an_impossible_key_is_refused(void) {
    ui_view *const view = opened(&DISH);
    control_key wrong[] = {DISH, DISH, DISH, DISH, DISH};
    wrong[0].width = 0.0F;
    wrong[1].height = NAN;
    wrong[2].width = UI_LONGEST;
    memset(&wrong[3].shape, 0x11, sizeof wrong[3].shape);
    memset(&wrong[4].color, 0x11, sizeof wrong[4].color);
    for (int index = 0; index < 5; index++) {
        CHECK(!ui_view_update(view, &wrong[index], NOW), "state %d was shown", index);
    }
    ui_view_close(view);
}

void test_key(void) {
    a_key_acts_when_it_is_let_go();
    a_press_can_be_taken_back();
    a_key_can_act_at_once();
    a_key_can_be_locked();
    a_picture_of_a_key_is_kept();
    an_impossible_key_is_refused();
}
