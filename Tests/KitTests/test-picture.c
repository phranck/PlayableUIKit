/**
 * @file test-picture.c
 * @brief A picture of the host with round corners, and one that is a key with a cut corner.
 */
#include "check.h"
#include <controls/key.h>
#include <controls/picture.h>
#include <math.h>

/** @brief Pixels per point in these tests. */
#define SCALE 2.0F
/** @brief Width and height of the pictures in points. */
#define SIDE 48.0F
/** @brief Most pixels in a row of an image, for a key with the room around it. */
#define MOST 100
/** @brief What pixel_at() answers beside the memory of the image, a color that no test expects. */
#define BESIDE_IMAGE 0xDEADBEEFU
/** @brief Any time, because nothing here moves. */
#define NOW 100.0

/** @brief Memory of an image. Only one thread runs these tests. */
static uint32_t pixels[MOST * MOST];
/** @brief Pixels in a row of the last image. */
static int columns = 0;

/** @brief One green pixel, which fills a whole picture. */
static const uint8_t GREEN[] = {0U, 200U, 0U, 255U};

/**
 * @brief Shows a state and paints its first part.
 * @param view  the view
 * @param state the state
 * @return the number of its image
 */
static uint32_t painted(ui_view *view, const void *state) {
    CHECK(ui_view_update(view, state, NOW), "a picture was refused");
    int count = 0;
    const ui_part part = ui_view_parts(view, &count)[0];
    columns = (int)(part.place.w * SCALE);
    CHECK(columns <= MOST && ui_view_paint(view, part.name, SCALE, (uint8_t *)pixels), "it was not painted");
    return part.picture;
}

/**
 * @brief A pixel of the last image.
 * @param column its column
 * @param row    its row
 * @return the pixel, #BESIDE_IMAGE beside the memory of the image
 */
static uint32_t pixel_at(int column, int row) {
    const int index = row * columns + column;
    return index >= 0 && index < MOST * MOST ? pixels[index] : BESIDE_IMAGE;
}

/**
 * @brief A picture fills its surface but for the corners, and is weaker while it cannot be operated.
 * @param picture a green picture
 */
static void a_picture_has_round_corners(const ui_picture *picture) {
    control_picture state = {.picture = picture, .width = SIDE, .height = SIDE, .corner = 10.0F};
    ui_view *const view = ui_view_open(control_picture_kind(), NULL);
    const uint32_t first = painted(view, &state);
    const int last = columns - 1;
    CHECK(pixel_at(last / 2, last / 2) == 0xFF00C800U, "its middle is 0x%08X", (unsigned)pixel_at(last / 2, last / 2));
    CHECK(pixel_at(1, 1) == 0U && pixel_at(last - 1, last - 1) == 0U, "its corner is 0x%08X", (unsigned)pixel_at(1, 1));
    CHECK(painted(view, &state) == first, "the same picture was painted again");
    state.dimmed = true;
    CHECK(painted(view, &state) != first, "a dimmed one is the same picture");
    const uint32_t alpha = pixel_at(last / 2, last / 2) >> 24U;
    CHECK(alpha > 98U && alpha < 106U, "dimmed, it is %u opaque", (unsigned)alpha);
    state.picture = NULL;
    CHECK(!ui_view_update(view, &state, NOW), "no picture was shown");
    ui_view_close(view);
}

/**
 * @brief A picture that is let into a cap has a shade at its upper edge and light below it.
 * @param picture a green picture
 */
static void a_picture_lies_hollow(const ui_picture *picture) {
    control_picture state = {.picture = picture, .width = 24.0F, .height = 17.0F, .corner = 3.0F, .let_in = true};
    ui_view *const view = ui_view_open(control_picture_kind(), NULL);
    const uint32_t light = painted(view, &state);
    const int middle = columns / 2;
    CHECK(columns == 52, "its surface has %d columns", columns);
    CHECK(pixel_at(middle, 22) == 0xFF00C800U, "its middle is 0x%08X", (unsigned)pixel_at(middle, 22));
    CHECK((pixel_at(middle, 2) >> 8U & 0xFFU) < 100U, "no shade falls on it, 0x%08X", (unsigned)pixel_at(middle, 2));
    CHECK((pixel_at(middle, 37) & 0xFFU) > 40U, "there is no light below it, 0x%08X", (unsigned)pixel_at(middle, 37));
    state.metal = CONTROL_DARK;
    CHECK(painted(view, &state) != light, "it looks the same on dark metal");
    ui_view_close(view);
}

/**
 * @brief A picture that is a key has a dark wall and a cut corner.
 * @param picture a green picture
 */
static void a_picture_is_a_key(const ui_picture *picture) {
    control_key state = {.shape = CONTROL_PICTURE_KEY, .width = SIDE, .height = SIDE, .picture = picture};
    ui_view *const view = ui_view_open(control_key_kind(), NULL);
    const uint32_t first = painted(view, &state);
    const int middle = columns / 2;
    const int right = columns - 3;
    CHECK(pixel_at(middle, middle) == 0xFF00C800U, "its middle is 0x%08X", (unsigned)pixel_at(middle, middle));
    CHECK(pixel_at(middle, 4) == 0xFF0D0F11U, "its wall is 0x%08X", (unsigned)pixel_at(middle, 4));
    CHECK(pixel_at(right - 6, 8) == 0U, "the cut corner is 0x%08X", (unsigned)pixel_at(right - 6, 8));
    CHECK(pixel_at(8, 8) >> 24U == 0xFFU, "the corner at the left is 0x%08X", (unsigned)pixel_at(8, 8));
    CHECK((pixel_at(middle, columns - 1) & 0xFFU) > 40U, "there is no light below it");
    state.picture = NULL;
    CHECK(!ui_view_update(view, &state, NOW) && first != 0U, "a key without its picture was shown");
    ui_view_close(view);
}

/**
 * @brief Such a key gets darker while it is down, and its cut corner stays clear.
 * @param picture a green picture
 */
static void a_picture_goes_down(const ui_picture *picture) {
    control_key state = {.shape = CONTROL_PICTURE_KEY, .width = SIDE, .height = SIDE, .picture = picture};
    ui_view *const view = ui_view_open(control_key_kind(), NULL);
    const uint32_t first = painted(view, &state);
    state.down = true;
    CHECK(painted(view, &state) != first, "it looks the same when it is down");
    const int middle = columns / 2;
    CHECK((pixel_at(middle, middle) >> 8U & 0xFFU) == 160U, "down, it is 0x%08X", (unsigned)pixel_at(middle, middle));
    CHECK((pixel_at(middle, 8) >> 8U & 0xFFU) < 130U, "no shade falls on it");
    CHECK(pixel_at(columns - 9, 8) == 0U, "a shade falls beside the cut corner");
    ui_view_close(view);
}

void test_picture(void) {
    ui_picture *const picture = ui_picture_copy(GREEN, 1, 1);
    CHECK(picture != NULL, "no picture");
    a_picture_has_round_corners(picture);
    a_picture_lies_hollow(picture);
    a_picture_is_a_key(picture);
    a_picture_goes_down(picture);
    ui_picture_close(picture);
}
