/**
 * @file test-draw.c
 * @brief Sizes, exact functions, shapes, gradients, shadows and pictures on a small target.
 */
#include "check.h"
#include <kit/exact.h>
#include <kit/picture.h>
#include <string.h>

/** @brief Side of the square target in points and pixels. */
#define SIDE 40
/** @brief Middle of the target. */
#define MIDDLE (SIDE / 2)

/** @brief Memory of the target. Only one thread runs these tests. */
static uint32_t pixels[SIDE * SIDE];

/**
 * @brief Opens the target with one pixel per point.
 * @return the target
 */
static ui_target opened(void) {
    ui_target target = {0};
    CHECK(ui_target_open(&target, (float)SIDE, (float)SIDE, 1.0F, (uint8_t *)pixels), "a valid size was refused");
    return target;
}

/**
 * @brief Opacity of a pixel.
 * @param x its column
 * @param y its row
 * @return 0 to 255
 */
static int opacity(int x, int y) { return (int)(pixels[y * SIDE + x] >> 24U); }

/** @brief Sides are rounded to whole pixels, and what the kit does not paint has none. */
static void a_side_has_whole_pixels(void) {
    CHECK(ui_pixels_of(134.3F, 1.0F) == 134 && ui_pixels_of(40.25F, 2.0F) == 81, "%d and %d", ui_pixels_of(134.3F, 1.0F),
          ui_pixels_of(40.25F, 2.0F));
    CHECK(ui_pixels_of(1.0F, UI_COARSEST) == 1 && ui_pixels_of(UI_LONGEST, UI_FINEST) == 16384, "the limits were refused");
    const float wrong[][2] = {{0.9F, 1.0F}, {4097.0F, 1.0F}, {10.0F, 0.4F},   {10.0F, 4.1F},
                              {NAN, 1.0F},  {10.0F, NAN},    {INFINITY, 1.0F}};
    for (int index = 0; index < UI_COUNT(wrong); index++) {
        CHECK(ui_pixels_of(wrong[index][0], wrong[index][1]) == 0, "%g at %g", (double)wrong[index][0], (double)wrong[index][1]);
    }
}

/** @brief A place far away leaves the pixels of the target as they are, instead of a number no int can hold. */
static void a_place_far_away_has_no_pixels(void) {
    ui_target target = opened();
    ui_draw_ramp(&target, (ui_rect){1.0e30F, 0.0F, 1.0e30F, 10.0F}, 90.0F, (const ui_stop[]){{0.0F, ui_color_dark(255)}}, 1);
    const ui_cells all = ui_target_cells(&target, (ui_rect){-1.0e30F, -1.0e30F, 2.0e30F, 2.0e30F});
    CHECK(opacity(MIDDLE, 5) == 0, "painted with %d", opacity(MIDDLE, 5));
    CHECK(all.left == 0 && all.right == SIDE && all.bottom == SIDE, "%d to %d", all.left, all.right);
    ui_target_close(&target);
}

/** @brief Largest share a power may be wrong by. The kit goes on with it as a float, which rounds a hundred times more. */
#define POWER_ERROR 5.0e-10

/** @brief The power agrees with values computed elsewhere, from one end of the shares to the other. */
static void a_power_is_exact(void) {
    const double expected[][3] = {{0.5, 2.4, 0.18946457081379978},
                                  {0.0036, 2.4, 1.3649791004800744e-06},
                                  {0.25, 0.5, 0.5},
                                  {1.0, 2.4, 1.0},
                                  {0.0, 2.4, 0.0}};
    for (int index = 0; index < UI_COUNT(expected); index++) {
        const double found = ui_exact_power(expected[index][0], expected[index][1]);
        CHECK(fabs(found - expected[index][2]) <= POWER_ERROR * expected[index][2], "%.17g", found);
    }
}

/** @brief A pair of colors as 0xRRGGBB. */
typedef struct {
    uint32_t ink;    /**< @brief The lettering. */
    uint32_t ground; /**< @brief What it stands on. */
} color_pair;

/** @brief WCAG gives all of the first pairs 4.5 or more, yet they are hard to read. */
static void the_eye_judges_as_well_as_wcag(void) {
    const color_pair hard[] = {
        {0x2BA4EA, 0x3D3039}, {0xE14B4C, 0x181717}, {0x050605, 0x0180CA}, {0x151715, 0xEA423B}, {0x9E9E9E, 0}};
    for (int index = 0; index < UI_COUNT(hard); index++) {
        CHECK(!ui_color_reads_well(ui_color_rgb(hard[index].ink, 1.0F), ui_color_rgb(hard[index].ground, 1.0F)), "%06X on %06X",
              hard[index].ink, hard[index].ground);
    }
    const color_pair good[] = {{0xFFFFFF, 0x007BC5}, {0xFDCD15, 0x181717}, {0xD1131D, 0xF3F3F3}, {0x1A1500, 0xFFCC00}};
    for (int index = 0; index < UI_COUNT(good); index++) {
        CHECK(ui_color_reads_well(ui_color_rgb(good[index].ink, 1.0F), ui_color_rgb(good[index].ground, 1.0F)), "%06X on %06X",
              good[index].ink, good[index].ground);
    }
}

/** @brief A color that is hard to read becomes lighter or darker and stays the color it is. */
static void a_color_becomes_readable(void) {
    const ui_color black = ui_color_dark(255);
    ui_color blue = ui_color_rgb(0x3266ADU, 1.0F);
    CHECK(ui_color_make_readable(&blue, black) && ui_color_reads_well(blue, black), "contrast %g",
          (double)ui_color_contrast(blue, black));
    CHECK(blue.b > 0.68F && blue.b > blue.r + 0.25F, "%g, %g, %g", (double)blue.r, (double)blue.g, (double)blue.b);

    const ui_color white = ui_color_light(255);
    ui_color red = ui_color_rgb(0xD1131DU, 1.0F);
    CHECK(ui_color_make_readable(&red, white) && fabsf(red.r - 0xD1 / 255.0F) < 1e-6F, "a readable color moved to %g",
          (double)red.r);

    // Nothing of a pale yellow would be left on white
    ui_color pale = ui_color_rgb(0xFFF6D0U, 1.0F);
    CHECK(!ui_color_make_readable(&pale, white) && fabsf(pale.b - 0xD0 / 255.0F) < 1e-6F, "moved to %g", (double)pale.b);
}

/** @brief A radius beyond half of the shorter side makes a circle: the middle is covered and the corners are free. */
static void a_radius_ends_at_half_the_side(void) {
    ui_target target = opened();
    ui_draw_round_rect(&target, ui_target_area(&target), 1000.0F, ui_color_dark(255));
    CHECK(opacity(MIDDLE, MIDDLE) == 255, "middle %d", opacity(MIDDLE, MIDDLE));
    CHECK(opacity(0, MIDDLE) > 200, "edge %d", opacity(0, MIDDLE));
    CHECK(opacity(2, 2) == 0, "corner %d", opacity(2, 2));
    ui_target_close(&target);
}

/** @brief A gradient to the bottom starts with its first color and ends with its last one. */
static void a_gradient_runs_downwards(void) {
    ui_target target = opened();
    const ui_stop stops[] = {{0.0F, ui_color_dark(0)}, {(float)SIDE, ui_color_dark(255)}};
    ui_draw_ramp(&target, ui_target_area(&target), 180.0F, stops, UI_COUNT(stops));
    CHECK(opacity(5, 0) < 8 && opacity(5, SIDE - 1) > 247, "%d to %d", opacity(5, 0), opacity(5, SIDE - 1));
    CHECK(opacity(5, MIDDLE) == opacity(35, MIDDLE), "%d and %d in one row", opacity(5, MIDDLE), opacity(35, MIDDLE));
    ui_target_close(&target);
}

/** @brief A gradient in a shape with round corners begins at the top of the shape and leaves its corners free. */
static void a_round_gradient_keeps_to_its_shape(void) {
    ui_target target = opened();
    const ui_rect shape = {10.0F, 10.0F, 20.0F, 20.0F};
    const ui_stop stops[] = {{0.0F, ui_color_dark(100)}, {shape.h, ui_color_dark(200)}};
    ui_draw_round_ramp(&target, shape, 6.0F, stops, UI_COUNT(stops));
    CHECK(opacity(MIDDLE, 10) > 99 && opacity(MIDDLE, 10) < 106, "upper edge %d", opacity(MIDDLE, 10));
    CHECK(opacity(MIDDLE, 29) > 194 && opacity(MIDDLE, 29) < 201, "lower edge %d", opacity(MIDDLE, 29));
    CHECK(opacity(10, 10) == 0 && opacity(MIDDLE, 9) == 0, "corner %d, outside %d", opacity(10, 10), opacity(MIDDLE, 9));
    ui_target_close(&target);
}

/** @brief A gradient takes no more stops than it has room for. */
static void a_full_gradient_stays_as_it_is(void) {
    ui_gradient gradient = {.count = 0};
    for (int index = 0; index < 2 * UI_MAX_STOPS; index++) {
        ui_gradient_add(&gradient, (float)index, ui_color_dark(index));
    }
    CHECK(gradient.count == UI_MAX_STOPS, "%d stops", gradient.count);
}

/** @brief An outer shadow is as strong as its color in the middle and half as strong on the edge. */
static void a_shadow_is_soft_at_its_edge(void) {
    ui_target target = opened();
    ui_draw_shadow(&target, (ui_rect){10.0F, 10.0F, 20.0F, 20.0F}, 0.0F, 0.0F, 6.0F, ui_color_dark(200));
    const int edge = (opacity(9, MIDDLE) + opacity(10, MIDDLE)) / 2;
    CHECK(opacity(MIDDLE, MIDDLE) >= 199, "middle %d", opacity(MIDDLE, MIDDLE));
    CHECK(edge > 95 && edge < 105, "edge %d", edge);
    CHECK(opacity(0, 0) == 0, "far away %d", opacity(0, 0));
    ui_target_close(&target);
}

/** @brief The shadow of a rectangle with a radius beyond half of its side is the one of a circle. */
static void a_shadow_is_as_round_as_its_shape(void) {
    ui_target target = opened();
    ui_draw_shadow(&target, (ui_rect){10.0F, 10.0F, 20.0F, 20.0F}, 1000.0F, 0.0F, 1.0F, ui_color_dark(200));
    CHECK(opacity(MIDDLE, MIDDLE) >= 199, "middle %d", opacity(MIDDLE, MIDDLE));
    CHECK(opacity(11, 11) == 0, "corner %d", opacity(11, 11));
    ui_target_close(&target);
}

/** @brief The shadow of a circle hardly wider than its blur has spread, so even its middle is weaker than its color: 0.64 of it.
 */
static void a_small_shadow_spreads(void) {
    ui_target target = opened();
    ui_draw_shadow(&target, (ui_rect){15.5F, 15.5F, 10.0F, 10.0F}, 5.0F, 0.0F, 7.0F, ui_color_dark(200));
    CHECK(opacity(MIDDLE, MIDDLE) > 124 && opacity(MIDDLE, MIDDLE) < 132, "middle %d", opacity(MIDDLE, MIDDLE));
    ui_target_close(&target);
}

/** @brief An inner shadow from above darkens the upper inner edge and leaves the lower one and the outside alone. */
static void an_inner_shadow_falls_from_above(void) {
    ui_target target = opened();
    const ui_rect hollow = {5.0F, 5.0F, 30.0F, 30.0F};
    ui_rect moved = hollow;
    moved.y += 4.0F;
    ui_draw_rim(&target, hollow, moved, 6.0F, 4.0F, ui_color_dark(200));
    CHECK(opacity(MIDDLE, 5) > 150, "upper edge %d", opacity(MIDDLE, 5));
    CHECK(opacity(MIDDLE, 33) < 8, "lower edge %d", opacity(MIDDLE, 33));
    CHECK(opacity(MIDDLE, 3) == 0, "outside %d", opacity(MIDDLE, 3));
    ui_target_close(&target);
}

/** @brief In a corner an inner shadow falls from both sides, so it is about twice as strong there as beside one side alone. */
static void an_inner_shadow_gathers_in_a_corner(void) {
    ui_target target = opened();
    const ui_rect hollow = {5.0F, 5.0F, 30.0F, 30.0F};
    ui_draw_rim(&target, hollow, hollow, 6.0F, 8.0F, ui_color_dark(200));
    const int side = opacity(10, MIDDLE);
    const int corner = opacity(10, 10);
    CHECK(side > 12 && side < 22, "beside one side %d", side);
    CHECK(5 * corner > 9 * side && 5 * corner < 14 * side, "in the corner %d, beside one side %d", corner, side);
    ui_target_close(&target);
}

/** @brief A picture keeps its colors, and a pixel less opaque than its colors becomes as opaque as they are. */
static void a_picture_is_copied_and_placed(void) {
    const uint8_t blue[] = {200U, 0U, 0U, 100U};
    ui_picture *picture = ui_picture_copy(blue, 1, 1);
    CHECK(picture != NULL, "one pixel is a picture");
    ui_target target = opened();
    ui_picture_place(&target, picture, ui_target_area(&target), 1.0F, -2.0F, -1.0F);
    CHECK(pixels[MIDDLE * SIDE + MIDDLE] == 0xC80000C8U, "0x%08X", pixels[MIDDLE * SIDE + MIDDLE]);
    ui_target_close(&target);
    ui_picture_close(picture);
    CHECK(ui_picture_copy(NULL, 1, 1) == NULL, "no pixels");
    CHECK(ui_picture_copy(blue, 0, 1) == NULL, "no width");
    CHECK(ui_picture_copy(blue, UI_PICTURE_LONGEST + 1, 1) == NULL, "too wide");
    CHECK(ui_picture_decode(blue, sizeof blue) == NULL, "no file");
    const uint8_t huge[] = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A, 0, 0, 0, 13, 'I', 'H', 'D', 'R', 0x7F, 0xFF, 0xFF, 0xFF};
    CHECK(ui_picture_decode(huge, sizeof huge) == NULL && ui_picture_decode(NULL, 0U) == NULL, "a file that is cut off");
}

/**
 * @brief Decodes a black PNG file of one row with one bit per pixel, which is not compressed.
 * @param width width in pixels, up to #UI_PICTURE_LONGEST + 1
 * @return as ui_picture_decode()
 */
static ui_picture *decoded_row(int width) {
    enum { ROW = 1 + (UI_PICTURE_LONGEST + 8) / 8, STORED = 2 + 5 + ROW + 4 };
    const uint8_t start[] = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A,
                             // The size, one bit of gray, and an empty checksum the decoder does not read
                             0, 0, 0, 13, 'I', 'H', 'D', 'R', 0, 0, (uint8_t)(width / 256), (uint8_t)(width % 256), 0, 0, 0, 1, 1,
                             0, 0, 0, 0, 0, 0, 0, 0,
                             // One block that is stored as it is, with its length and the complement of it
                             0, 0, STORED / 256, STORED % 256, 'I', 'D', 'A', 'T', 0x78, 0x01, 1, ROW % 256, ROW / 256,
                             (UINT16_MAX - ROW) % 256, (UINT16_MAX - ROW) / 256};
    const uint8_t end[] = {0, 0, 0, 0, 'I', 'E', 'N', 'D', 0, 0, 0, 0};
    uint8_t file[sizeof start + ROW + 4 + 4 + sizeof end] = {0};
    memcpy(file, start, sizeof start);
    memcpy(&file[sizeof file - sizeof end], end, sizeof end);
    return ui_picture_decode(file, sizeof file);
}

/** @brief A file may be as wide as a picture of a host, and no wider. */
static void a_file_may_be_too_wide(void) {
    ui_picture *widest = decoded_row(UI_PICTURE_LONGEST);
    CHECK(widest != NULL, "the widest file was refused");
    ui_picture_close(widest);
    CHECK(decoded_row(UI_PICTURE_LONGEST + 1) == NULL, "a file that is too wide");
}

/** @brief A picture is not painted onto a rectangle no image can cover, instead of a number no int can hold. */
static void a_huge_place_stays_empty(void) {
    const uint8_t blue[] = {255, 0, 0, 255};
    ui_picture *picture = ui_picture_copy(blue, 1, 1);
    ui_target target = opened();
    plutovg_canvas_rect(target.canvas, 0.0F, 0.0F, (float)SIDE, (float)SIDE);
    ui_picture_fill(&target, picture, (ui_rect){0.0F, 0.0F, 1.0e30F, 1.0e30F}, 1.0F);
    CHECK(opacity(MIDDLE, MIDDLE) == 0, "painted with %d", opacity(MIDDLE, MIDDLE));
    ui_target_close(&target);
    ui_picture_close(picture);
}

/** @brief A confined target changes only in its columns, for a path as well as pixel by pixel, and everywhere again afterwards.
 */
static void a_target_can_be_confined(void) {
    ui_target target = opened();
    const ui_stop dark[] = {{0.0F, ui_color_dark(255)}};
    ui_target_confine(&target, 10.0F, 20.0F);
    ui_draw_rect(&target, (ui_rect){0.0F, 0.0F, (float)SIDE, 10.0F}, ui_color_dark(255));
    ui_draw_round_ramp(&target, (ui_rect){0.0F, 20.0F, (float)SIDE, 10.0F}, 0.0F, dark, UI_COUNT(dark));
    ui_target_release(&target);
    for (int row = 5; row < 30; row += 20) {
        CHECK(opacity(9, row) == 0 && opacity(20, row) == 0, "row %d is painted beside the columns", row);
        CHECK(opacity(10, row) == 255 && opacity(19, row) == 255, "row %d is not painted", row);
    }
    ui_draw_rect(&target, ui_target_area(&target), ui_color_dark(255));
    CHECK(opacity(0, 0) == 255, "it is still confined");
    ui_target_close(&target);
}

void test_draw(void) {
    a_target_can_be_confined();
    a_side_has_whole_pixels();
    a_place_far_away_has_no_pixels();
    a_power_is_exact();
    the_eye_judges_as_well_as_wcag();
    a_color_becomes_readable();
    a_radius_ends_at_half_the_side();
    a_gradient_runs_downwards();
    a_round_gradient_keeps_to_its_shape();
    a_full_gradient_stays_as_it_is();
    a_shadow_is_soft_at_its_edge();
    a_shadow_is_as_round_as_its_shape();
    a_small_shadow_spreads();
    an_inner_shadow_falls_from_above();
    an_inner_shadow_gathers_in_a_corner();
    a_picture_is_copied_and_placed();
    a_file_may_be_too_wide();
    a_huge_place_stays_empty();
}
