/**
 * @file test-compound-key.c
 * @brief A finished key: what lies on it and where, how far it reaches, and how long its lamp shines.
 */
#include "check.h"
#include <compounds/key.h>
#include <controls/picture.h>
#include <math.h>
#include <ui/member.h>

/** @brief Width of the tile in these tests in points. */
#define TILE_WIDTH 90.0F
/** @brief Its height. */
#define TILE_HEIGHT 64.0F
/** @brief The time of the first state. */
#define NOW 100.0
/** @brief A time at which every light has come to rest. */
#define LATER 110.0

/** @brief A square key with a lamp in a tile. */
static const compound_key SWITCH = {
    .key = {.shape = CONTROL_ROUND, .width = CONTROL_CAP_SIDE, .height = CONTROL_CAP_SIDE, .use = CONTROL_SWITCHES},
    .tile_width = TILE_WIDTH,
    .tile_height = TILE_HEIGHT,
    .lamp = {.there = true, .color = CONTROL_GREEN_LIGHT}};

/**
 * @brief Finds a part of a member.
 * @param view   the key
 * @param member number of the member
 * @param part   its part
 * @return the part, all 0 when it is not there
 */
static ui_part part_of(const ui_view *view, uint32_t member, uint32_t part) {
    int count = 0;
    const ui_part *const parts = ui_view_parts(view, &count);
    for (int index = 0; index < count; index++) {
        if (parts[index].name == ui_member_name(member, part)) {
            return parts[index];
        }
    }
    return (ui_part){0};
}

/**
 * @brief Whether a part lies in the middle of something.
 * @param part   the part
 * @param width  width of the whole in points
 * @param height its height
 * @return true when it does
 */
static bool is_centered(const ui_part *part, float width, float height) {
    const ui_rect place = part->place;
    return place.w > 0.0F && fabsf(place.x + place.w / 2.0F - width / 2.0F) < 0.51F &&
           fabsf(place.y + place.h / 2.0F - height / 2.0F) < 0.51F;
}

/** @brief The key and its lamp lie in the middle of the tile, and all of the tile takes the press. */
static void a_key_lies_in_its_tile(void) {
    ui_view *const view = ui_view_open(compound_key_kind(), NULL);
    CHECK(ui_view_update(view, &SWITCH, NOW), "a key was refused");
    const ui_part tile = part_of(view, COMPOUND_KEY_TILE, 1U);
    const ui_part cap = part_of(view, COMPOUND_KEY_CAP, CONTROL_KEY_CAP);
    const ui_part lamp = part_of(view, COMPOUND_KEY_LAMP, CONTROL_LAMP_BULB);
    CHECK(tile.place.x == 0.0F && tile.place.w == TILE_WIDTH && tile.place.h == TILE_HEIGHT, "the tile is %g wide",
          (double)tile.place.w);
    CHECK(is_centered(&cap, TILE_WIDTH, TILE_HEIGHT), "the key begins at %g", (double)cap.place.x);
    CHECK(is_centered(&lamp, TILE_WIDTH, TILE_HEIGHT), "the lamp begins at %g", (double)lamp.place.x);
    const uint32_t reach = ui_member_name(COMPOUND_KEY_CAP, CONTROL_KEY_REACH);
    CHECK(ui_view_part_at(view, 1.0F, 1.0F, NOW) == reach && ui_view_part_at(view, 89.0F, 63.0F, NOW) == reach,
          "a corner of the tile takes no press");
    CHECK(part_of(view, COMPOUND_KEY_CAP, CONTROL_KEY_REACH).aid.role == UI_AID_SWITCH, "aids take it for something else");
    ui_view_close(view);
}

/**
 * @brief What lies on a key is centered together, from the left the lamp, the sign and the word.
 * @param font any font
 */
static void things_lie_side_by_side(const ui_font *font) {
    compound_key state = {.key = {.shape = CONTROL_FLAT, .width = 200.0F, .height = CONTROL_FLAT_HEIGHT},
                          .lamp = {.there = true, .color = CONTROL_RED_LIGHT},
                          .sign = {"M0 0H10V10H0Z", 10.0F, 10.0F},
                          .word = "Ton",
                          .type = {.font = font, .size = 15.0F, .line = 18.0F}};
    const float width = state.key.width + 2.0F * CONTROL_KEY_ROOM;
    ui_view *const view = ui_view_open(compound_key_kind(), NULL);
    CHECK(ui_view_update(view, &state, NOW), "a key was refused");
    const ui_rect lamp = part_of(view, COMPOUND_KEY_LAMP, CONTROL_LAMP_BULB).place;
    const ui_rect sign = part_of(view, COMPOUND_KEY_SIGN, CONTROL_SIGN_SHAPE).place;
    const ui_rect word = part_of(view, COMPOUND_KEY_WORD, CONTROL_LABEL_WORDS).place;
    const float lamp_middle = lamp.x + lamp.w / 2.0F;
    CHECK(fabsf(sign.x - lamp_middle - CONTROL_LAMP_SIZE / 2.0F - 8.0F) < 0.51F, "the sign begins at %g", (double)sign.x);
    CHECK(fabsf(word.x - sign.x - sign.w - 8.0F) < 0.01F, "the word begins at %g", (double)word.x);
    const float left = lamp_middle - CONTROL_LAMP_SIZE / 2.0F;
    CHECK(fabsf(left - (width - word.x - word.w)) < 0.51F, "%g at the left and %g at the right", (double)left,
          (double)(width - word.x - word.w));
    state.lamp.there = false;
    state.sign.path = NULL;
    CHECK(ui_view_update(view, &state, NOW), "a key was refused");
    const ui_part alone = part_of(view, COMPOUND_KEY_WORD, CONTROL_LABEL_WORDS);
    CHECK(is_centered(&alone, width, state.key.height + 2.0F * CONTROL_KEY_ROOM), "it begins at %g", (double)alone.place.x);
    state.word = "Ein Wort, das auf keine Taste passt";
    CHECK(ui_view_update(view, &state, NOW), "a long word was refused");
    CHECK(part_of(view, COMPOUND_KEY_WORD, CONTROL_LABEL_WORDS).place.w < state.key.width, "it is wider than its key");
    ui_view_close(view);
}

/** @brief A picture has its lamp beside its cut corner, 7 points from both edges of the tile, and nothing lies on it. */
static void a_picture_has_its_lamp_in_the_corner(void) {
    const uint8_t gray[] = {128U, 128U, 128U, 255U};
    ui_picture *const picture = ui_picture_copy(gray, 1, 1);
    compound_key state = SWITCH;
    state.key.shape = CONTROL_PICTURE_KEY;
    state.key.picture = picture;
    state.key.width = 72.0F;
    state.key.height = 72.0F;
    state.tile_width = 96.0F;
    state.tile_height = 96.0F;
    ui_view *const view = ui_view_open(compound_key_kind(), NULL);
    CHECK(ui_view_update(view, &state, NOW), "a picture was refused");
    const ui_rect lamp = part_of(view, COMPOUND_KEY_LAMP, CONTROL_LAMP_BULB).place;
    CHECK(fabsf(lamp.x + lamp.w / 2.0F - 85.0F) < 0.51F && fabsf(lamp.y + lamp.h / 2.0F - 11.0F) < 0.51F, "it lies at %g, %g",
          (double)lamp.x, (double)lamp.y);
    state.word = "";
    state.lamp_in_corner = true;
    state.tile_width = 0.0F;
    CHECK(ui_view_update(view, &state, NOW), "a picture without a tile and with an empty word was refused");
    state.sign = (control_outline){"M0 0H10V10H0Z", 10.0F, 10.0F};
    CHECK(!ui_view_update(view, &state, NOW), "a sign lies on a picture");
    ui_view_close(view);
    ui_picture_close(picture);
}

/** @brief A flag has the middle of the cap for itself, with the lamp in the corner of the tile. */
static void a_flag_lies_in_the_cap(void) {
    const uint8_t gray[] = {128U, 128U, 128U, 255U};
    ui_picture *const picture = ui_picture_copy(gray, 1, 1);
    compound_key state = SWITCH;
    state.flag = picture;
    state.lamp_in_corner = true;
    ui_view *const view = ui_view_open(compound_key_kind(), NULL);
    CHECK(ui_view_update(view, &state, NOW), "a flag was refused");
    const ui_part flag = part_of(view, COMPOUND_KEY_FLAG, CONTROL_PICTURE_FACE);
    CHECK(is_centered(&flag, TILE_WIDTH, TILE_HEIGHT), "the flag begins at %g", (double)flag.place.x);
    const ui_rect lamp = part_of(view, COMPOUND_KEY_LAMP, CONTROL_LAMP_BULB).place;
    CHECK(fabsf(lamp.x + lamp.w / 2.0F - 79.0F) < 0.51F && fabsf(lamp.y + lamp.h / 2.0F - 11.0F) < 0.51F, "it lies at %g, %g",
          (double)lamp.x, (double)lamp.y);
    state.flag = NULL;
    state.sign = (control_outline){"M0 0H10V10H0Z", 10.0F, 10.0F};
    CHECK(ui_view_update(view, &state, NOW), "a sign was refused");
    const ui_part sign = part_of(view, COMPOUND_KEY_SIGN, CONTROL_SIGN_SHAPE);
    CHECK(is_centered(&sign, TILE_WIDTH, TILE_HEIGHT), "the sign begins at %g", (double)sign.place.x);
    state.tile_width = 0.0F;
    CHECK(!ui_view_update(view, &state, NOW), "a lamp lies in no tile");
    ui_view_close(view);
    ui_picture_close(picture);
}

/**
 * @brief How much light the lamp comes to in the end.
 * @param view the key
 * @return the opacity
 */
static float light_of(const ui_view *view) {
    const ui_course *const course = part_of(view, COMPOUND_KEY_LAMP, CONTROL_LAMP_LIGHT).course;
    return course != NULL ? course->moments[course->count - 1].opacity : -1.0F;
}

/** @brief A key that is switched off keeps its light as long as it is held down, and one that is switched on shines at once. */
static void a_lamp_goes_out_with_the_key(void) {
    compound_key state = SWITCH;
    state.key.at_once = true;
    state.lamp.strength = 1.0F;
    ui_press press = {.step = UI_PRESS_DOWN, .x = 45.0F, .y = 32.0F, .time = NOW};
    ui_view *const view = ui_view_open(compound_key_kind(), NULL);
    CHECK(ui_view_update(view, &state, NOW) && light_of(view) == 1.0F, "it shines with %g", (double)light_of(view));
    CHECK(ui_view_press(view, &press).name == CONTROL_KEY_PRESSED, "it did not act");
    state.lamp.strength = 0.0F;
    CHECK(ui_view_update(view, &state, NOW) && light_of(view) == 1.0F, "held, it shines with %g", (double)light_of(view));
    press.step = UI_PRESS_UP;
    CHECK(ui_view_press(view, &press).name == UI_ACTION_NONE, "it acted twice");
    CHECK(ui_view_update(view, &state, LATER) && light_of(view) == 0.0F, "let go, it shines with %g", (double)light_of(view));
    press.step = UI_PRESS_DOWN;
    press.time = LATER;
    (void)ui_view_press(view, &press);
    state.lamp.strength = 1.0F;
    CHECK(ui_view_update(view, &state, LATER) && light_of(view) == 1.0F, "on, it shines with %g", (double)light_of(view));
    ui_view_close(view);
}

/**
 * @brief Keys nobody can show are refused, and leave the last one as it was.
 * @param font any font
 */
static void an_impossible_key_is_refused(const ui_font *font) {
    compound_key wrong[] = {SWITCH, SWITCH, SWITCH, SWITCH, SWITCH, SWITCH};
    wrong[0].tile_width = NAN;
    wrong[1].tile_height = 0.0F;
    wrong[2].lamp.strength = 2.0F;
    wrong[3].word = "Ton";
    wrong[4].word = "Ton";
    wrong[4].type = (control_type){.font = font, .size = 15.0F, .line = 18.0F};
    wrong[4].key.width = 12.0F;
    wrong[5].sign = (control_outline){"M0 0", 0.0F, 0.0F};
    ui_view *const view = ui_view_open(compound_key_kind(), NULL);
    CHECK(ui_view_update(view, &SWITCH, NOW), "a key was refused");
    for (int index = 0; index < (int)(sizeof wrong / sizeof wrong[0]); index++) {
        CHECK(!ui_view_update(view, &wrong[index], NOW), "key %d was shown", index);
    }
    CHECK(part_of(view, COMPOUND_KEY_TILE, 1U).place.w == TILE_WIDTH, "the last key is gone");
    ui_view_close(view);
}

void test_compound_key(const char *assets) {
    ui_font *const font = open_font(assets, "inter.ttf");
    a_key_lies_in_its_tile();
    things_lie_side_by_side(font);
    a_picture_has_its_lamp_in_the_corner();
    a_flag_lies_in_the_cap();
    a_lamp_goes_out_with_the_key();
    an_impossible_key_is_refused(font);
    ui_font_close(font);
}
