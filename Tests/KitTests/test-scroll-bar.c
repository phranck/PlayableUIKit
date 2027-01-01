/**
 * @file test-scroll-bar.c
 * @brief A scroll bar: how long its slider is and where it stands, and what a hand and a key ask the list for.
 */
#include "check.h"
#include <controls/scroll-bar.h>
#include <kit/kind.h>
#include <math.h>

/** @brief Pixels per point in these tests. */
#define SCALE 2.0F
/** @brief Most pixels of a part in these tests. */
#define PIXELS (100 * 400)
/** @brief The time of these tests in seconds. */
#define NOW 100.0
/** @brief Where the slider begins at position 0, on the surface. */
#define HIGHEST 11.0F
/** @brief Points between two positions of the list in these tests. */
#define ROW 12.0F
/** @brief How far two numbers may be apart and still count as the same. */
#define CLOSE 0.001F

/** @brief Memory of a picture. Only one thread runs these tests. */
static uint32_t pixels[PIXELS];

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
 * @brief The slider, which is always the second part.
 * @param view the view
 * @return the part
 */
static ui_part slider_of(const ui_view *view) {
    int count = 0;
    const ui_part *const parts = ui_view_parts(view, &count);
    CHECK(count >= 2 && parts[1].name == CONTROL_SCROLL_BAR_SLIDER, "%d parts", count);
    return parts[1];
}

/**
 * @brief How much of its length the slider is seen to have.
 * @param view the view
 * @param time when
 * @return 1 at rest
 */
static float stretch_at(const ui_view *view, double time) {
    const ui_part slider = slider_of(view);
    return slider.course != NULL ? ui_course_at(slider.course, time).scale_y : 1.0F;
}

/**
 * @brief Where the slider is seen to begin.
 * @param view the view
 * @param time when
 * @return its place on the surface
 */
static float top_at(const ui_view *view, double time) {
    const ui_part slider = slider_of(view);
    const float middle =
        slider.place.y + slider.place.h / 2.0F + (slider.course != NULL ? ui_course_at(slider.course, time).y : 0.0F);
    return middle - slider.place.h * stretch_at(view, time) / 2.0F;
}

/**
 * @brief Claims how long the slider is seen to be.
 * @param view   the view
 * @param time   when
 * @param length the length in points
 */
static void check_length(const ui_view *view, double time, float length) {
    const float found = slider_of(view).place.h * stretch_at(view, time);
    CHECK(fabsf(found - length) < CLOSE, "it is %g long instead of %g", (double)found, (double)length);
}

/**
 * @brief Claims where the slider is seen to begin.
 * @param view the view
 * @param time when
 * @param top  its place on the surface
 */
static void check_top(const ui_view *view, double time, float top) {
    CHECK(fabsf(top_at(view, time) - top) < CLOSE, "it begins at %g instead of %g", (double)top_at(view, time), (double)top);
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

/** @brief The slider shows how much of the list is in sight and where. It never gets too short for a hand. */
static void a_slider_shows_the_list(void) {
    control_scroll_bar state = LIST;
    ui_view *const view = opened(&state);
    check_top(view, NOW, HIGHEST);
    CHECK(slider_of(view).place.h == 58.0F && slider_of(view).place.w == 15.0F, "it is %g long", (double)slider_of(view).place.h);
    show(view, &state, 5.0F);
    check_top(view, NOW, HIGHEST + 5.0F * ROW);
    show(view, &state, 9.0F);
    check_top(view, NOW, HIGHEST + 5.0F * ROW);
    state.rows = 1000;
    show(view, &state, 0.0F);
    CHECK(slider_of(view).place.h == 46.0F, "the shortest is %g long", (double)slider_of(view).place.h);
    state.rows = 3;
    show(view, &state, 0.0F);
    CHECK(slider_of(view).place.h == 118.0F, "one for a short list is %g long", (double)slider_of(view).place.h);
    ui_view_close(view);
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
    check_top(view, NOW, 29.5F);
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

/** @brief The slider glides together with its list, and stops in the hand that catches it. */
static void a_slider_glides(void) {
    control_scroll_bar state = LIST;
    ui_view *const view = opened(&state);
    state.seconds = 0.35;
    show(view, &state, 5.0F);
    check_top(view, NOW, HIGHEST);
    check_top(view, NOW + 0.35, HIGHEST + 5.0F * ROW);
    const float caught = top_at(view, NOW + 0.05);
    CHECK(caught > HIGHEST + 5.0F && caught < HIGHEST + 55.0F, "on its way it is at %g", (double)caught);
    const ui_press press = {.step = UI_PRESS_DOWN, .x = 18.0F, .y = caught + 10.0F, .time = NOW + 0.05};
    const ui_action action = ui_view_press(view, &press);
    CHECK(action.name == CONTROL_SCROLL_BAR_DRAGGED && fabsf(action.value - (caught - HIGHEST) / ROW) < CLOSE, "it went on to %g",
          (double)action.value);
    show(view, &state, action.value);
    CHECK(slider_of(view).course == NULL, "it glides in the hand");
    ui_view_close(view);
}

/** @brief When speakers come or go, the slider grows or shrinks on its way, also from the middle of another one. */
static void a_slider_grows_softly(void) {
    control_scroll_bar state = LIST;
    ui_view *const view = opened(&state);
    state.seconds = 0.35;
    state.rows = 20;
    show(view, &state, 0.0F);
    check_top(view, NOW, HIGHEST);
    check_length(view, NOW, 58.0F);
    check_top(view, NOW + 0.35, HIGHEST);
    check_length(view, NOW + 0.35, 46.0F);
    const double between = NOW + 0.05;
    const float top = top_at(view, between);
    const float length = slider_of(view).place.h * stretch_at(view, between);
    CHECK(length > 46.0F && length < 58.0F, "on its way it is %g long", (double)length);
    state.rows = 10;
    state.position = 5.0F;
    CHECK(ui_view_update(view, &state, between), "a scroll bar was refused");
    check_top(view, between, top);
    check_length(view, between, length);
    check_top(view, between + 0.35, HIGHEST + 5.0F * ROW);
    check_length(view, between + 0.35, 58.0F);
    // A hand holds it at once with the length it has now
    const ui_press press = {.step = UI_PRESS_DOWN, .x = 18.0F, .y = top_at(view, between + 0.05) + 10.0F, .time = between + 0.05};
    state.position = ui_view_press(view, &press).value;
    CHECK(ui_view_update(view, &state, between + 0.05), "a scroll bar was refused");
    check_length(view, between + 0.05, 58.0F);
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

/** @brief The slider is painted anew only for another length, and only a focused one has a ring, all within the surface. */
static void a_scroll_bar_is_painted(void) {
    control_scroll_bar state = LIST;
    ui_view *const view = opened(&state);
    const uint32_t first = slider_of(view).picture;
    CHECK(ui_view_paint(view, CONTROL_SCROLL_BAR_SLIDER, SCALE, (uint8_t *)pixels), "the slider was refused");
    // A ridge in the middle: light above and shade below
    const int wide = ui_pixels_of(slider_of(view).place.w, SCALE);
    const uint32_t light = pixels[57 * wide + wide / 2] & 0xFFU;
    const uint32_t shade = pixels[58 * wide + wide / 2] & 0xFFU;
    CHECK(light > shade + 60U, "the ridge goes from %u to %u", light, shade);
    CHECK(ui_view_paint(view, CONTROL_SCROLL_BAR_AREA, SCALE, (uint8_t *)pixels), "the track was refused");
    state.metal = CONTROL_DARK;
    state.focused = true;
    show(view, &state, 3.0F);
    CHECK(slider_of(view).picture == first, "painted anew at another place");
    int count = 0;
    const ui_part *const parts = ui_view_parts(view, &count);
    CHECK(count == 3 && parts[2].name == CONTROL_SCROLL_BAR_RING && parts[2].place.x >= 0.0F, "%d parts", count);
    CHECK(ui_view_paint(view, CONTROL_SCROLL_BAR_RING, SCALE, (uint8_t *)pixels), "the ring was refused");
    state.rows = 7;
    show(view, &state, 0.0F);
    CHECK(slider_of(view).picture != first, "the old picture for another length");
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
    a_slider_shows_the_list();
    an_aid_hears_the_position();
    a_hand_drags_the_slider();
    a_click_turns_a_page();
    a_slider_glides();
    a_slider_grows_softly();
    a_changed_list_stays_in_the_hand();
    a_key_turns_the_list();
    a_scroll_bar_is_painted();
    an_impossible_scroll_bar_is_refused();
}
