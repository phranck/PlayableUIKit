/**
 * @file test-block.c
 * @brief A block of keys in a field: which key it answers with, and which blocks are refused.
 */
#include "check.h"
#include <compounds/block.h>
#include <math.h>

/** @brief Any time, because nothing here moves by itself. */
#define NOW 100.0
/** @brief Width of a column on the screen of these tests in points. */
#define UNIT 92.0F
/** @brief How much two numbers may differ. */
#define EXACT 0.001F
/** @brief Number of keys in a group of pictures. */
#define PICTURES 5

/** @brief Keys of which each test takes as many as it needs. */
static const compound_block_key KEYS[] = {
    {.word = "AUS"}, {.word = "REGAL"}, {.word = "ALLE"}, {.word = "WOCHE"}, {.word = "NIE"}};

/**
 * @brief A block with a name and the first keys.
 * @param font  any font
 * @param count number of keys
 * @return its state
 */
static compound_block block_of(const ui_font *font, int count) {
    return (compound_block){.raster = {COMPOUND_LEAST_COLUMNS, UNIT},
                            .name = "NEUE FOLGEN LADEN",
                            .name_type = {.font = font, .size = 14.0F, .line = 16.0F},
                            .word_type = {.font = font, .size = 12.0F, .line = 14.0F},
                            .keys = KEYS,
                            .count = count};
}

/**
 * @brief Reports a pointer that goes down and is lifted.
 * @param view the block
 * @param x    where, on the surface
 * @param y    the same downwards
 * @return the action
 */
static ui_action tapped(ui_view *view, float x, float y) {
    const ui_press down = {.step = UI_PRESS_DOWN, .x = x, .y = y, .time = NOW};
    const ui_press lifted = {.step = UI_PRESS_UP, .x = x, .y = y, .time = NOW};
    (void)ui_view_press(view, &down);
    return ui_view_press(view, &lifted);
}

/**
 * @brief A block tells which key was pressed, and a head keeps presses from the keys below it.
 * @param font any font
 */
static void a_block_tells_its_key(const ui_font *font) {
    compound_block state = block_of(font, 5);
    ui_view *const view = ui_view_open(compound_block_kind(), NULL);
    CHECK(ui_view_update(view, &state, NOW), "a block was refused");
    ui_action action = tapped(view, 190.0F, 60.0F);
    CHECK(action.name == COMPOUND_BLOCK_PRESSED && fabsf(action.value - 2.0F) < EXACT, "it was key %g", (double)action.value);
    action = tapped(view, 5.0F, 210.0F);
    CHECK(action.name == COMPOUND_BLOCK_PRESSED && fabsf(action.value - 4.0F) < EXACT, "it was key %g", (double)action.value);
    state.covered = 40.0F;
    CHECK(ui_view_update(view, &state, NOW), "a block was refused");
    CHECK(tapped(view, 190.0F, 60.0F).name == UI_ACTION_NONE, "a press went through the head");
    CHECK(tapped(view, 190.0F, 100.0F).name == COMPOUND_BLOCK_PRESSED, "the key below the head took no press");
    ui_view_close(view);
}

/**
 * @brief A display between two keys takes no press, the keys keep their numbers, and a second display is refused.
 * @param font any font
 */
static void a_display_lies_between_two_keys(const ui_font *font) {
    compound_block_key keys[] = {{.word = "LANGSAMER"}, {.shown = "1,0"}, {.word = "SCHNELLER"}};
    compound_block state = block_of(font, 3);
    state.keys = keys;
    ui_view *const view = ui_view_open(compound_block_kind(), NULL);
    CHECK(ui_view_update(view, &state, NOW), "a block with a display was refused");
    CHECK(tapped(view, 139.5F, 81.5F).name == UI_ACTION_NONE, "the display took a press");
    const ui_action action = tapped(view, 230.0F, 81.5F);
    CHECK(action.name == COMPOUND_BLOCK_PRESSED && fabsf(action.value - 2.0F) < EXACT, "it was key %g", (double)action.value);
    keys[2].shown = "2";
    CHECK(!ui_view_update(view, &state, NOW), "a second display was shown");
    ui_view_close(view);
}

/** @brief A screen without a width has no columns, and a key without a picture among pictures is refused. */
static void check_screens_and_pictures(void) {
    CHECK(compound_raster_of(NAN).unit == 0.0F && compound_raster_pair_of(10.0F).list.unit == 0.0F, "no screen has columns");
    static const uint8_t gray[] = {128U, 128U, 128U, 255U};
    ui_picture *const picture = ui_picture_copy(gray, 1, 1);
    compound_block_key keys[PICTURES] = {0};
    for (int index = 0; index < PICTURES; index++) {
        keys[index].key.key.picture = picture;
    }
    compound_block state = block_of(NULL, PICTURES);
    state.keys = keys;
    state.name = NULL;
    ui_view *const view = ui_view_open(compound_block_kind(), NULL);
    CHECK(ui_view_update(view, &state, NOW), "a group was refused");
    keys[PICTURES - 1].key.key.picture = NULL;
    CHECK(!ui_view_update(view, &state, NOW), "a key lies among pictures");
    ui_view_close(view);
    ui_picture_close(picture);
}

/**
 * @brief Blocks nobody can show are refused.
 * @param font any font
 */
static void an_impossible_block_is_refused(const ui_font *font) {
    const compound_block good = block_of(font, 3);
    compound_block wrong[] = {good, good, good, good, good, good, good};
    wrong[0].raster.columns = 3;
    wrong[1].raster.unit = NAN;
    wrong[2].count = 0;
    wrong[3].count = COMPOUND_BLOCK_KEYS + 1;
    wrong[4].keys = NULL;
    wrong[5].covered = INFINITY;
    wrong[6].word_type.font = NULL;
    ui_view *const view = ui_view_open(compound_block_kind(), NULL);
    for (int index = 0; index < 7; index++) {
        CHECK(!ui_view_update(view, &wrong[index], NOW), "block %d was shown", index);
    }
    ui_view_close(view);
    check_screens_and_pictures();
}

void test_block(const char *assets) {
    ui_font *const font = open_font(assets, "inter.ttf");
    a_block_tells_its_key(font);
    a_display_lies_between_two_keys(font);
    an_impossible_block_is_refused(font);
    ui_font_close(font);
}
