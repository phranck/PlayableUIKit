/**
 * @file test-glass.c
 * @brief The lines between the dots of a display, its glass, its frame and the shade on it.
 */
#include "check.h"
#include <displays/glass.h>
#include <string.h>

/** @brief Pixels per point in these tests. A dot then has three pixels and a gap one. */
#define SCALE 2.0F
/** @brief Pixels from one dot to the next. */
#define PITCH 4
/** @brief Columns of the field in these tests. */
#define COLUMNS 5
/** @brief Its rows. */
#define ROWS 3
/** @brief Side of a square display in points. */
#define SIDE 40
/** @brief Its side in pixels. */
#define PIXELS (2 * SIDE)
/** @brief The column and the row in its middle. */
#define MIDDLE (PIXELS / 2)
/** @brief Pixels of the ground around the glass. */
#define GROUND 4

/** @brief Memory of a picture. Only one thread runs these tests. */
static uint32_t pixels[PIXELS * PIXELS];

/**
 * @brief Light of a pixel of the square display.
 * @param column its column
 * @param row    its row
 * @return the sum of its colors, 0 to 765
 */
static int light(int column, int row) {
    const uint32_t pixel = pixels[row * PIXELS + column];
    return (int)((pixel >> 16U & 0xFFU) + (pixel >> 8U & 0xFFU) + (pixel & 0xFFU));
}

/**
 * @brief Opacity of a pixel of the square display.
 * @param column its column
 * @param row    its row
 * @return 0 to 255
 */
static int opacity(int column, int row) { return (int)(pixels[row * PIXELS + column] >> 24U); }

/** @brief A display is its dots, their gaps and the glass around them. */
static void lengths_follow_the_dots(void) {
    CHECK(display_field_length(1) == DISPLAY_DOT_SIDE, "a dot has %g", (double)display_field_length(1));
    CHECK(display_field_length(197) == 393.5F, "197 dots have %g", (double)display_field_length(197));
    CHECK(display_glass_length(197) == 404.0F, "a display of 197 dots has %g", (double)display_glass_length(197));
}

/** @brief The lattice covers every gap and no dot. */
static void a_lattice_leaves_the_dots_clear(void) {
    const int wide = ui_pixels_of(display_field_length(COLUMNS), SCALE);
    const int high = ui_pixels_of(display_field_length(ROWS), SCALE);
    CHECK(wide == COLUMNS * PITCH - 1 && high == ROWS * PITCH - 1, "%d by %d pixels", wide, high);
    CHECK(display_paint_lattice(COLUMNS, ROWS, SCALE, (uint8_t *)pixels), "a small lattice was refused");
    for (int row = 0; row < high; row++) {
        for (int column = 0; column < wide; column++) {
            const bool gap = column % PITCH == PITCH - 1 || row % PITCH == PITCH - 1;
            const uint32_t found = pixels[row * wide + column];
            CHECK(found == (gap ? 0xFF06090BU : 0U), "0x%08X in column %d of row %d", (unsigned)found, column, row);
        }
    }
}

/** @brief The frame has round corners and nothing to see through, and light falls on its glass from above. */
static void a_frame_is_lit_from_above(void) {
    CHECK(display_paint_frame((float)SIDE, (float)SIDE, DISPLAY_CORNER, SCALE, (uint8_t *)pixels), "a frame was refused");
    CHECK(opacity(0, 0) == 0 && opacity(PIXELS - 1, PIXELS - 1) == 0, "the corners have %d", opacity(0, 0));
    CHECK(opacity(MIDDLE, 0) == 255 && opacity(MIDDLE, MIDDLE) == 255, "the middle has %d", opacity(MIDDLE, MIDDLE));
    const int middle = light(MIDDLE, MIDDLE);
    CHECK(light(MIDDLE, GROUND) < middle, "the upper edge of the glass has %d and its middle %d", light(MIDDLE, GROUND), middle);
    CHECK(light(MIDDLE, PIXELS - 1 - GROUND) > middle, "its lower edge has %d", light(MIDDLE, PIXELS - 1 - GROUND));
    CHECK(light(1, MIDDLE) > middle, "the ground beside it has %d", light(1, MIDDLE));
}

/** @brief The shade is darkest below the upper edge, fades downwards, and has no color. */
static void a_shade_falls_from_above(void) {
    CHECK(display_paint_shade((float)SIDE, (float)SIDE, DISPLAY_CORNER, SCALE, (uint8_t *)pixels), "a shade was refused");
    int last = 256;
    for (int row = 0; row <= MIDDLE; row += PITCH) {
        CHECK(opacity(MIDDLE, row) < last, "%d in row %d after %d", opacity(MIDDLE, row), row, last);
        CHECK(light(MIDDLE, row) == 0, "a light of %d in row %d", light(MIDDLE, row), row);
        last = opacity(MIDDLE, row);
    }
    CHECK(opacity(MIDDLE, 0) > 200, "the upper edge has %d", opacity(MIDDLE, 0));
    CHECK(opacity(MIDDLE, PIXELS - 1) < opacity(1, MIDDLE), "the lower edge has %d", opacity(MIDDLE, PIXELS - 1));
    CHECK(opacity(0, 0) == 0, "the corner has %d", opacity(0, 0));
}

/** @brief The resting color lies between the gaps and the unlit dots in every channel. */
static void a_resting_display_is_darker_than_its_dots(void) {
    for (int phosphor = DISPLAY_BLUE; phosphor <= DISPLAY_AMBER; phosphor++) {
        const uint32_t rest = display_rest_color((display_phosphor)phosphor);
        const uint32_t dot = display_color((display_phosphor)phosphor, DISPLAY_GHOST);
        for (unsigned shift = 0U; shift < 24U; shift += 8U) {
            CHECK((rest >> shift & 0xFFU) < (dot >> shift & 0xFFU) && (rest >> shift & 0xFFU) > (0x06090BU >> shift & 0xFFU),
                  "0x%06X for the dots 0x%06X", (unsigned)rest, (unsigned)dot);
        }
    }
}

/** @brief What cannot be painted is refused. */
static void what_does_not_fit_is_refused(void) {
    CHECK(!display_paint_lattice(0, 1, SCALE, (uint8_t *)pixels), "a lattice without a dot");
    CHECK(!display_paint_lattice(1, 1, SCALE, NULL), "a lattice without pixels");
    CHECK(!display_paint_frame(0.0F, 10.0F, 1.0F, SCALE, (uint8_t *)pixels), "a frame without a width");
    CHECK(!display_paint_shade(10.0F, 10.0F, 1.0F, 100.0F, (uint8_t *)pixels), "a shade in a scale no screen has");
}

void test_glass(void) {
    lengths_follow_the_dots();
    a_lattice_leaves_the_dots_clear();
    a_frame_is_lit_from_above();
    a_shade_falls_from_above();
    a_resting_display_is_darker_than_its_dots();
    what_does_not_fit_is_refused();
}
