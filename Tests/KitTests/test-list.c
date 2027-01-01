/**
 * @file test-list.c
 * @brief A list in a display: which lines are in sight, how they look, and what pointer, finger, wheel and keys do to them.
 */
#include "check.h"
#include <displays/list.h>
#include <math.h>
#include <string.h>

/** @brief Any time. */
#define NOW 100.0
/** @brief Columns of the list in these tests. */
#define COLUMNS 100
/** @brief Its rows, with room for three lines of either form. */
#define ROWS 68
/** @brief Width of the list in points. */
#define WIDTH (2 * COLUMNS + 10)
/** @brief Its height. */
#define HEIGHT (2 * ROWS + 10)
/** @brief Pixels per point. */
#define SCALE 2
/** @brief Pixels from one dot to the next. */
#define PITCH 4
/** @brief How many lines there are. */
#define LINES 10
/** @brief A height within the first, the second and the third line of two texts. */
#define FIRST_Y 30.0F
/** @brief See #FIRST_Y. */
#define SECOND_Y 75.0F
/** @brief See #FIRST_Y. */
#define THIRD_Y 120.0F
/** @brief A place on the texts, and one on the tools at the right edge. */
#define TEXT_X 80.0F
/** @brief See #TEXT_X. */
#define TOOL_X 188.0F

/** @brief Memory of a picture. Only one thread runs these tests. */
static uint32_t pixels[SCALE * SCALE * WIDTH * HEIGHT];
/** @brief The lines of the tests. */
static const display_list_line LINE = {.title = "A", .above = "B", .number = "7", .behind = "C"};

/** @brief A list with its view and its lines. */
typedef struct {
    ui_view *view;                  /**< @brief The view. */
    display_list state;             /**< @brief Its state. */
    display_list_line lines[LINES]; /**< @brief Its lines. */
} shown_list;

/**
 * @brief Shows a list again.
 * @param list the list
 * @param time when
 */
static void show(shown_list *list, double time) {
    list->state.lines = list->lines;
    CHECK(ui_view_update(list->view, &list->state, time), "a list was refused");
}

/**
 * @brief Opens a list with ten equal lines.
 * @param list    receives it
 * @param form    how its lines are made
 * @param present number of the line that is heard, or 0
 */
static void open_list(shown_list *list, display_list_form form, int present) {
    *list = (shown_list){.view = ui_view_open(display_list_kind(), NULL),
                         .state = {.pane = {.width = WIDTH, .height = HEIGHT},
                                   .form = form,
                                   .count = LINES,
                                   .present = present,
                                   .changes = form == DISPLAY_LIST_DOUBLE}};
    for (int index = 0; index < LINES; index++) {
        list->lines[index] = LINE;
    }
    show(list, NOW);
}

/**
 * @brief The index of the first line in sight.
 * @param list the list
 * @return its index, or -1 when there is none
 */
static int first_of(const shown_list *list) {
    int count = 0;
    const ui_part *const parts = ui_view_parts(list->view, &count);
    return count > DISPLAY_PANE_SHADE ? (int)(parts[DISPLAY_PANE_SHADE].name - DISPLAY_LIST_LINE) : -1;
}

/**
 * @brief Does something with pointer, finger or wheel, and shows the list again.
 * @param list  the list
 * @param press what happens
 * @return the action
 */
static ui_action point(shown_list *list, ui_press press) {
    press.time = press.time > 0.0 ? press.time : NOW;
    const ui_action action = ui_view_press(list->view, &press);
    show(list, press.time);
    return action;
}

/**
 * @brief Clicks at a place.
 * @param list the list
 * @param x    the place
 * @param y    the same downwards
 * @param time when
 * @return the action
 */
static ui_action click(shown_list *list, float x, float y, double time) {
    (void)point(list, (ui_press){.step = UI_PRESS_DOWN, .x = x, .y = y, .time = time});
    return point(list, (ui_press){.step = UI_PRESS_UP, .x = x, .y = y, .time = time});
}

/**
 * @brief Presses a key on the list.
 * @param list the list
 * @param step what the key asks for
 * @param part the list or a line
 * @return the action
 */
static ui_action key(shown_list *list, ui_press_step step, uint32_t part) {
    return point(list, (ui_press){.step = step, .part = part});
}

/**
 * @brief Whether an action means a line.
 * @param action the action
 * @param name   the action it should be
 * @param line   index of the line
 * @return true when it does
 */
static bool means(ui_action action, uint32_t name, int line) { return action.name == name && lroundf(action.value) == line; }

/**
 * @brief The color of a dot.
 * @param list   the list
 * @param column its column
 * @param row    its row
 * @return the color as 0xRRGGBB
 */
static uint32_t dot(const shown_list *list, int column, int row) {
    CHECK(ui_view_paint(list->view, DISPLAY_PANE_DOTS, (float)SCALE, (uint8_t *)pixels), "the dots were not painted");
    const int wide = ui_pixels_of((float)COLUMNS * 2.0F - 0.5F, (float)SCALE);
    return pixels[(size_t)(row * PITCH) * (size_t)wide + (size_t)(column * PITCH)] & 0xFFFFFFU;
}

/**
 * @brief Whether the text at the right edge of a line of one text has a light.
 * @param list the list
 * @param line its row in sight
 * @param tone the light
 * @return true when one of its dots does
 */
static bool ends_in(const shown_list *list, int line, display_tone tone) {
    const uint32_t color = display_color(DISPLAY_BLUE, tone);
    for (int row = 2 + 18 * line; row < 19 + 18 * line; row++) {
        for (int column = 88; column < 95; column++) {
            if (dot(list, column, row) == color) {
                return true;
            }
        }
    }
    return false;
}

/** @brief A list follows its present line and marks it, and its lines reach to the edges. */
static void a_list_follows_the_present_line(void) {
    shown_list list;
    open_list(&list, DISPLAY_LIST_SINGLE, 6);
    int count = 0;
    const ui_part *const parts = ui_view_parts(list.view, &count);
    CHECK(count == DISPLAY_PANE_SHADE + 3 && first_of(&list) == 4, "%d parts from line %d", count, first_of(&list));
    CHECK(parts[0].aid.role == UI_AID_LIST && parts[3].aid.role == UI_AID_CHOICE, "aids do not know a list");
    CHECK(parts[3].aid.value <= 0.0F && parts[4].aid.value >= 1.0F, "another line is heard");
    CHECK(parts[3].place.y <= 0.0F && parts[5].place.y + parts[5].place.h >= (float)HEIGHT, "a line ends at %g",
          (double)(parts[5].place.y + parts[5].place.h));
    list.state.present = 8;
    show(&list, NOW);
    CHECK(first_of(&list) == 6, "it stayed at line %d", first_of(&list));
    list.state.present = LINES;
    show(&list, NOW);
    CHECK(first_of(&list) == LINES - 3, "it ends at line %d", first_of(&list));
    ui_view_close(list.view);
}

/** @brief The present line lies on a lit ground that is brighter as far as it was heard. The lines before it are dim. */
static void the_present_line_is_lit(void) {
    shown_list list;
    open_list(&list, DISPLAY_LIST_SINGLE, 2);
    list.state.heard = 0.5F;
    show(&list, NOW);
    const uint32_t rest = display_color(DISPLAY_BLUE, DISPLAY_GHOST);
    CHECK(dot(&list, 2, 10) == rest && dot(&list, 2, 20) == rest, "a corner or another line is lit");
    CHECK(dot(&list, 2, 21) != rest && dot(&list, 2, 21) != dot(&list, 97, 21), "it was not heard at all");
    CHECK(dot(&list, 97, 21) != rest, "the rest of it is dark");
    CHECK(ends_in(&list, 0, DISPLAY_DIM), "a line before it is not dim");
    CHECK(ends_in(&list, 1, DISPLAY_PEAK), "it is not the brightest");
    CHECK(ends_in(&list, 2, DISPLAY_BRIGHT), "a line behind it is not bright");
    ui_view_close(list.view);
}

/** @brief A wheel moves the list by whole lines, and the list then stays there. */
static void a_wheel_scrolls(void) {
    shown_list list;
    open_list(&list, DISPLAY_LIST_SINGLE, 1);
    (void)point(&list, (ui_press){.step = UI_PRESS_NOTCHED, .x = TEXT_X, .y = FIRST_Y, .turn = 2.0F});
    CHECK(first_of(&list) == 2, "two notches lead to line %d", first_of(&list));
    (void)point(&list, (ui_press){.step = UI_PRESS_ROLLED, .x = TEXT_X, .y = FIRST_Y, .turn = 20.0F});
    CHECK(first_of(&list) == 2, "half a line leads to line %d", first_of(&list));
    (void)point(&list, (ui_press){.step = UI_PRESS_ROLLED, .x = TEXT_X, .y = FIRST_Y, .turn = 20.0F});
    CHECK(first_of(&list) == 3, "the other half leads to line %d", first_of(&list));
    list.state.present = 1 + LINES / 2;
    show(&list, NOW);
    CHECK(first_of(&list) == 3, "it follows the present line to %d", first_of(&list));
    (void)point(&list, (ui_press){.step = UI_PRESS_NOTCHED, .x = TEXT_X, .y = FIRST_Y, .turn = INFINITY});
    CHECK(first_of(&list) == LINES - 3, "it ends at line %d", first_of(&list));
    ui_view_close(list.view);
}

/** @brief The arrow keys begin at the present line, and the chosen line comes into sight. */
static void keys_choose_a_line(void) {
    shown_list list;
    open_list(&list, DISPLAY_LIST_SINGLE, 2);
    CHECK(means(key(&list, UI_PRESS_RAISED, DISPLAY_LIST_AREA), DISPLAY_LIST_SELECTED, 2), "down leads elsewhere");
    CHECK(means(key(&list, UI_PRESS_LOWERED, DISPLAY_LIST_AREA), DISPLAY_LIST_SELECTED, 0), "up leads elsewhere");
    CHECK(means(key(&list, UI_PRESS_MOST, DISPLAY_LIST_AREA), DISPLAY_LIST_SELECTED, LINES - 1), "the end is elsewhere");
    CHECK(key(&list, UI_PRESS_CHOSEN, DISPLAY_LIST_AREA).name == UI_ACTION_NONE, "no line is chosen and one was used");
    list.state.chosen = LINES;
    show(&list, NOW);
    CHECK(first_of(&list) == LINES - 3, "the chosen line is out of sight behind %d", first_of(&list));
    CHECK(dot(&list, 2, 38) == display_color(DISPLAY_BLUE, DISPLAY_NORMAL), "it has no frame");
    CHECK(means(key(&list, UI_PRESS_CHOSEN, DISPLAY_LIST_AREA), DISPLAY_LIST_USED, LINES - 1), "another line was used");
    CHECK(means(key(&list, UI_PRESS_CHOSEN, DISPLAY_LIST_LINE + 8U), DISPLAY_LIST_USED, 8), "an aid used another line");
    ui_view_close(list.view);
}

/** @brief A finger scrolls the list and uses a line with one touch. */
static void a_finger_scrolls_and_uses(void) {
    shown_list list;
    open_list(&list, DISPLAY_LIST_SINGLE, 0);
    list.state.touched = true;
    list.state.twice = 0.5;
    show(&list, NOW);
    (void)point(&list, (ui_press){.step = UI_PRESS_DOWN, .x = TEXT_X, .y = 120.0F});
    (void)point(&list, (ui_press){.step = UI_PRESS_MOVED, .x = TEXT_X, .y = 115.0F});
    CHECK(first_of(&list) == 0, "a trembling finger scrolled to line %d", first_of(&list));
    (void)point(&list, (ui_press){.step = UI_PRESS_MOVED, .x = TEXT_X, .y = 40.0F});
    CHECK(first_of(&list) == 2, "it scrolled to line %d", first_of(&list));
    CHECK(point(&list, (ui_press){.step = UI_PRESS_UP, .x = TEXT_X, .y = 40.0F}).name == UI_ACTION_NONE, "it used a line");
    CHECK(means(click(&list, TEXT_X, 60.0F, NOW), DISPLAY_LIST_USED, 3), "a touch used another line");
    ui_view_close(list.view);
}

/** @brief A pointer lights a line and shows its tools. Two clicks use it. */
static void a_pointer_lights_and_uses(void) {
    shown_list list;
    open_list(&list, DISPLAY_LIST_DOUBLE, 0);
    list.state.twice = 0.5;
    const uint32_t rest = display_color(DISPLAY_BLUE, DISPLAY_GHOST);
    (void)point(&list, (ui_press){.step = UI_PRESS_OVER, .x = TEXT_X, .y = SECOND_Y});
    CHECK(dot(&list, 50, 24) != rest && dot(&list, 50, 2) == rest, "another line is lit");
    CHECK(dot(&list, 5, 31) == display_color(DISPLAY_BLUE, DISPLAY_NORMAL), "it has no grip");
    CHECK(click(&list, TEXT_X, SECOND_Y, NOW).name == UI_ACTION_NONE, "one click is enough");
    CHECK(means(click(&list, TEXT_X, SECOND_Y, NOW + 0.3), DISPLAY_LIST_USED, 1), "two clicks do nothing");
    CHECK(click(&list, TEXT_X, SECOND_Y, NOW + 0.4).name == UI_ACTION_NONE, "a third one is a second one");
    ui_view_close(list.view);
}

/** @brief One click on the cross removes a line, and one on the word that takes its place brings it back. Its light goes with the
 * pointer. */
static void a_line_goes_and_comes_back(void) {
    shown_list list;
    open_list(&list, DISPLAY_LIST_DOUBLE, 0);
    list.state.twice = 0.5;
    const uint32_t rest = display_color(DISPLAY_BLUE, DISPLAY_GHOST);
    (void)point(&list, (ui_press){.step = UI_PRESS_OVER, .x = TEXT_X, .y = SECOND_Y});
    CHECK(means(click(&list, TOOL_X, SECOND_Y, NOW + 2.0), DISPLAY_LIST_DISCARDED, 1), "the cross does nothing");
    list.lines[1].removed = true;
    CHECK(click(&list, TOOL_X, SECOND_Y, NOW + 2.1).name == UI_ACTION_NONE, "the second click brought it back");
    CHECK(means(click(&list, TOOL_X, SECOND_Y, NOW + 4.0), DISPLAY_LIST_USED, 1), "it does not come back");
    (void)point(&list, (ui_press){.step = UI_PRESS_AWAY, .time = NOW + 4.0});
    CHECK(dot(&list, 50, 24) == rest, "it is lit without a pointer");
    ui_view_close(list.view);
}

/** @brief A pointer carries a line to another place, and the list goes on at its edge. */
static void a_line_is_carried(void) {
    shown_list list;
    open_list(&list, DISPLAY_LIST_DOUBLE, 0);
    (void)point(&list, (ui_press){.step = UI_PRESS_DOWN, .x = TEXT_X, .y = FIRST_Y});
    (void)point(&list, (ui_press){.step = UI_PRESS_MOVED, .x = TEXT_X, .y = SECOND_Y});
    int count = 0;
    const ui_part *parts = ui_view_parts(list.view, &count);
    CHECK(parts[3].name == DISPLAY_LIST_LINE + 1U && parts[4].name == DISPLAY_LIST_LINE, "it is shown elsewhere");
    CHECK(dot(&list, 50, 24) == display_color(DISPLAY_BLUE, DISPLAY_BRIGHT), "it is not bright");
    CHECK(isinf(ui_view_next(list.view)), "the list goes on by itself");
    (void)point(&list, (ui_press){.step = UI_PRESS_MOVED, .x = TEXT_X, .y = (float)HEIGHT - 2.0F});
    const double next = ui_view_next(list.view);
    CHECK(fabs(next - NOW - 0.15) < 0.001, "it goes on at %g", next);
    show(&list, next);
    show(&list, ui_view_next(list.view));
    const ui_action moved =
        point(&list, (ui_press){.step = UI_PRESS_UP, .x = TEXT_X, .y = (float)HEIGHT - 2.0F, .time = NOW + 1.0});
    const display_list_move move = display_list_move_of(moved.value);
    CHECK(moved.name == DISPLAY_LIST_MOVED && move.from == 0 && move.to == 4, "it moved from %d to %d", move.from, move.to);
    CHECK(first_of(&list) == 2, "the list is at line %d", first_of(&list));
    ui_view_close(list.view);
}

/** @brief A press the system takes away or that lost its line moves and uses nothing. */
static void a_lost_press_does_nothing(void) {
    shown_list list;
    open_list(&list, DISPLAY_LIST_DOUBLE, 0);
    (void)point(&list, (ui_press){.step = UI_PRESS_DOWN, .x = TEXT_X, .y = FIRST_Y});
    (void)point(&list, (ui_press){.step = UI_PRESS_MOVED, .x = TEXT_X, .y = THIRD_Y});
    (void)point(&list, (ui_press){.step = UI_PRESS_CANCELED, .x = TEXT_X, .y = THIRD_Y});
    CHECK(first_of(&list) == 0, "the lines stayed mixed up from %d", first_of(&list));
    (void)point(&list, (ui_press){.step = UI_PRESS_DOWN, .x = TEXT_X, .y = FIRST_Y});
    list.state.count--;
    show(&list, NOW);
    CHECK(point(&list, (ui_press){.step = UI_PRESS_UP, .x = TEXT_X, .y = FIRST_Y}).name == UI_ACTION_NONE,
          "another line was used");
    ui_view_close(list.view);
}

/** @brief A finger carries a line by its grip only, which always shows. */
static void a_finger_carries_by_the_grip(void) {
    shown_list list;
    open_list(&list, DISPLAY_LIST_DOUBLE, 0);
    list.state.touched = true;
    show(&list, NOW);
    CHECK(dot(&list, 86, 10) == display_color(DISPLAY_BLUE, DISPLAY_DIM), "the grip does not show");
    CHECK(click(&list, TOOL_X, FIRST_Y, NOW).name == UI_ACTION_NONE, "the grip uses a line");
    (void)point(&list, (ui_press){.step = UI_PRESS_DOWN, .x = TOOL_X, .y = FIRST_Y});
    (void)point(&list, (ui_press){.step = UI_PRESS_MOVED, .x = TOOL_X, .y = THIRD_Y});
    const ui_action moved = point(&list, (ui_press){.step = UI_PRESS_UP, .x = TOOL_X, .y = THIRD_Y});
    CHECK(moved.name == DISPLAY_LIST_MOVED && display_list_move_of(moved.value).to == 2, "it moved to %d",
          display_list_move_of(moved.value).to);
    (void)point(&list, (ui_press){.step = UI_PRESS_DOWN, .x = TEXT_X, .y = THIRD_Y});
    (void)point(&list, (ui_press){.step = UI_PRESS_MOVED, .x = TEXT_X, .y = FIRST_Y});
    CHECK(first_of(&list) == 2, "beside the grip it scrolls to line %d", first_of(&list));
    ui_view_close(list.view);
}

/** @brief A list without a line shows its words. */
static void an_empty_list_has_words(void) {
    shown_list list;
    open_list(&list, DISPLAY_LIST_DOUBLE, 0);
    list.state.count = 0;
    show(&list, NOW);
    const uint32_t before = ui_view_parts(list.view, &(int){0})[1].picture;
    CHECK(first_of(&list) == -1, "it has line %d", first_of(&list));
    list.state.empty = "Nothing";
    show(&list, NOW);
    CHECK(ui_view_parts(list.view, &(int){0})[1].picture != before, "it says nothing");
    CHECK(click(&list, TEXT_X, FIRST_Y, NOW).name == UI_ACTION_NONE, "a line that is not there was used");
    CHECK(key(&list, UI_PRESS_RAISED, DISPLAY_LIST_AREA).name == UI_ACTION_NONE, "a key chose a line that is not there");
    ui_view_close(list.view);
}

/** @brief Lists nobody can show are refused. */
static void an_impossible_list_is_refused(void) {
    const display_list_line nameless = {0};
    const display_list good = {.pane = {.width = WIDTH, .height = HEIGHT}, .lines = &LINE, .count = 1};
    display_list states[] = {good, good, good, good, good, good, good, good};
    states[0].lines = NULL;
    states[1].lines = &nameless;
    states[2].present = 2;
    states[3].chosen = -1;
    states[4].heard = NAN;
    states[5].twice = -1.0;
    states[6].pane.height = 40.0F;
    memset(&states[7].form, 0x11, sizeof states[7].form);
    ui_view *const view = ui_view_open(display_list_kind(), NULL);
    CHECK(ui_view_update(view, &good, NOW), "a good list was refused");
    for (int index = 0; index < 8; index++) {
        CHECK(!ui_view_update(view, &states[index], NOW), "list %d was shown", index);
    }
    ui_view_close(view);
}

void test_list(void) {
    a_list_follows_the_present_line();
    the_present_line_is_lit();
    a_wheel_scrolls();
    keys_choose_a_line();
    a_finger_scrolls_and_uses();
    a_pointer_lights_and_uses();
    a_line_goes_and_comes_back();
    a_line_is_carried();
    a_lost_press_does_nothing();
    a_finger_carries_by_the_grip();
    an_empty_list_has_words();
    an_impossible_list_is_refused();
}
