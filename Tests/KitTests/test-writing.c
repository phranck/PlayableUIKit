/**
 * @file test-writing.c
 * @brief A line somebody writes: what a press on it means, what a hidden text shows, and the letters of the host in it.
 */
#include "check.h"
#include <controls/writing.h>
#include <math.h>
#include <string.h>

/** @brief Width of the field in these tests in points. */
#define WIDTH 120.0F
/** @brief Its height. */
#define HEIGHT 36.0F
/** @brief Height of a line. */
#define LINE 20.0F
/** @brief The time of the first state. */
#define NOW 100.0
/** @brief Two characters the font of these tests lacks. */
#define FOREIGN "\xE3\x81\x82\xE3\x81\x84"
/** @brief How wide the invented host makes each byte, in dots. */
#define HOST_COLUMNS 10

/**
 * @brief Host that draws a solid block for each byte.
 * @param host     not read
 * @param line     what to draw
 * @param columns  width of the grid
 * @param coverage receives the block
 * @return the columns of all bytes
 */
static int draw_block(void *host, const ui_letters_line *line, int columns, uint8_t *coverage) {
    (void)host;
    if (coverage != NULL) {
        memset(coverage, UINT8_MAX, (size_t)line->rows * (size_t)columns);
    }
    return HOST_COLUMNS * (int)line->length;
}

/** @brief The invented host. */
static const ui_letters BLOCKS = {draw_block, NULL, NULL};

/**
 * @brief A line somebody writes, with the mark behind its last character.
 * @param font  its font
 * @param text  its text
 * @param count its characters
 * @return the state
 */
static control_writing line_of(const ui_font *font, const char *text, int count) {
    return (control_writing){.type = {.font = font, .size = 16.0F, .line = LINE},
                             .text = text,
                             .width = WIDTH,
                             .height = HEIGHT,
                             .mark = count,
                             .anchor = count,
                             .active = true};
}

/**
 * @brief Where the mark stands for a state.
 * @param view  the line
 * @param state the state
 * @return its left edge in points, 0 when there is none
 */
static float mark_of(ui_view *view, const control_writing *state) {
    CHECK(ui_view_update(view, state, NOW), "a line was refused");
    return part_named(view, CONTROL_WRITING_MARK).place.x;
}

/**
 * @brief What a press on a line asks for.
 * @param view the line
 * @param step what happens
 * @param x    where
 * @return the action
 */
static ui_action pressed(ui_view *view, ui_press_step step, float x) {
    const ui_press press = {.step = step, .x = x, .y = 18.0F, .part = CONTROL_WRITING_FIELD, .time = NOW};
    return ui_view_press(view, &press);
}

/**
 * @brief A press means the closest place, one that moves on selects, and an aid writes on at the end.
 * @param font any font
 */
static void a_press_means_a_place(const ui_font *font) {
    ui_view *const view = ui_view_open(control_writing_kind(), NULL);
    control_writing state = line_of(font, "Ton an", 3);
    const float third = mark_of(view, &state);
    ui_action action = pressed(view, UI_PRESS_DOWN, third + 1.0F);
    CHECK(action.name == CONTROL_WRITING_PLACED && fabsf(action.value - 3.0F) < 0.1F, "it means %g", (double)action.value);
    CHECK(pressed(view, UI_PRESS_MOVED, third - 1.0F).name == UI_ACTION_NONE, "it selects nothing already");
    action = pressed(view, UI_PRESS_MOVED, 0.0F);
    CHECK(action.name == CONTROL_WRITING_EXTENDED && action.value < 0.1F, "it selects up to %g", (double)action.value);
    CHECK(pressed(view, UI_PRESS_UP, 0.0F).name == UI_ACTION_NONE, "it acts when it is lifted");
    CHECK(fabsf(pressed(view, UI_PRESS_DOWN, 119.0F).value - 6.0F) < 0.1F, "behind the text is no place");
    action = pressed(view, UI_PRESS_CHOSEN, 0.0F);
    CHECK(action.name == CONTROL_WRITING_PLACED && fabsf(action.value - 6.0F) < 0.1F, "an aid goes to %g", (double)action.value);
    state.locked = true;
    (void)mark_of(view, &state);
    CHECK(pressed(view, UI_PRESS_DOWN, third).name == UI_ACTION_NONE, "locked, it takes a press");
    ui_view_close(view);
}

/**
 * @brief A hidden text shows equal dots, whatever it is.
 * @param font any font
 */
static void a_password_shows_dots(const ui_font *font) {
    ui_view *const view = ui_view_open(control_writing_kind(), NULL);
    control_writing state = line_of(font, "WWWW", 4);
    const float open = mark_of(view, &state);
    state.hidden = true;
    const float hidden = mark_of(view, &state);
    const uint32_t picture = part_named(view, CONTROL_WRITING_TEXT).picture;
    CHECK(hidden < open - 5.0F, "hidden, it is as wide as before");
    state.text = "iäöi";
    CHECK(fabsf(mark_of(view, &state) - hidden) < 1e-4F, "another word is %g wide", (double)mark_of(view, &state));
    CHECK(part_named(view, CONTROL_WRITING_TEXT).picture == picture, "another word looks different");
    ui_view_close(view);
}

/**
 * @brief A text with characters of the host has its mark where the host says.
 * @param font any font without them
 */
static void letters_of_the_host_have_places(const ui_font *font) {
    ui_view *const view = ui_view_open(control_writing_kind(), &BLOCKS);
    control_writing state = line_of(font, "A" FOREIGN, 1);
    CHECK(fabsf(mark_of(view, &state) - 10.0F - 10.0F / 3.0F) < 0.01F, "behind the A it is at %g", (double)mark_of(view, &state));
    state.mark = 3;
    state.anchor = 3;
    CHECK(fabsf(mark_of(view, &state) - 10.0F - 70.0F / 3.0F) < 0.01F, "at the end it is at %g", (double)mark_of(view, &state));
    ui_view_close(view);
}

/**
 * @brief Lines nobody can show are refused.
 * @param font any font
 */
static void an_impossible_line_is_refused(const ui_font *font) {
    static char longest[CONTROL_WRITING_MOST + 2];
    memset(longest, 'a', sizeof longest - 1U);
    const control_writing good = line_of(font, "Ton", 3);
    control_writing wrong[] = {good, good, good, good, good, good};
    wrong[0].text = NULL;
    wrong[1].mark = 4;
    wrong[2].anchor = -1;
    wrong[3].width = 20.0F;
    wrong[4].height = LINE - 1.0F;
    wrong[5].text = longest;
    ui_view *const view = ui_view_open(control_writing_kind(), NULL);
    for (int index = 0; index < 6; index++) {
        CHECK(!ui_view_update(view, &wrong[index], NOW), "line %d was shown", index);
    }
    const control_writing empty = line_of(font, "", 0);
    CHECK(ui_view_update(view, &empty, NOW), "an empty line was refused");
    ui_view_close(view);
}

void test_writing(const char *assets) {
    ui_font *const font = open_font(assets, "inter.ttf");
    a_press_means_a_place(font);
    a_password_shows_dots(font);
    letters_of_the_host_have_places(font);
    an_impossible_line_is_refused(font);
    ui_font_close(font);
}
