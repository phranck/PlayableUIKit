/**
 * @file test-block.c
 * @brief The raster of a field, and a block of keys in it: its rows, its heads while it scrolls, and what it answers.
 */
#include "check.h"
#include <compounds/block.h>
#include <math.h>
#include <ui/member.h>

/** @brief Any time, because nothing here moves by itself. */
#define NOW 100.0
/** @brief Width of a column on the screen of these tests in points. */
#define UNIT 92.0F
/** @brief How much two places may differ, in points. */
#define EXACT 0.001F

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
 * @brief Where the first part of a member lies.
 * @param view   the block
 * @param member number of the member
 * @return the place, all 0 when it is not there
 */
static ui_rect place_of(const ui_view *view, uint32_t member) {
    int count = 0;
    const ui_part *const parts = ui_view_parts(view, &count);
    for (int index = 0; index < count; index++) {
        if (ui_member_number(parts[index].name) == member) {
            return parts[index].place;
        }
    }
    return (ui_rect){0};
}

/**
 * @brief Whether two places are the same.
 * @param place where something lies
 * @param x     where it should begin
 * @param y     the same downwards
 * @param width how wide it should be
 * @return true when they are
 */
static bool lies(ui_rect place, float x, float y, float width) {
    return fabsf(place.x - x) < EXACT && fabsf(place.y - y) < EXACT && fabsf(place.w - width) < EXACT;
}

/** @brief Screens get as many columns as fit, and two fields share a screen. */
static void a_screen_gets_its_columns(void) {
    const float screens[] = {320.0F, 393.0F, 440.0F, 1024.0F};
    const int columns[] = {4, 4, 4, 10};
    const float units[] = {74.0F, 92.0F, 104.0F, 99.0F};
    for (int index = 0; index < 4; index++) {
        const compound_raster raster = compound_raster_of(screens[index]);
        CHECK(raster.columns == columns[index] && fabsf(raster.unit - units[index]) < EXACT, "%g points: %d columns of %g",
              (double)screens[index], raster.columns, (double)raster.unit);
    }
    const compound_raster_pair upright = compound_raster_pair_of(744.0F);
    CHECK(upright.page.columns == 4 && fabsf(upright.page.unit - 104.5F) < EXACT, "upright, %g", (double)upright.page.unit);
    CHECK(fabsf(upright.list.unit - 69.75F) < EXACT, "upright, the list has %g", (double)upright.list.unit);
    const compound_raster_pair lying = compound_raster_pair_of(1194.0F);
    CHECK(lying.page.columns == 8 && fabsf(lying.page.unit - 95.0F) < EXACT, "lying, %g", (double)lying.page.unit);
    CHECK(fabsf(lying.list.unit - 95.25F) < EXACT, "lying, the list has %g", (double)lying.list.unit);
    CHECK(compound_raster_of(NAN).unit == 0.0F && compound_raster_pair_of(10.0F).list.unit == 0.0F, "no screen has columns");
}

/**
 * @brief The keys lie below their words, and what they leave free is one tile.
 * @param font any font
 */
static void keys_lie_below_their_words(const ui_font *font) {
    const compound_block state = block_of(font, 3);
    ui_view *const view = ui_view_open(compound_block_kind(), NULL);
    CHECK(ui_view_update(view, &state, NOW), "a block was refused");
    CHECK(fabsf(compound_block_height(&state) - 113.5F) < EXACT, "it is %g high", (double)compound_block_height(&state));
    CHECK(lies(place_of(view, COMPOUND_BLOCK_KEY + 1), 93.5F, 49.5F, UNIT), "the second key is somewhere else");
    CHECK(lies(place_of(view, COMPOUND_BLOCK_WORD + 1), 93.5F, 27.0F, UNIT), "its word is somewhere else");
    CHECK(lies(place_of(view, COMPOUND_BLOCK_FREE), 280.5F, 49.5F, UNIT), "the free tile is somewhere else");
    CHECK(lies(place_of(view, COMPOUND_BLOCK_NAME), 12.0F, 6.0F, 348.5F), "the name is somewhere else");
    ui_view_close(view);
}

/**
 * @brief A further row has a head of its own, and each head stays in sight as long as its keys.
 * @param font any font
 */
static void heads_stay_in_sight(const ui_font *font) {
    compound_block state = block_of(font, 5);
    ui_view *const view = ui_view_open(compound_block_kind(), NULL);
    CHECK(fabsf(compound_block_height(&state) - 212.5F) < EXACT, "it is %g high", (double)compound_block_height(&state));
    const float covered[] = {-20.0F, 60.0F, 80.0F, 130.0F, 900.0F};
    const float first[] = {0.0F, 60.0F, 65.5F, 65.5F, 65.5F};
    const float second[] = {115.0F, 115.0F, 115.0F, 130.0F, 180.5F};
    for (int index = 0; index < 5; index++) {
        state.covered = covered[index];
        CHECK(ui_view_update(view, &state, NOW), "%g was refused", (double)covered[index]);
        const float one = place_of(view, COMPOUND_BLOCK_HEAD).y;
        const float other = place_of(view, COMPOUND_BLOCK_HEAD + 1).y;
        CHECK(fabsf(one - first[index]) < EXACT && fabsf(other - second[index]) < EXACT, "at %g they lie at %g and %g",
              (double)covered[index], (double)one, (double)other);
    }
    ui_view_close(view);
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

/** @brief A block without words has one head at most, and pictures are as high as their column is wide. */
static void pictures_have_square_tiles(void) {
    const uint8_t gray[] = {128U, 128U, 128U, 255U};
    ui_picture *const picture = ui_picture_copy(gray, 1, 1);
    compound_block_key keys[5] = {0};
    for (int index = 0; index < 5; index++) {
        keys[index].key.key.picture = picture;
    }
    compound_block state = block_of(NULL, 5);
    state.keys = keys;
    state.name = NULL;
    ui_view *const view = ui_view_open(compound_block_kind(), NULL);
    CHECK(ui_view_update(view, &state, NOW), "a group was refused");
    CHECK(fabsf(compound_block_height(&state) - 2.0F * UNIT - 1.5F) < EXACT, "it is %g high",
          (double)compound_block_height(&state));
    CHECK(lies(place_of(view, COMPOUND_BLOCK_KEY + 4), 0.0F, UNIT + 1.5F, UNIT), "the fifth picture is somewhere else");
    CHECK(place_of(view, COMPOUND_BLOCK_HEAD).w == 0.0F, "a group has a head");
    keys[3].key.key.picture = NULL;
    CHECK(!ui_view_update(view, &state, NOW), "a key lies among pictures");
    ui_view_close(view);
    ui_picture_close(picture);
}

/**
 * @brief A preview stands beside the keys where there is room, and below them otherwise.
 * @param font any font
 */
static void a_preview_finds_its_place(const ui_font *font) {
    compound_block state = block_of(font, 3);
    CHECK(compound_block_preview(&state).w == 0.0F, "there is a preview nobody asked for");
    state.previews = true;
    CHECK(lies(compound_block_preview(&state), 8.0F, 115.0F, 356.5F), "below, it is somewhere else");
    CHECK(fabsf(compound_block_height(&state) - 179.0F) < EXACT, "it is %g high", (double)compound_block_height(&state));
    ui_view *const view = ui_view_open(compound_block_kind(), NULL);
    CHECK(ui_view_update(view, &state, NOW) && place_of(view, COMPOUND_BLOCK_PREVIEW).w > 0.0F, "it has no tile");
    ui_view_close(view);
    state.raster.columns = 8;
    CHECK(lies(compound_block_preview(&state), 303.5F, 49.5F, 420.0F), "beside, it begins at %g",
          (double)compound_block_preview(&state).x);
    CHECK(fabsf(compound_block_height(&state) - 113.5F) < EXACT, "it is %g high", (double)compound_block_height(&state));
}

/**
 * @brief A display lies in the middle of a tile between two keys, which keep their places, and nobody can press it.
 * @param font any font
 */
static void a_display_lies_between_two_keys(const ui_font *font) {
    compound_block_key keys[] = {{.word = "LANGSAMER"}, {.shown = "1,0"}, {.word = "SCHNELLER"}};
    compound_block state = block_of(font, 3);
    state.keys = keys;
    ui_view *const view = ui_view_open(compound_block_kind(), NULL);
    CHECK(ui_view_update(view, &state, NOW), "a block with a display was refused");
    CHECK(lies(place_of(view, COMPOUND_BLOCK_KEY + 1), 93.5F, 49.5F, UNIT), "its tile is somewhere else");
    CHECK(lies(place_of(view, COMPOUND_BLOCK_SCREEN), 103.5F, 59.5F, 72.0F), "it begins at %g",
          (double)place_of(view, COMPOUND_BLOCK_SCREEN).x);
    CHECK(lies(place_of(view, COMPOUND_BLOCK_RECESS), 100.5F, 56.5F, 78.0F), "its recess is somewhere else");
    CHECK(tapped(view, 139.5F, 81.5F).name == UI_ACTION_NONE, "the display took a press");
    const ui_action action = tapped(view, 230.0F, 81.5F);
    CHECK(action.name == COMPOUND_BLOCK_PRESSED && fabsf(action.value - 2.0F) < EXACT, "it was key %g", (double)action.value);
    keys[2].shown = "2";
    CHECK(!ui_view_update(view, &state, NOW), "a second display was shown");
    ui_view_close(view);
}

/**
 * @brief An empty word and an empty name are none, and without any other there is no head.
 * @param font any font
 */
static void empty_words_are_none(const ui_font *font) {
    compound_block_key keys[] = {{.word = ""}, {.word = "ALLE"}};
    compound_block state = block_of(font, 2);
    state.keys = keys;
    ui_view *const view = ui_view_open(compound_block_kind(), NULL);
    CHECK(ui_view_update(view, &state, NOW) && place_of(view, COMPOUND_BLOCK_WORD).w == 0.0F, "an empty word is there");
    keys[1].word = "";
    state.name = "";
    CHECK(ui_view_update(view, &state, NOW) && place_of(view, COMPOUND_BLOCK_HEAD).w == 0.0F, "a head without words is there");
    ui_view_close(view);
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
}

void test_block(const char *assets) {
    ui_font *const font = open_font(assets, "inter.ttf");
    a_screen_gets_its_columns();
    keys_lie_below_their_words(font);
    heads_stay_in_sight(font);
    a_block_tells_its_key(font);
    pictures_have_square_tiles();
    a_preview_finds_its_place(font);
    a_display_lies_between_two_keys(font);
    empty_words_are_none(font);
    an_impossible_block_is_refused(font);
    ui_font_close(font);
}
