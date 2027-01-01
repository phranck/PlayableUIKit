/**
 * @file test-field.c
 * @brief A field: how its items lie below each other, how their heads stay in sight, and what a press on one answers.
 */
#include "check.h"
#include <compounds/field.h>
#include <math.h>

/** @brief Any time, because nothing here moves by itself. */
#define NOW 100.0
/** @brief Width of a column in these tests in points. */
#define UNIT 92.0F
/** @brief How much two places may differ, in points. */
#define EXACT 0.001F
/** @brief Number of items of the field in these tests. */
#define ITEMS 3

/** @brief Everything the field of these tests points to. */
typedef struct {
    compound_block_key keys[2];       /**< @brief The keys of the block. */
    compound_block block;             /**< @brief A block with two keys. */
    compound_way way;                 /**< @brief A way below it. */
    compound_form_field field;        /**< @brief The field of the form. */
    compound_form form;               /**< @brief A form at the end. */
    compound_field_item items[ITEMS]; /**< @brief All three. */
} page;

/**
 * @brief Fills a page.
 * @param font any font
 * @param made receives it. Its items point into it, so it stays where it is
 */
static void fill(const ui_font *font, page *made) {
    const control_type type = {.font = font, .size = 12.0F, .line = 14.0F};
    *made = (page){0};
    made->keys[0].word = "HELL";
    made->keys[1].word = "DUNKEL";
    made->block = (compound_block){.name = "METALL", .name_type = type, .word_type = type, .keys = made->keys, .count = 2};
    made->way = (compound_way){.name = "Konto", .name_type = type};
    made->field = (compound_form_field){.label = "NAME", .writing = {.type = type, .text = "", .active = true}};
    made->form = (compound_form){.word_type = type, .fields = &made->field, .field_count = 1, .keys = made->keys, .key_count = 1};
    made->items[0].block = &made->block;
    made->items[1].way = &made->way;
    made->items[2].form = &made->form;
}

/**
 * @brief The field of a page.
 * @param made the page
 * @return its state
 */
static compound_field field_of(const page *made) {
    return (compound_field){
        .metal = CONTROL_MEDIUM, .raster = {COMPOUND_LEAST_COLUMNS, UNIT}, .items = made->items, .count = ITEMS};
}

/**
 * @brief Where the first part of a member of an item lies.
 * @param view   the field
 * @param item   place of the item
 * @param member number of the member within the item
 * @return the place, all 0 when it is not there
 */
static ui_rect place_of(const ui_view *view, uint32_t item, uint32_t member) {
    int count = 0;
    const ui_part *const parts = ui_view_parts(view, &count);
    for (int index = 0; index < count; index++) {
        const uint32_t name = parts[index].name;
        if (ui_member_number(name) == item + 1U && ui_member_number(ui_member_part(name)) == member) {
            return parts[index].place;
        }
    }
    return (ui_rect){0};
}

/**
 * @brief Every item begins a seam below the one before, and has the width of all columns.
 * @param state the field
 */
static void items_lie_below_each_other(const compound_field *state) {
    ui_view *const view = ui_view_open(compound_field_kind(), NULL);
    CHECK(ui_view_update(view, state, NOW), "a field was refused");
    // A head with a name and words, a seam and a row of keys
    const float block = COMPOUND_WORDED_HEAD_HEIGHT + 1.5F + COMPOUND_KEYS_HEIGHT;
    CHECK(fabsf(compound_field_top(state, 1) - block - 1.5F) < EXACT, "the way begins at %g",
          (double)compound_field_top(state, 1));
    const ui_rect way = place_of(view, 1U, COMPOUND_WAY_TILE);
    CHECK(fabsf(way.y - compound_field_top(state, 1)) < EXACT, "it lies at %g", (double)way.y);
    CHECK(fabsf(way.w - 372.5F) < EXACT, "it is %g wide", (double)way.w);
    const float form = compound_field_top(state, 2);
    CHECK(fabsf(form - way.y - COMPOUND_WAY_HEIGHT - 1.5F) < EXACT, "the form begins at %g", (double)form);
    CHECK(compound_field_height(state) > form + 60.0F, "the field is %g high", (double)compound_field_height(state));
    ui_view_close(view);
}

/**
 * @brief The head of a block stays at the top of the opening while its keys are in sight, and leaves with them.
 * @param given the field
 */
static void a_head_stays_in_sight(const compound_field *given) {
    compound_field state = *given;
    ui_view *const view = ui_view_open(compound_field_kind(), NULL);
    CHECK(ui_view_update(view, &state, NOW), "a field was refused");
    CHECK(fabsf(place_of(view, 0U, COMPOUND_BLOCK_HEAD).y) < 2.0F, "it does not begin at the top");
    state.covered = 30.0F;
    CHECK(ui_view_update(view, &state, NOW), "a scrolled field was refused");
    CHECK(fabsf(place_of(view, 0U, COMPOUND_BLOCK_HEAD).y - 30.0F) < 2.0F, "it lies at %g",
          (double)place_of(view, 0U, COMPOUND_BLOCK_HEAD).y);
    state.covered = 400.0F;
    CHECK(ui_view_update(view, &state, NOW), "a field that is gone was refused");
    CHECK(place_of(view, 0U, COMPOUND_BLOCK_HEAD).y < 114.0F, "it left its block");
    ui_view_close(view);
}

/**
 * @brief Presses a place and lifts there.
 * @param view the field
 * @param x    the place
 * @param y    the same downwards
 * @return the action of lifting
 */
static ui_action tapped(ui_view *view, float x, float y) {
    ui_press press = {.step = UI_PRESS_DOWN, .x = x, .y = y, .time = NOW};
    (void)ui_view_press(view, &press);
    press.step = UI_PRESS_UP;
    return ui_view_press(view, &press);
}

/**
 * @brief An action names its item and what that item says.
 * @param state the field
 */
static void a_press_names_its_item(const compound_field *state) {
    ui_view *const view = ui_view_open(compound_field_kind(), NULL);
    CHECK(ui_view_update(view, state, NOW), "a field was refused");
    ui_action action = tapped(view, UNIT + 40.0F, 90.0F);
    CHECK(action.name == ui_member_name(1U, COMPOUND_BLOCK_PRESSED) && fabsf(action.value - 1.0F) < EXACT, "the key answers %u",
          (unsigned)action.name);
    action = tapped(view, 100.0F, compound_field_top(state, 1) + 20.0F);
    CHECK(action.name == ui_member_name(2U, CONTROL_KEY_PRESSED), "the way answers %u", (unsigned)action.name);
    const ui_press press = {.step = UI_PRESS_DOWN, .x = 60.0F, .y = compound_field_height(state) - 20.0F, .time = NOW};
    action = ui_view_press(view, &press);
    CHECK(action.name == ui_member_name(3U, COMPOUND_FORM_PLACED), "the form answers %u", (unsigned)action.name);
    ui_view_close(view);
}

/**
 * @brief The place of a preview moves with its block, and other items have none.
 * @param font any font
 */
static void a_preview_has_a_place(const ui_font *font) {
    page made;
    fill(font, &made);
    made.block.previews = true;
    const compound_field_item turned[] = {{.way = &made.way}, {.block = &made.block}};
    compound_field state = field_of(&made);
    state.items = turned;
    state.count = 2;
    const ui_rect place = compound_field_preview(&state, 1);
    CHECK(place.w > 0.0F && place.y > compound_field_top(&state, 1), "it lies at %g", (double)place.y);
    CHECK(place.y + place.h <= compound_field_height(&state), "it leaves the field");
    CHECK(!(compound_field_preview(&state, 0).w > 0.0F), "a way has a preview");
}

/**
 * @brief Fields nobody can show are refused.
 * @param good one that can be shown
 */
static void an_impossible_field_is_refused(const compound_field *good) {
    const compound_field_item both = {.block = good->items[0].block, .way = good->items[1].way};
    const compound_field_item none = {0};
    compound_field wrong[] = {*good, *good, *good, *good, *good, *good};
    wrong[0].count = 0;
    wrong[1].items = NULL;
    wrong[2].items = &both;
    wrong[2].count = 1;
    wrong[3].items = &none;
    wrong[3].count = 1;
    wrong[4].covered = NAN;
    wrong[5].raster.unit = 0.0F;
    ui_view *const view = ui_view_open(compound_field_kind(), NULL);
    for (int index = 0; index < 6; index++) {
        CHECK(!ui_view_update(view, &wrong[index], NOW), "field %d was shown", index);
    }
    ui_view_close(view);
}

void test_field(const char *assets) {
    ui_font *const font = open_font(assets, "inter.ttf");
    page made;
    fill(font, &made);
    const compound_field state = field_of(&made);
    items_lie_below_each_other(&state);
    a_head_stays_in_sight(&state);
    a_press_names_its_item(&state);
    a_preview_has_a_place(font);
    an_impossible_field_is_refused(&state);
    ui_font_close(font);
}
