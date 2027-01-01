/**
 * @file test-glass.c
 * @brief What the lattice, the frame and the shade of a display refuse.
 */
#include "check.h"
#include <displays/glass.h>

/** @brief Pixels per point in these tests. */
#define SCALE 2.0F
/** @brief Pixels of a picture in these tests. */
#define PIXELS 6400

/** @brief What cannot be painted is refused. */
static void what_does_not_fit_is_refused(void) {
    static uint32_t pixels[PIXELS];
    CHECK(!display_paint_lattice(0, 1, SCALE, (uint8_t *)pixels), "a lattice without a dot");
    CHECK(!display_paint_lattice(1, 1, SCALE, NULL), "a lattice without pixels");
    CHECK(!display_paint_frame(0.0F, 10.0F, 1.0F, SCALE, (uint8_t *)pixels), "a frame without a width");
    CHECK(!display_paint_shade(10.0F, 10.0F, 1.0F, 100.0F, (uint8_t *)pixels), "a shade in a scale no screen has");
}

void test_glass(void) { what_does_not_fit_is_refused(); }
