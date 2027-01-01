/**
 * @file test-screen.c
 * @brief A finished display: its glass, its texts on one line and on several, and the ones that run.
 */
#include "check.h"
#include <displays/screen.h>
#include <math.h>
#include <string.h>

/** @brief Any time. */
#define NOW 100.0
/** @brief Columns of the screen in these tests. */
#define COLUMNS 40
/** @brief Its rows. */
#define ROWS 30
/** @brief Width of the screen in points, which are the pixels as well. */
#define WIDTH (2 * COLUMNS + 10)
/** @brief Its height. */
#define HEIGHT (2 * ROWS + 10)
/** @brief Pixels per point. A dot then has three pixels and a gap one. */
#define SCALE 2.0F
/** @brief Pixels from one dot to the next. */
#define PITCH 4
/** @brief How much two places may differ, in points. */
#define EXACT 0.001F
/** @brief Lit dots of the letter A, whose pattern is in test-display.c. */
#define LETTER_DOTS 18
/** @brief Letters in one line that fit into the screen. */
#define FITTING "ABCDEF"
/** @brief Letters that do not. */
#define ENDLESS "ABCDEFGHI"

/** @brief Memory of a picture. Only one thread runs these tests. */
static uint32_t pixels[4 * WIDTH * HEIGHT];

/**
 * @brief A text over the whole width of the screen.
 * @param words the words
 * @return the text
 */
static display_text text_of(const char *words) {
    return (display_text){.text = words, .line = {.length = COLUMNS}, .lettering = {.tone = DISPLAY_NORMAL}};
}

/**
 * @brief A screen with one text.
 * @param text the text
 * @return its state
 */
static display_screen screen_of(const display_text *text) {
    return (display_screen){.pane = {.width = WIDTH, .height = HEIGHT}, .texts = text, .count = 1};
}

/**
 * @brief A part of a screen.
 * @param view the screen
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
 * @brief Counts the lit dots in some rows of a part.
 * @param view  the screen
 * @param name  name of the part
 * @param first the first row
 * @param count number of rows
 * @return the dots
 */
static int lit_dots(const ui_view *view, uint32_t name, int first, int count) {
    CHECK(ui_view_paint(view, name, SCALE, (uint8_t *)pixels), "part %u was not painted", (unsigned)name);
    const int wide = ui_pixels_of(part_of(view, name).place.w, SCALE);
    const uint32_t light = 0xFF000000U | display_color(DISPLAY_BLUE, DISPLAY_NORMAL);
    int lit = 0;
    for (int row = first; row < first + count; row++) {
        for (int column = 0; column < wide; column += PITCH) {
            lit += pixels[(size_t)(row * PITCH) * (size_t)wide + (size_t)column] == light ? 1 : 0;
        }
    }
    return lit;
}

/** @brief A pane has as many whole dots as fit, in its middle and on whole points. */
static void a_pane_holds_whole_dots(void) {
    const display_pane pane = {.width = WIDTH + 1.5F, .height = HEIGHT};
    CHECK(display_pane_columns(&pane) == COLUMNS && display_pane_rows(&pane) == ROWS, "it has %d by %d dots",
          display_pane_columns(&pane), display_pane_rows(&pane));
    const display_text text = text_of("A");
    display_screen state = screen_of(&text);
    state.spoken = true;
    ui_view *const view = ui_view_open(display_screen_kind(), NULL);
    CHECK(ui_view_update(view, &state, NOW), "a screen was refused");
    const ui_part dots = part_of(view, DISPLAY_PANE_DOTS);
    CHECK(fabsf(dots.place.x - DISPLAY_PAD) < EXACT && fabsf(dots.place.w - 79.5F) < EXACT, "the dots begin at %g",
          (double)dots.place.x);
    CHECK(part_of(view, DISPLAY_PANE_FRAME).aid.role == UI_AID_TEXT, "aids do not read it");
    CHECK(isinf(ui_view_next(view)), "a text that rests changes at %g", ui_view_next(view));
    ui_view_close(view);
}

/** @brief Only another look gives the dots another picture. */
static void a_picture_stays_while_nothing_changes(void) {
    display_text text = text_of("A");
    display_screen state = screen_of(&text);
    ui_view *const view = ui_view_open(display_screen_kind(), NULL);
    CHECK(ui_view_update(view, &state, NOW), "a screen was refused");
    const uint32_t first = part_of(view, DISPLAY_PANE_DOTS).picture;
    const uint32_t frame = part_of(view, DISPLAY_PANE_FRAME).picture;
    CHECK(lit_dots(view, DISPLAY_PANE_DOTS, 0, ROWS) == LETTER_DOTS, "%d dots", lit_dots(view, DISPLAY_PANE_DOTS, 0, ROWS));
    CHECK(ui_view_update(view, &state, NOW + 1.0) && part_of(view, DISPLAY_PANE_DOTS).picture == first, "it was painted anew");
    text.lettering.tone = DISPLAY_BRIGHT;
    CHECK(ui_view_update(view, &state, NOW + 1.0) && part_of(view, DISPLAY_PANE_DOTS).picture != first, "it stayed dark");
    state.pane.phosphor = DISPLAY_AMBER;
    const uint32_t bright = part_of(view, DISPLAY_PANE_DOTS).picture;
    CHECK(ui_view_update(view, &state, NOW + 1.0) && part_of(view, DISPLAY_PANE_DOTS).picture != bright, "it stayed blue");
    CHECK(part_of(view, DISPLAY_PANE_FRAME).picture == frame, "its frame was painted anew");
    ui_view_close(view);
}

/** @brief A text breaks at its blanks, and its last line ends in an ellipsis. */
static void a_text_breaks_into_lines(void) {
    display_text text = text_of("A A A " FITTING " " FITTING " A");
    text.lines = 3;
    display_screen state = screen_of(&text);
    ui_view *const view = ui_view_open(display_screen_kind(), NULL);
    CHECK(ui_view_update(view, &state, NOW), "a text with three lines was refused");
    CHECK(lit_dots(view, DISPLAY_PANE_DOTS, 0, 9) == 3 * LETTER_DOTS, "the first line has %d dots",
          lit_dots(view, DISPLAY_PANE_DOTS, 0, 9));
    CHECK(lit_dots(view, DISPLAY_PANE_DOTS, 9, 1) == 0, "no row is empty between the lines");
    const int second = lit_dots(view, DISPLAY_PANE_DOTS, 10, 9);
    const int third = lit_dots(view, DISPLAY_PANE_DOTS, 20, 9);
    CHECK(second > 3 * LETTER_DOTS && third > 0 && third < second, "the lines have %d and %d dots", second, third);
    text.text = "A";
    CHECK(ui_view_update(view, &state, NOW), "a short text was refused");
    CHECK(lit_dots(view, DISPLAY_PANE_DOTS, 10, ROWS - 10) == 0, "a short text has a second line");
    ui_view_close(view);
}

/** @brief A long text runs as a part of its own, and tells when it goes on. */
static void a_long_text_runs(void) {
    display_text text = text_of(ENDLESS);
    text.row = 5;
    const display_screen state = screen_of(&text);
    ui_view *const view = ui_view_open(display_screen_kind(), NULL);
    CHECK(ui_view_update(view, &state, NOW), "a long text was refused");
    const ui_part resting = part_of(view, DISPLAY_SCREEN_TEXT);
    const uint32_t behind = part_of(view, DISPLAY_PANE_DOTS).picture;
    CHECK(fabsf(resting.place.y - 15.0F) < EXACT && fabsf(resting.place.h - 17.5F) < EXACT, "it lies at %g",
          (double)resting.place.y);
    CHECK(lit_dots(view, DISPLAY_PANE_DOTS, 0, ROWS) == 0, "it is not a part of its own");
    const double step = ui_view_next(view);
    CHECK(fabs(step - NOW - 2.5) < 0.01, "it runs at %g", step);
    CHECK(ui_view_update(view, &state, step) && part_of(view, DISPLAY_SCREEN_TEXT).picture != resting.picture,
          "it stays where it was");
    CHECK(part_of(view, DISPLAY_PANE_DOTS).picture == behind, "everything was painted anew");
    CHECK(ui_view_next(view) > step + 0.04, "the next step comes at %g", ui_view_next(view));
    ui_view_close(view);
}

/** @brief Another light leaves a text where it runs, and a still one ends in an ellipsis. */
static void a_text_runs_on_in_another_light(void) {
    display_text text = text_of(ENDLESS);
    const display_screen state = screen_of(&text);
    ui_view *const view = ui_view_open(display_screen_kind(), NULL);
    CHECK(ui_view_update(view, &state, NOW), "a long text was refused");
    const double step = ui_view_next(view);
    text.lettering.tone = DISPLAY_BRIGHT;
    CHECK(ui_view_update(view, &state, step), "another light was refused");
    CHECK(fabs(ui_view_next(view) - step - 1.0 / 22.0) < 0.001, "it began anew and goes on at %g", ui_view_next(view));
    text.line.still = true;
    CHECK(ui_view_update(view, &state, step) && isinf(ui_view_next(view)), "a still text runs");
    CHECK(part_of(view, DISPLAY_SCREEN_TEXT).name == UI_PART_NONE, "a still text is a part");
    ui_view_close(view);
}

/** @brief A text that comes back after another light has the new one. */
static void a_text_comes_back_in_the_present_light(void) {
    const display_text text = text_of("A");
    display_screen state = screen_of(&text);
    state.pane.phosphor = DISPLAY_AMBER;
    ui_view *const view = ui_view_open(display_screen_kind(), NULL);
    CHECK(ui_view_update(view, &state, NOW), "a screen was refused");
    state.count = 0;
    state.pane.phosphor = DISPLAY_BLUE;
    CHECK(ui_view_update(view, &state, NOW) && lit_dots(view, DISPLAY_PANE_DOTS, 0, ROWS) == 0, "an empty screen has light");
    state.count = 1;
    CHECK(ui_view_update(view, &state, NOW) && lit_dots(view, DISPLAY_PANE_DOTS, 0, ROWS) == LETTER_DOTS, "it is not blue");
    ui_view_close(view);
}

/** @brief What a host draws itself lies below the texts. */
static void a_drawing_lies_below_the_texts(void) {
    display *const drawing = display_open(COLUMNS, ROWS, DISPLAY_BLUE);
    display_light(drawing, (display_area){0, 20, 7, 1}, DISPLAY_NORMAL, 1.0);
    const display_text text = text_of("A");
    display_screen state = screen_of(&text);
    state.drawing = drawing;
    ui_view *const view = ui_view_open(display_screen_kind(), NULL);
    CHECK(ui_view_update(view, &state, NOW), "a drawing was refused");
    display_close(drawing);
    CHECK(lit_dots(view, DISPLAY_PANE_DOTS, 0, ROWS) == LETTER_DOTS + 7, "%d dots", lit_dots(view, DISPLAY_PANE_DOTS, 0, ROWS));
    ui_view_close(view);
}

/** @brief Screens nobody can show are refused. */
static void an_impossible_screen_is_refused(void) {
    const display_text good = text_of("A");
    display_text texts[] = {good, good, good, good, good, good};
    texts[0].text = NULL;
    texts[1].line.length = 0;
    texts[2].lines = DISPLAY_SCREEN_LINES + 1;
    texts[3].column = DISPLAY_LONGEST + 1;
    texts[4].lines = 2;
    texts[4].line.down = true;
    memset(&texts[5].lettering.face, 0x11, sizeof texts[5].lettering.face);
    ui_view *const view = ui_view_open(display_screen_kind(), NULL);
    for (int index = 0; index < 6; index++) {
        const display_screen state = screen_of(&texts[index]);
        CHECK(!ui_view_update(view, &state, NOW), "text %d was shown", index);
    }
    const display_screen usual = screen_of(&good);
    display_screen screens[] = {usual, usual, usual};
    screens[0].pane.width = 2.0F * DISPLAY_PAD;
    screens[1].pane.height = NAN;
    screens[2].texts = NULL;
    for (int index = 0; index < 3; index++) {
        CHECK(!ui_view_update(view, &screens[index], NOW), "screen %d was shown", index);
    }
    ui_view_close(view);
}

void test_screen(void) {
    a_pane_holds_whole_dots();
    a_picture_stays_while_nothing_changes();
    a_text_breaks_into_lines();
    a_long_text_runs();
    a_text_runs_on_in_another_light();
    a_text_comes_back_in_the_present_light();
    a_drawing_lies_below_the_texts();
    an_impossible_screen_is_refused();
}
