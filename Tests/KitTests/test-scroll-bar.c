/**
 * @file test-scroll-bar.c
 * @brief A scroll bar: what a hand and a key ask the list for, and what an aid hears.
 */
#include "check.h"
#include <controls/scroll-bar.h>
#include <kit/number.h>
#include <math.h>

/** @brief The time of these tests in seconds. */
#define NOW 100.0
/** @brief Points between two positions of the list in these tests. */
#define ROW 12.0F
/** @brief How far two numbers may be apart and still count as the same. */
#define CLOSE 0.001F

/** @brief Ten rows of which five are in sight, so half of the track is slider and its way 60 points for five positions. */
static const control_scroll_bar LIST = {.height = 120.0F, .rows = 10, .seen = 5};

/**
 * @brief Opens a scroll bar and shows a state.
 * @param state the state
 * @return the view, which ui_view_close() releases
 */
static ui_view *opened(const control_scroll_bar *state) {
    ui_view *view = ui_view_open(control_scroll_bar_kind(), NULL);
    CHECK(ui_view_update(view, state, NOW), "a scroll bar was refused");
    return view;
}

/**
 * @brief Shows another position.
 * @param view     the view
 * @param state    the state, which receives the position
 * @param position the position
 */
static void show(ui_view *view, control_scroll_bar *state, float position) {
    state->position = position;
    CHECK(ui_view_update(view, state, NOW), "position %g was refused", (double)position);
}

/**
 * @brief Claims what a step of a pointer in the middle of the track asks for.
 * @param view  the view
 * @param step  what it did
 * @param y     where, on the surface
 * @param name  name of the action
 * @param value its value
 */
static void check_press(ui_view *view, ui_press_step step, float y, uint32_t name, float value) {
    const ui_action action = ui_view_press(view, &(ui_press){.step = step, .x = 18.0F, .y = y, .time = NOW});
    CHECK(action.name == name && fabsf(action.value - value) < CLOSE, "action %u with %g at %g", action.name,
          (double)action.value, (double)y);
}

/** @brief An aid hears the position and how far the list goes. */
static void an_aid_hears_the_position(void) {
    control_scroll_bar state = LIST;
    state.position = 2.0F;
    ui_view *const view = opened(&state);
    int count = 0;
    const ui_aid aid = ui_view_parts(view, &count)[0].aid;
    CHECK(aid.role == UI_AID_SLIDER && aid.value == 2.0F && aid.low == 0.0F && aid.high == 5.0F, "it hears %g of %g",
          (double)aid.value, (double)aid.high);
    ui_view_close(view);
}

/** @brief The slider goes with the hand by parts of a row, not beyond the ends, and settles when it is let go. */
static void a_hand_drags_the_slider(void) {
    control_scroll_bar state = LIST;
    ui_view *const view = opened(&state);
    check_press(view, UI_PRESS_DOWN, 20.0F, CONTROL_SCROLL_BAR_DRAGGED, 0.0F);
    check_press(view, UI_PRESS_MOVED, 20.0F + 1.55F * ROW, CONTROL_SCROLL_BAR_DRAGGED, 1.55F);
    show(view, &state, 1.55F);
    check_press(view, UI_PRESS_MOVED, 500.0F, CONTROL_SCROLL_BAR_DRAGGED, 5.0F);
    check_press(view, UI_PRESS_UP, 500.0F, CONTROL_SCROLL_BAR_SETTLED, 0.0F);
    check_press(view, UI_PRESS_UP, 500.0F, UI_ACTION_NONE, 0.0F);
    ui_view_close(view);
}

/** @brief Beside the slider a click turns a page to its side. A click that then moves drags nothing. */
static void a_click_turns_a_page(void) {
    control_scroll_bar state = LIST;
    ui_view *const view = opened(&state);
    check_press(view, UI_PRESS_DOWN, 100.0F, CONTROL_SCROLL_BAR_TURNED, 5.0F);
    check_press(view, UI_PRESS_MOVED, 110.0F, UI_ACTION_NONE, 0.0F);
    check_press(view, UI_PRESS_UP, 110.0F, UI_ACTION_NONE, 0.0F);
    show(view, &state, 5.0F);
    check_press(view, UI_PRESS_DOWN, 20.0F, CONTROL_SCROLL_BAR_TURNED, -5.0F);
    ui_view_close(view);
}

/** @brief When the list changes in the hand, the same place of the hand means the new position. */
static void a_changed_list_stays_in_the_hand(void) {
    control_scroll_bar state = LIST;
    ui_view *const view = opened(&state);
    check_press(view, UI_PRESS_DOWN, 20.0F, CONTROL_SCROLL_BAR_DRAGGED, 0.0F);
    check_press(view, UI_PRESS_MOVED, 44.0F, CONTROL_SCROLL_BAR_DRAGGED, 2.0F);
    state.rows = 8;
    show(view, &state, 2.0F);
    check_press(view, UI_PRESS_MOVED, 44.0F, CONTROL_SCROLL_BAR_DRAGGED, 2.0F);
    ui_view_close(view);
}

/**
 * @brief Claims how many rows a key asks for.
 * @param view the view
 * @param step what the key asks for
 * @param rows the rows, 0 for no action
 */
static void check_key(ui_view *view, ui_press_step step, float rows) {
    const ui_action action = ui_view_press(view, &(ui_press){.step = step, .part = CONTROL_SCROLL_BAR_AREA, .time = NOW});
    CHECK(action.name == (rows == 0.0F ? UI_ACTION_NONE : CONTROL_SCROLL_BAR_TURNED) && action.value == rows,
          "step %d gave action %u with %g", (int)step, action.name, (double)action.value);
}

/** @brief Keys go by a row, by a page or to an end, but not while a hand holds the slider or it is locked. */
static void a_key_turns_the_list(void) {
    control_scroll_bar state = LIST;
    ui_view *const view = opened(&state);
    check_key(view, UI_PRESS_RAISED, 1.0F);
    check_key(view, UI_PRESS_LOWERED, -1.0F);
    check_key(view, UI_PRESS_RAISED_FAR, 5.0F);
    check_key(view, UI_PRESS_LOWERED_FAR, -5.0F);
    check_key(view, UI_PRESS_MOST, 10.0F);
    check_key(view, UI_PRESS_LEAST, -10.0F);
    (void)ui_view_press(view, &(ui_press){.step = UI_PRESS_DOWN, .x = 18.0F, .y = 20.0F, .time = NOW});
    check_key(view, UI_PRESS_RAISED, 0.0F);
    state.locked = true;
    show(view, &state, 0.0F);
    check_key(view, UI_PRESS_RAISED, 0.0F);
    ui_view_close(view);
}

/** @brief A state nobody can show is refused. */
static void an_impossible_scroll_bar_is_refused(void) {
    ui_view *const view = opened(&LIST);
    control_scroll_bar wrong[] = {LIST, LIST, LIST, LIST, LIST};
    wrong[0].height = CONTROL_SCROLL_BAR_SHORTEST - 1.0F;
    wrong[1].rows = 0;
    wrong[2].seen = 0;
    wrong[3].position = NAN;
    wrong[4].seconds = -1.0;
    for (int index = 0; index < UI_COUNT(wrong); index++) {
        CHECK(!ui_view_update(view, &wrong[index], NOW), "state %d was shown", index);
    }
    ui_view_close(view);
}

void test_scroll_bar(void) {
    an_aid_hears_the_position();
    a_hand_drags_the_slider();
    a_click_turns_a_page();
    a_changed_list_stays_in_the_hand();
    a_key_turns_the_list();
    an_impossible_scroll_bar_is_refused();
}
