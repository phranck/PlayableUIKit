/**
 * @file test-tile.c
 * @brief The flat pieces of the settings: a tile, a tile that is a key, a flat key, and how far a key reaches.
 */
#include "check.h"
#include <controls/key.h>
#include <controls/recess.h>
#include <controls/tile.h>
#include <math.h>
#include <string.h>

/** @brief Pixels per point in these tests. */
#define SCALE 2.0F
/** @brief Width of the pieces of these tests in points. */
#define WIDTH 90.0F
/** @brief Their height in points. */
#define HEIGHT 44.0F
/** @brief Pixels in a row of a picture. */
#define COLUMNS 180
/** @brief Rows of a picture. */
#define ROWS 88
/** @brief Any time, because nothing here moves. */
#define NOW 100.0

/** @brief Memory of a picture. Only one thread runs these tests. */
static uint32_t pixels[COLUMNS * ROWS];

/** @brief A flat key at the left end of its row. */
static const control_key FLAT = {.shape = CONTROL_FLAT,
                                 .width = WIDTH,
                                 .height = HEIGHT,
                                 .left_corner = CONTROL_OUTER_CORNER,
                                 .right_corner = CONTROL_INNER_CORNER};

/**
 * @brief Shows a state and paints its first part.
 * @param kind  what it is
 * @param state the state
 */
static void paint(const ui_kind *kind, const void *state) {
    ui_view *const view = ui_view_open(kind, NULL);
    CHECK(ui_view_update(view, state, NOW), "a piece was refused");
    CHECK(ui_view_paint(view, 1U, SCALE, (uint8_t *)pixels), "its picture was refused");
    ui_view_close(view);
}

/**
 * @brief A pixel of the last picture.
 * @param column its column
 * @param row    its row
 * @return the pixel
 */
static uint32_t pixel_at(int column, int row) { return pixels[row * COLUMNS + column]; }

/**
 * @brief How bright a pixel of the last picture is in the middle column.
 * @param row its row
 * @return blue of it, 0 to 255
 */
static int light_at(int row) { return (int)(pixel_at(COLUMNS / 4, row) & 0xFFU); }

/** @brief A tile is of its metal with light on its upper edge, and a head is darker than it on every metal. */
static void a_tile_is_of_its_metal(void) {
    const uint32_t expected[] = {0x858585U, 0x656565U, 0x464646U};
    const uint32_t heads[] = {0xFF4C4E51U, 0xFF3C3F41U, 0xFF2D2F32U};
    for (int index = CONTROL_LIGHT; index <= CONTROL_DARK; index++) {
        control_tile state = {.metal = (control_metal)index, .width = WIDTH, .height = HEIGHT};
        paint(control_tile_kind(), &state);
        const int top = (int)(expected[index] & 0xFFU);
        CHECK(light_at(0) > top + 10, "the edge of metal %d is %d", index, light_at(0));
        CHECK(light_at(4) <= top && light_at(4) + 2 > top, "metal %d is %d", index, light_at(4));
        CHECK(light_at(ROWS - 1) + 8 < top, "at the bottom metal %d is %d", index, light_at(ROWS - 1));
        state.form = CONTROL_HEAD_TILE;
        paint(control_tile_kind(), &state);
        CHECK(pixel_at(COLUMNS / 2, 0) == heads[index], "a head is 0x%08X", (unsigned)pixel_at(COLUMNS / 2, 0));
    }
}

/** @brief The ends of a piece may be differently round, and its halves meet without a seam. */
static void a_piece_ends_as_round_as_asked(void) {
    const control_tile state = {.width = WIDTH, .height = HEIGHT, .left_corner = 10.0F, .right_corner = 0.0F};
    paint(control_tile_kind(), &state);
    CHECK(pixel_at(1, 1) == 0U && pixel_at(1, ROWS - 2) == 0U, "the left corner is 0x%08X", (unsigned)pixel_at(1, 1));
    CHECK(pixel_at(COLUMNS - 1, 1) >> 24U == 0xFFU, "the right corner is 0x%08X", (unsigned)pixel_at(COLUMNS - 1, 1));
    for (int row = 0; row < ROWS; row++) {
        CHECK(pixel_at(COLUMNS / 2 - 1, row) == pixel_at(COLUMNS / 2, row), "row %d has a seam", row);
    }
}

/** @brief A flat key slopes: its upper edge is brighter than its face and the lower one darker. */
static void a_flat_key_slopes(void) {
    paint(control_key_kind(), &FLAT);
    CHECK(light_at(1) > light_at(12) + 25, "%d above a face of %d", light_at(1), light_at(12));
    CHECK(light_at(ROWS - 1) + 25 < light_at(ROWS - 12), "%d below a face of %d", light_at(ROWS - 1), light_at(ROWS - 12));
    CHECK(pixel_at(0, 0) == 0U, "the corner is 0x%08X", (unsigned)pixel_at(0, 0));
}

/** @brief Down, a flat key and a tile lose their light at the top and get darker. */
static void a_piece_that_is_down_is_darker(void) {
    control_key state = FLAT;
    for (int index = 0; index < 2; index++) {
        state.down = false;
        paint(control_key_kind(), &state);
        const int top = light_at(0);
        const int face = light_at(ROWS / 2);
        state.down = true;
        paint(control_key_kind(), &state);
        CHECK(light_at(0) + 40 < top, "shape %d has %d at the top instead of %d", (int)state.shape, light_at(0), top);
        CHECK(light_at(ROWS / 2) < face, "shape %d has %d instead of %d", (int)state.shape, light_at(ROWS / 2), face);
        state.shape = CONTROL_TILE_KEY;
    }
}

/**
 * @brief Reports a pointer that goes down and is lifted.
 * @param view the view
 * @param x    where, on the surface
 * @param y    the same downwards
 * @return the name of the action
 */
static uint32_t tapped(ui_view *view, float x, float y) {
    const ui_press down = {.step = UI_PRESS_DOWN, .x = x, .y = y, .time = NOW};
    const ui_press lifted = {.step = UI_PRESS_UP, .x = x, .y = y, .time = NOW};
    (void)ui_view_press(view, &down);
    return ui_view_press(view, &lifted).name;
}

/** @brief A key takes a press in the whole area it reaches, which is then the part an aid operates. */
static void a_key_reaches_beyond_its_cap(void) {
    control_key state = {.shape = CONTROL_ROUND, .width = CONTROL_CAP_SIDE, .height = CONTROL_CAP_SIDE};
    ui_view *const view = ui_view_open(control_key_kind(), NULL);
    CHECK(ui_view_update(view, &state, NOW) && tapped(view, -8.0F, 20.0F) == UI_ACTION_NONE, "it acted beside its cap");
    state.reach = (ui_rect){-20.0F, 0.0F, CONTROL_CAP_SIDE + 40.0F, CONTROL_CAP_SIDE};
    CHECK(ui_view_update(view, &state, NOW) && tapped(view, -8.0F, 20.0F) == CONTROL_KEY_PRESSED, "it does not reach");
    CHECK(tapped(view, -8.0F, 1.0F) == UI_ACTION_NONE, "it reaches too far upwards");
    int count = 0;
    const ui_part *const parts = ui_view_parts(view, &count);
    CHECK(count == 2 && parts[1].name == CONTROL_KEY_REACH && parts[1].picture == UI_PICTURE_NONE, "%d parts", count);
    CHECK(parts[0].aid.role == UI_AID_NONE && parts[1].aid.role == UI_AID_BUTTON, "an aid operates the cap");
    CHECK(parts[1].place.x < 0.0F && parts[1].place.w > CONTROL_CAP_SIDE + 39.0F, "it begins at %g", (double)parts[1].place.x);
    ui_view_close(view);
}

/** @brief Aids learn what a key is for, and whether what it switches or chooses is on. */
static void a_key_tells_what_it_is_for(void) {
    const control_key_use uses[] = {CONTROL_ACTS, CONTROL_SWITCHES, CONTROL_SWITCHES, CONTROL_CHOOSES};
    const bool on[] = {true, false, true, true};
    const ui_aid_role roles[] = {UI_AID_BUTTON, UI_AID_SWITCH, UI_AID_SWITCH, UI_AID_CHOICE};
    const float values[] = {0.0F, 0.0F, 1.0F, 1.0F};
    const ui_press chosen = {.step = UI_PRESS_CHOSEN, .part = CONTROL_KEY_CAP, .time = NOW};
    control_key state = FLAT;
    ui_view *const view = ui_view_open(control_key_kind(), NULL);
    for (int index = 0; index < 4; index++) {
        state.use = uses[index];
        state.on = on[index];
        CHECK(ui_view_update(view, &state, NOW), "key %d was refused", index);
        int count = 0;
        const ui_aid aid = ui_view_parts(view, &count)[0].aid;
        CHECK(aid.role == roles[index] && fabsf(aid.value - values[index]) < 1e-6F, "key %d is %g", index, (double)aid.value);
        CHECK(ui_view_press(view, &chosen).name == CONTROL_KEY_PRESSED, "an aid cannot operate key %d", index);
    }
    ui_view_close(view);
}

/** @brief A head that floats covers what passes below it, with a seam at its lower edge, and keeps presses from it. */
static void a_floating_head_covers_what_is_below(void) {
    control_tile state = {.form = CONTROL_HEAD_TILE, .width = WIDTH, .height = HEIGHT - CONTROL_SEAM, .left_corner = 4.0F};
    ui_view *const view = ui_view_open(control_tile_kind(), NULL);
    CHECK(ui_view_update(view, &state, NOW), "a head was refused");
    int count = 0;
    const uint32_t first = ui_view_parts(view, &count)[0].picture;
    state.floats = true;
    CHECK(ui_view_update(view, &state, NOW), "a floating head was refused");
    const ui_part head = ui_view_parts(view, &count)[0];
    CHECK(head.touch == UI_TOUCH_BLOCKS && head.picture != first, "it lets presses through or looks as before");
    CHECK(fabsf(head.place.h - HEIGHT) < 1e-4F, "it is %g high", (double)head.place.h);
    ui_view_close(view);
    paint(control_tile_kind(), &state);
    CHECK(pixel_at(0, 0) >> 24U == 0xFFU, "its corner is 0x%08X", (unsigned)pixel_at(0, 0));
    CHECK(pixel_at(9, ROWS - 1) == pixel_at(0, 0), "its seam is 0x%08X", (unsigned)pixel_at(9, ROWS - 1));
}

/** @brief States nobody can show are refused. */
static void an_impossible_piece_is_refused(void) {
    const control_tile tile = {.width = WIDTH, .height = HEIGHT};
    control_tile wrong[] = {tile, tile, tile};
    wrong[0].width = 0.0F;
    wrong[1].right_corner = NAN;
    memset(&wrong[2].form, 0x11, sizeof wrong[2].form);
    ui_view *const view = ui_view_open(control_tile_kind(), NULL);
    for (int index = 0; index < 3; index++) {
        CHECK(!ui_view_update(view, &wrong[index], NOW), "tile %d was shown", index);
    }
    ui_view_close(view);
    control_key wrong_keys[] = {FLAT, FLAT, FLAT, FLAT};
    wrong_keys[0].left_corner = -1.0F;
    wrong_keys[1].reach = (ui_rect){0.0F, 0.0F, WIDTH, INFINITY};
    wrong_keys[2].reach = (ui_rect){NAN, 0.0F, WIDTH, HEIGHT};
    memset(&wrong_keys[3].use, 0x11, sizeof wrong_keys[3].use);
    ui_view *const key = ui_view_open(control_key_kind(), NULL);
    for (int index = 0; index < 4; index++) {
        CHECK(!ui_view_update(key, &wrong_keys[index], NOW), "key %d was shown", index);
    }
    ui_view_close(key);
}

void test_tile(void) {
    a_tile_is_of_its_metal();
    a_piece_ends_as_round_as_asked();
    a_flat_key_slopes();
    a_piece_that_is_down_is_darker();
    a_key_reaches_beyond_its_cap();
    a_key_tells_what_it_is_for();
    a_floating_head_covers_what_is_below();
    an_impossible_piece_is_refused();
}
