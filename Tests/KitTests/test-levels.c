/**
 * @file test-levels.c
 * @brief The bars of an analyzer: how they rise and fall, and where they stand.
 */
#include "check.h"
#include <displays/levels.h>
#include <math.h>
#include <stddef.h>
#include <string.h>

/** @brief Rows of the bars in these tests. */
#define ROWS 10

/**
 * @brief Counts the lit dots of a column.
 * @param shown  the display
 * @param column the column
 * @return their number
 */
static int lit_in(const display *shown, int column) {
    int lit = 0;
    for (int row = 0; row < display_rows(shown); row++) {
        const size_t at = (size_t)(row * display_columns(shown) + column) * UI_PIXEL_BYTES;
        lit += display_dots(shown)[at + UI_PIXEL_BYTES - 1U] != 0U ? 1 : 0;
    }
    return lit;
}

/**
 * @brief Compares two heights.
 * @param found    the one that was found
 * @param expected the one it should be
 * @return true when they are the same but for rounding
 */
static bool same(float found, float expected) { return fabsf(found - expected) < 1.0e-5F; }

/** @brief A bar rises at once and falls slowly, its mark slower. */
static void bars_rise_and_fall(void) {
    display_levels levels = {.count = 2};
    const float loud[] = {0.2F, 0.8F, 3.0F, 0.4F};
    (void)display_levels_advance(&levels, 100.0, false);
    display_levels_take(&levels, loud, 4);
    display_levels_take(&levels, (const float[]){0.1F, 0.1F}, 2);
    CHECK(display_levels_advance(&levels, 100.05, true), "nothing shows");
    CHECK(same(levels.bands[0], 0.8F) && same(levels.bands[1], 1.0F), "%g and %g", (double)levels.bands[0],
          (double)levels.bands[1]);
    CHECK(display_levels_advance(&levels, 100.15, true), "nothing shows");
    CHECK(same(levels.bands[0], 0.54F) && same(levels.peaks[0], 0.75F), "%g under %g", (double)levels.bands[0],
          (double)levels.peaks[0]);
    // A long pause counts as a tenth of a second
    (void)display_levels_advance(&levels, 900.0, true);
    CHECK(same(levels.bands[0], 0.28F), "%g after a pause", (double)levels.bands[0]);
    display_levels_take(&levels, loud, 4);
    (void)display_levels_advance(&levels, 900.0, false);
    CHECK(same(levels.bands[0], 0.28F), "a silent sound was shown");
    display_levels_clear(&levels);
    CHECK(!display_levels_advance(&levels, 900.1, true) && levels.count == 2, "something shows");
}

/** @brief Bars stand on the floor with their marks, or grow from the middle. A silent one has one row. */
static void bars_are_drawn(void) {
    display *shown = display_open(8, ROWS, DISPLAY_BLUE);
    const display_levels levels = {.count = 2, .bands = {0.5F, 0.0F}, .peaks = {0.8F, 0.0F}};
    display_draw_bars(shown, (display_area){0, 0, 8, ROWS}, &levels, 2, false);
    CHECK(lit_in(shown, 0) == 6 && lit_in(shown, 2) == 6 && lit_in(shown, 3) == 0 && lit_in(shown, 4) == 1, "%d and %d dots",
          lit_in(shown, 0), lit_in(shown, 4));
    display_clear(shown);
    display_draw_bars(shown, (display_area){0, 0, 8, ROWS}, &levels, 2, true);
    // 1.3 times half of the five rows on either side
    CHECK(lit_in(shown, 0) == 6 && lit_in(shown, 4) == 2, "%d and %d dots", lit_in(shown, 0), lit_in(shown, 4));
    display_clear(shown);
    // A single band goes to the last bar. In single precision, `0.65F` times ten rounds to exactly six and a half.
    const display_levels single = {.count = 1, .bands = {0.65F}};
    display_draw_analyzer(shown, 0, &single, NULL, false);
    CHECK(lit_in(shown, 0) == 1 && lit_in(shown, 4) == 7, "single band reached %d and %d", lit_in(shown, 0), lit_in(shown, 4));
    display_clear(shown);
    // The middle one of three bars lies between the two bands
    const display_levels slope = {.count = 2, .bands = {1.0F, 0.0F}};
    display *wide = display_open(12, ROWS, DISPLAY_BLUE);
    display_draw_bars(wide, (display_area){0, 0, 12, ROWS}, &slope, 3, false);
    CHECK(lit_in(wide, 0) == ROWS && lit_in(wide, 4) == ROWS / 2 && lit_in(wide, 8) == 1, "%d, %d and %d dots", lit_in(wide, 0),
          lit_in(wide, 4), lit_in(wide, 8));
    display_close(wide);
    display_close(shown);
}

/** @brief The analyzer fills its display evenly, and left and right stand apart. */
static void the_analyzer_fills_its_display(void) {
    display *shown = display_open(33, ROWS + 4, DISPLAY_BLUE);
    const display_levels levels = {.count = DISPLAY_MOST_BANDS};
    // 30 columns within the edges hold seven bars, and one of the two left over goes to the left
    display_draw_analyzer(shown, 2, &levels, NULL, false);
    CHECK(lit_in(shown, 2) == 0 && lit_in(shown, 3) == 1 && lit_in(shown, 29) == 1 && lit_in(shown, 30) == 0, "%d, %d, %d and %d",
          lit_in(shown, 2), lit_in(shown, 3), lit_in(shown, 29), lit_in(shown, 30));
    display_clear(shown);
    const display_levels channels[2] = {{.count = DISPLAY_CHANNEL_BANDS}, {.count = DISPLAY_CHANNEL_BANDS}};
    display_draw_analyzer(shown, 2, &levels, channels, false);
    CHECK(lit_in(shown, 7) == 1 && lit_in(shown, 11) == 0 && lit_in(shown, 19) == 0 && lit_in(shown, 23) == 1, "no gap");
    display_close(shown);
}

/** @brief Hosts allocate arrays of levels and may keep either drawing function as a callback with a Boolean argument. */
static void hosts_can_keep_their_levels_and_callbacks(void) {
    CHECK(sizeof(display_levels) == offsetof(display_levels, time) + sizeof(double), "unexpected stride of channel levels");
    CHECK(
        _Generic(&display_draw_bars, void (*)(display *, display_area, const display_levels *, int, bool): true, default: false),
        "the bar callback changed");
    CHECK(_Generic(&display_draw_analyzer,
              void (*)(display *, int, const display_levels *, const display_levels *, bool): true,
              default: false),
          "the analyzer callback changed");
}

void test_levels(void) {
    hosts_can_keep_their_levels_and_callbacks();
    bars_rise_and_fall();
    bars_are_drawn();
    the_analyzer_fills_its_display();
}
