/**
 * @file test-screen.c
 * @brief A finished display: which of its pictures change, how an analyzer comes and goes, and what is refused.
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

/** @brief Only another look gives the dots another picture. */
static void a_picture_stays_while_nothing_changes(void) {
    display_text text = text_of("A");
    display_screen state = screen_of(&text);
    ui_view *const view = ui_view_open(display_screen_kind(), NULL);
    CHECK(ui_view_update(view, &state, NOW), "a screen was refused");
    const uint32_t first = part_named(view, DISPLAY_PANE_DOTS).picture;
    const uint32_t frame = part_named(view, DISPLAY_PANE_FRAME).picture;
    CHECK(ui_view_update(view, &state, NOW + 1.0) && part_named(view, DISPLAY_PANE_DOTS).picture == first, "it was painted anew");
    text.lettering.tone = DISPLAY_BRIGHT;
    CHECK(ui_view_update(view, &state, NOW + 1.0) && part_named(view, DISPLAY_PANE_DOTS).picture != first, "it stayed dark");
    state.pane.phosphor = DISPLAY_AMBER;
    const uint32_t bright = part_named(view, DISPLAY_PANE_DOTS).picture;
    CHECK(ui_view_update(view, &state, NOW + 1.0) && part_named(view, DISPLAY_PANE_DOTS).picture != bright, "it stayed blue");
    CHECK(part_named(view, DISPLAY_PANE_FRAME).picture == frame, "its frame was painted anew");
    ui_view_close(view);
}

/**
 * @brief A screen with bars that leave two dots free at every edge.
 * @param analyzer the bars, whose area is set
 * @return its state
 */
static display_screen screen_with(display_analyzer *analyzer) {
    analyzer->area = (display_area){2, 2, COLUMNS - 4, ROWS - 4};
    return (display_screen){.pane = {.width = WIDTH, .height = HEIGHT}, .analyzer = analyzer};
}

/** @brief Only the picture of the bars changes with the sound. */
static void only_bars_change_with_the_sound(void) {
    display_levels levels = {.count = 1, .bands = {0.5F}, .peaks = {0.5F}};
    display_analyzer analyzer = {.levels = &levels};
    const display_screen state = screen_with(&analyzer);
    ui_view *const view = ui_view_open(display_screen_kind(), NULL);
    CHECK(ui_view_update(view, &state, NOW), "an analyzer was refused");
    const ui_part bars = part_named(view, DISPLAY_SCREEN_ANALYZER_BARS);
    const uint32_t field = part_named(view, DISPLAY_SCREEN_ANALYZER_FIELD).picture;
    CHECK(ui_view_update(view, &state, NOW) && part_named(view, bars.name).picture == bars.picture, "they were painted anew");
    levels.bands[0] = 1.0F;
    CHECK(ui_view_update(view, &state, NOW) && part_named(view, bars.name).picture != bars.picture, "they stay low");
    CHECK(part_named(view, DISPLAY_SCREEN_ANALYZER_FIELD).picture == field, "the unlit dots were painted anew");
    ui_view_close(view);
}

/** @brief An analyzer leaves the screen without a trace, and comes back whole. */
static void an_analyzer_comes_and_goes(void) {
    const display_levels levels[] = {{.count = DISPLAY_CHANNEL_BANDS}, {.count = DISPLAY_CHANNEL_BANDS}};
    display_analyzer analyzer = {.channels = levels, .dimmed = true};
    display_screen state = screen_with(&analyzer);
    ui_view *const view = ui_view_open(display_screen_kind(), NULL);
    CHECK(ui_view_update(view, &state, NOW), "an analyzer of two channels was refused");
    const uint32_t before = part_named(view, DISPLAY_SCREEN_ANALYZER_BARS).picture;
    state.analyzer = NULL;
    CHECK(ui_view_update(view, &state, NOW) && part_named(view, DISPLAY_SCREEN_ANALYZER_BARS).name == UI_PART_NONE, "it stays");
    analyzer.dimmed = false;
    state.analyzer = &analyzer;
    CHECK(ui_view_update(view, &state, NOW + 1.0), "it does not come back");
    const ui_part bars = part_named(view, DISPLAY_SCREEN_ANALYZER_BARS);
    CHECK(bars.picture > before && bars.course == NULL, "it comes back with the old picture or light");
    ui_view_close(view);
}

/** @brief An analyzer without levels or beside the glass is refused. */
static void an_impossible_analyzer_is_refused(void) {
    const display_levels good = {.count = 1};
    const display_levels none = {.count = 0};
    ui_view *const view = ui_view_open(display_screen_kind(), NULL);
    for (int index = 0; index < 6; index++) {
        display_analyzer analyzer = {.levels = &good};
        const display_screen state = screen_with(&analyzer);
        if (index < 2) {
            analyzer.levels = index == 0 ? NULL : &none;
        }
        analyzer.area.columns = index == 2 ? 2 : analyzer.area.columns;
        analyzer.area.column = index == 3 ? 5 : analyzer.area.column;
        analyzer.area.row = index == 4 ? -1 : analyzer.area.row;
        analyzer.area.rows = index == 5 ? 1 : analyzer.area.rows;
        CHECK(!ui_view_update(view, &state, NOW), "analyzer %d was shown", index);
    }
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
    a_picture_stays_while_nothing_changes();
    only_bars_change_with_the_sound();
    an_analyzer_comes_and_goes();
    an_impossible_analyzer_is_refused();
    an_impossible_screen_is_refused();
}
