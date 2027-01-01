/**
 * @file test-compound-key.c
 * @brief Finished keys nobody can show.
 */
#include "check.h"
#include <compounds/key.h>
#include <kit/number.h>
#include <math.h>

/** @brief Width of the tile in these tests in points. */
#define TILE_WIDTH 90.0F
/** @brief Its height. */
#define TILE_HEIGHT 64.0F
/** @brief Any time, because nothing here moves. */
#define NOW 100.0
/** @brief A square as the outline of a sign. */
#define SQUARE "M0 0H10V10H0Z"

/** @brief A square key with a lamp in a tile. */
static const compound_key SWITCH = {
    .key = {.shape = CONTROL_ROUND, .width = CONTROL_CAP_SIDE, .height = CONTROL_CAP_SIDE, .use = CONTROL_SWITCHES},
    .tile_width = TILE_WIDTH,
    .tile_height = TILE_HEIGHT,
    .lamp = {.there = true, .color = CONTROL_GREEN_LIGHT}};

/**
 * @brief Keys nobody can show are refused, and leave the last one as it was.
 * @param font any font
 */
static void an_impossible_key_is_refused(const ui_font *font) {
    static const uint8_t gray[] = {128U, 128U, 128U, 255U};
    ui_picture *const picture = ui_picture_copy(gray, 1, 1);
    compound_key shown = SWITCH;
    shown.key.shape = CONTROL_PICTURE_KEY;
    shown.key.picture = picture;
    compound_key wrong[] = {SWITCH, SWITCH, SWITCH, SWITCH, SWITCH, SWITCH, SWITCH, shown};
    wrong[0].tile_width = NAN;
    wrong[1].tile_height = 0.0F;
    wrong[2].lamp.strength = 2.0F;
    wrong[3].word = "Ton";
    wrong[4].word = "Ton";
    wrong[4].type = (control_type){.font = font, .size = 15.0F, .line = 18.0F};
    wrong[4].key.width = 12.0F;
    wrong[5].sign = (control_outline){"M0 0", 0.0F, 0.0F};
    // A lamp in the corner of a tile needs a tile
    wrong[6].lamp_in_corner = true;
    wrong[6].sign = (control_outline){SQUARE, 10.0F, 10.0F};
    wrong[6].tile_width = 0.0F;
    // Nothing lies on a picture
    wrong[7].sign = (control_outline){SQUARE, 10.0F, 10.0F};
    ui_view *const view = ui_view_open(compound_key_kind(), NULL);
    CHECK(ui_view_update(view, &shown, NOW), "a picture was refused");
    CHECK(ui_view_update(view, &SWITCH, NOW), "a key was refused");
    for (int index = 0; index < UI_COUNT(wrong); index++) {
        CHECK(!ui_view_update(view, &wrong[index], NOW), "key %d was shown", index);
    }
    CHECK(member_part(view, COMPOUND_KEY_TILE, 1U).place.w == TILE_WIDTH, "the last key is gone");
    ui_view_close(view);
    ui_picture_close(picture);
}

void test_compound_key(const char *assets) {
    ui_font *const font = open_font(assets, "inter.ttf");
    an_impossible_key_is_refused(font);
    ui_font_close(font);
}
