/**
 * @file test-draw.c
 * @brief Sizes and places at their limits, the room of a gradient, and pictures with their files.
 */
#include "check.h"
#include <kit/picture.h>
#include <math.h>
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

/** @brief A gradient takes no more stops than it has room for. */
static void a_full_gradient_stays_as_it_is(void) {
    ui_gradient gradient = {.count = 0};
    for (int index = 0; index < 2 * UI_MAX_STOPS; index++) {
        ui_gradient_add(&gradient, (float)index, ui_color_dark(index));
    }
    CHECK(gradient.count == UI_MAX_STOPS, "%d stops", gradient.count);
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
    a_full_gradient_stays_as_it_is();
    a_picture_is_copied_and_placed();
    a_file_may_be_too_wide();
    a_huge_place_stays_empty();
}
