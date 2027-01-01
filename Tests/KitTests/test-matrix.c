/**
 * @file test-matrix.c
 * @brief Sampling and buffer bounds of square images.
 */
#include "check.h"
#include <displays/matrix.h>
#include <string.h>

/** @brief Two rows and columns each split the middle sample in half. Their intersection sees all four pixels equally. */
static void fractions_of_pixels_count(void) {
    const uint8_t source[] = {0, 0, 0, 255, 200, 0, 0, 255, 0, 160, 0, 255, 200, 160, 240, 255};
    uint8_t means[45 * 45 * UI_PIXEL_BYTES];
    for (int y = 0; y < 45; y++) {
        for (int x = 0; x < 45; x++) {
            const int right = (x >= 22) + (x > 22);
            const int bottom = (y >= 22) + (y > 22);
            uint8_t *const pixel = &means[(size_t)(y * 45 + x) * UI_PIXEL_BYTES];
            pixel[0] = (uint8_t)(100 * right);
            pixel[1] = (uint8_t)(80 * bottom);
            pixel[2] = (uint8_t)(60 * right * bottom);
            pixel[3] = UINT8_MAX;
        }
    }
    uint8_t actual[DISPLAY_MATRIX_BYTES + 1] = {0};
    uint8_t expected[DISPLAY_MATRIX_BYTES] = {0};
    CHECK(display_paint_color_matrix(source, sizeof source, 2, actual, sizeof actual), "refused two rows");
    CHECK(display_paint_color_matrix(means, sizeof means, 45, expected, sizeof expected), "refused the means");
    CHECK(actual[DISPLAY_MATRIX_BYTES - 1] == UINT8_MAX && actual[DISPLAY_MATRIX_BYTES] == 0, "wrong output length");
    CHECK(memcmp(actual, expected, sizeof expected) == 0, "unequal shares at the center");
    CHECK(display_paint_color_matrix(source, UI_PIXEL_BYTES, 1, expected, sizeof expected), "refused a single pixel");
    CHECK(memcmp(actual, expected, sizeof expected) != 0, "ignored all but the first pixel");
}

/** @brief A repeating square of four pixels gives the same samples as one pixel of their mean. */
static void the_whole_source_contributes(void) {
    uint8_t source[90 * 90 * UI_PIXEL_BYTES];
    for (size_t y = 0; y < 90; y++) {
        for (size_t x = 0; x < 90; x++) {
            uint8_t *const pixel = &source[(y * 90 + x) * UI_PIXEL_BYTES];
            pixel[0] = (uint8_t)(x % 2 * 90);
            pixel[1] = (uint8_t)(y % 2 * 120);
            pixel[2] = (uint8_t)(x % 2 * (y % 2) * 200);
            pixel[3] = UINT8_MAX;
        }
    }
    const uint8_t mean[] = {45, 60, 50, 255};
    uint8_t actual[DISPLAY_MATRIX_BYTES] = {0};
    uint8_t expected[DISPLAY_MATRIX_BYTES] = {0};
    CHECK(display_paint_color_matrix(source, sizeof source, 90, actual, sizeof actual), "refused the pattern");
    CHECK(display_paint_color_matrix(mean, sizeof mean, 1, expected, sizeof expected), "refused the mean");
    CHECK(memcmp(actual, expected, sizeof actual) == 0, "unequal shares within a sample");
}

/** @brief Invalid dimensions and short buffers leave all bytes alone. */
static void buffers_have_bounds(void) {
    const uint8_t source[] = {40, 70, 90, 255};
    uint8_t output[DISPLAY_MATRIX_BYTES] = {0};
    const uint8_t empty[sizeof output] = {0};
    CHECK(!display_paint_color_matrix(NULL, sizeof source, 1, output, sizeof output), "missing input");
    CHECK(!display_paint_color_matrix(source, sizeof source, 1, NULL, sizeof output), "missing output");
    CHECK(!display_paint_color_matrix(source, sizeof source, 0, output, sizeof output), "empty input");
    CHECK(!display_paint_color_matrix(source, SIZE_MAX, UI_PICTURE_LONGEST + 1, output, sizeof output), "oversized input");
    CHECK(!display_paint_color_matrix(source, sizeof source - 1, 1, output, sizeof output), "short input");
    CHECK(!display_paint_color_matrix(source, sizeof source, 1, output, DISPLAY_MATRIX_BYTES - 1), "short output");
    CHECK(memcmp(output, empty, sizeof output) == 0, "wrote on failure");
}

void test_matrix(void) {
    fractions_of_pixels_count();
    the_whole_source_contributes();
    buffers_have_bounds();
}
