/**
 * @file test-writing.c
 * @brief A line somebody writes: its text, its mark and its selection, how it moves, and what a press on it means.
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
 * @brief Finds a part.
 * @param view the line
 * @param name name of the part
 * @return the part, all 0 when it is not there
 */
static ui_part part_of(const ui_view *view, uint32_t name) {
    int count = 0;
    const ui_part *const parts = ui_view_parts(view, &count);
    for (int index = 0; index < count; index++) {
        if (parts[index].name == name) {
            return parts[index];
        }
    }
    return (ui_part){0};
}

/**
 * @brief Where the mark stands for a state.
 * @param view  the line
 * @param state the state
 * @return its left edge in points, 0 when there is none
 */
static float mark_of(ui_view *view, const control_writing *state) {
    CHECK(ui_view_update(view, state, NOW), "a line was refused");
    return part_of(view, CONTROL_WRITING_MARK).place.x;
}

/**
 * @brief The mark stands before, between or behind the characters, and only for whoever writes.
 * @param font any font
 */
static void the_mark_stands_between_characters(const ui_font *font) {
    ui_view *const view = ui_view_open(control_writing_kind(), NULL);
    control_writing state = line_of(font, "Ton an", 0);
    CHECK(fabsf(mark_of(view, &state) - CONTROL_WRITING_MARGIN) < 1e-4F, "it begins at %g", (double)mark_of(view, &state));
    float before = CONTROL_WRITING_MARGIN;
    for (int index = 1; index <= 6; index++) {
        state.mark = index;
        state.anchor = index;
        const float place = mark_of(view, &state);
        CHECK(place > before + 1.0F, "place %d is %g behind %g", index, (double)place, (double)before);
        before = place;
    }
    const ui_part mark = part_of(view, CONTROL_WRITING_MARK);
    CHECK(mark.course != NULL && mark.course->repeats, "it does not blink");
    state.still = true;
    CHECK(mark_of(view, &state) > 0.0F && part_of(view, CONTROL_WRITING_MARK).course == NULL, "it blinks for nobody");
    state.active = false;
    CHECK(mark_of(view, &state) == 0.0F, "it stands where nobody writes");
    ui_view_close(view);
}

/**
 * @brief A long text moves only as far as the mark needs, and shows its beginning again when nobody writes.
 * @param font any font
 */
static void a_long_text_follows_the_mark(const ui_font *font) {
    ui_view *const view = ui_view_open(control_writing_kind(), NULL);
    control_writing state = line_of(font, "jemand@irgendwo-im-netz.example", 31);
    const float end = mark_of(view, &state);
    CHECK(end < WIDTH - CONTROL_WRITING_MARGIN && end > WIDTH - 20.0F, "the mark is at %g", (double)end);
    const uint32_t moved = part_of(view, CONTROL_WRITING_TEXT).picture;
    state.mark = 30;
    state.anchor = 30;
    CHECK(mark_of(view, &state) < end, "the mark stays at %g", (double)end);
    CHECK(part_of(view, CONTROL_WRITING_TEXT).picture == moved, "the text moved although the mark was in sight");
    state.mark = 0;
    state.anchor = 0;
    CHECK(fabsf(mark_of(view, &state) - CONTROL_WRITING_MARGIN) < 1e-4F, "its beginning is out of sight");
    state.mark = 31;
    state.anchor = 31;
    (void)mark_of(view, &state);
    const uint32_t at_end = part_of(view, CONTROL_WRITING_TEXT).picture;
    state.active = false;
    (void)mark_of(view, &state);
    CHECK(part_of(view, CONTROL_WRITING_TEXT).picture != at_end, "it still shows its end");
    ui_view_close(view);
}

/**
 * @brief Selected characters have a ground, which ends at the edge of the field, and then there is no mark.
 * @param font any font
 */
static void a_selection_has_a_ground(const ui_font *font) {
    ui_view *const view = ui_view_open(control_writing_kind(), NULL);
    control_writing state = line_of(font, "jemand@irgendwo-im-netz.example", 0);
    state.anchor = 3;
    CHECK(mark_of(view, &state) == 0.0F, "there is a mark beside a selection");
    const ui_rect some = part_of(view, CONTROL_WRITING_SELECTION).place;
    CHECK(fabsf(some.x - CONTROL_WRITING_MARGIN) < 1e-4F && some.w > 10.0F && some.w < 60.0F, "it is %g wide", (double)some.w);
    state.anchor = 31;
    (void)mark_of(view, &state);
    const ui_rect all = part_of(view, CONTROL_WRITING_SELECTION).place;
    CHECK(fabsf(all.w - WIDTH + 2.0F * CONTROL_WRITING_MARGIN) < 1e-4F, "all of it is %g wide", (double)all.w);
    uint32_t pixels[240 * 40] = {0};
    CHECK(ui_view_paint(view, CONTROL_WRITING_SELECTION, 1.0F, (uint8_t *)pixels), "its ground was not painted");
    CHECK(pixels[0] >> 24U == 89U, "its ground is 0x%08X", (unsigned)pixels[0]);
    ui_view_close(view);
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
    const uint32_t picture = part_of(view, CONTROL_WRITING_TEXT).picture;
    CHECK(hidden < open - 5.0F, "hidden, it is as wide as before");
    state.text = "iäöi";
    CHECK(fabsf(mark_of(view, &state) - hidden) < 1e-4F, "another word is %g wide", (double)mark_of(view, &state));
    CHECK(part_of(view, CONTROL_WRITING_TEXT).picture == picture, "another word looks different");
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
    the_mark_stands_between_characters(font);
    a_long_text_follows_the_mark(font);
    a_selection_has_a_ground(font);
    a_press_means_a_place(font);
    a_password_shows_dots(font);
    letters_of_the_host_have_places(font);
    an_impossible_line_is_refused(font);
    ui_font_close(font);
}
