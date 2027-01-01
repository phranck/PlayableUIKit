/**
 * @file test-form.c
 * @brief A form: which field and which key it answers with, and which forms are refused.
 */
#include "check.h"
#include <compounds/form.h>
#include <math.h>

/** @brief Any time, because nothing here moves by itself. */
#define NOW 100.0
/** @brief Width of a column in these tests in points. */
#define UNIT 92.0F
/** @brief How much two numbers may differ. */
#define EXACT 0.001F
/** @brief Number of fields of the form in these tests. */
#define FIELDS 2

/** @brief The key that ends the form of these tests. */
static const compound_block_key SEND = {.word = "ANMELDEN", .key = {.key = {.color = CONTROL_GREEN_CAP}}};

/**
 * @brief The fields of a form to sign in.
 * @param font   any font
 * @param fields receives them
 */
static void fill(const ui_font *font, compound_form_field fields[FIELDS]) {
    const control_writing writing = {
        .type = {.font = font, .size = 16.0F, .line = 20.0F}, .text = "tim", .mark = 3, .anchor = 3, .active = true};
    fields[0] = (compound_form_field){.label = "NAME", .writing = writing};
    fields[1] = (compound_form_field){.label = "PASSWORT", .writing = writing};
    fields[1].writing.hidden = true;
    fields[1].writing.active = false;
}

/**
 * @brief A form with these fields.
 * @param font   any font
 * @param fields its fields
 * @return its state
 */
static compound_form form_of(const ui_font *font, const compound_form_field fields[FIELDS]) {
    return (compound_form){.raster = {COMPOUND_LEAST_COLUMNS, UNIT},
                           .name = "KONTO LOGIN",
                           .name_type = {.font = font, .size = 14.0F, .line = 16.0F},
                           .word_type = {.font = font, .size = 12.0F, .line = 14.0F},
                           .fields = fields,
                           .field_count = FIELDS,
                           .keys = &SEND,
                           .key_count = 1};
}

/**
 * @brief A press on a field names the field and the place in it, and one on the key ends the form.
 * @param state the form
 */
static void a_form_tells_what_is_meant(const compound_form *state) {
    ui_view *const view = ui_view_open(compound_form_kind(), NULL);
    CHECK(ui_view_update(view, state, NOW), "a form was refused");
    ui_press press = {.step = UI_PRESS_DOWN, .x = 200.0F, .y = 150.0F, .time = NOW};
    ui_action action = ui_view_press(view, &press);
    CHECK(action.name == COMPOUND_FORM_PLACED + 1 && fabsf(action.value - 3.0F) < EXACT, "action %u goes to %g",
          (unsigned)action.name, (double)action.value);
    press.step = UI_PRESS_MOVED;
    press.x = 0.0F;
    action = ui_view_press(view, &press);
    CHECK(action.name == COMPOUND_FORM_EXTENDED + 1 && action.value < EXACT, "action %u goes to %g", (unsigned)action.name,
          (double)action.value);
    press.step = UI_PRESS_UP;
    (void)ui_view_press(view, &press);
    press = (ui_press){.step = UI_PRESS_DOWN, .x = 372.0F, .y = 186.0F, .time = NOW};
    (void)ui_view_press(view, &press);
    press.step = UI_PRESS_UP;
    action = ui_view_press(view, &press);
    CHECK(action.name == COMPOUND_FORM_PRESSED && action.value < EXACT, "the key answers with %u", (unsigned)action.name);
    ui_view_close(view);
}

/**
 * @brief Forms nobody can show are refused.
 * @param good one that can be shown
 */
static void an_impossible_form_is_refused(const compound_form *good) {
    compound_form wrong[] = {*good, *good, *good, *good, *good, *good};
    wrong[0].field_count = 0;
    wrong[1].fields = NULL;
    wrong[2].key_count = COMPOUND_FORM_KEYS + 1;
    wrong[3].raster.columns = COMPOUND_FORM_KEYS;
    wrong[4].covered = NAN;
    wrong[5].word_type.font = NULL;
    ui_view *const view = ui_view_open(compound_form_kind(), NULL);
    for (int index = 0; index < 6; index++) {
        CHECK(!ui_view_update(view, &wrong[index], NOW), "form %d was shown", index);
    }
    ui_view_close(view);
}

void test_form(const char *assets) {
    ui_font *const font = open_font(assets, "inter.ttf");
    compound_form_field fields[FIELDS];
    fill(font, fields);
    const compound_form state = form_of(font, fields);
    a_form_tells_what_is_meant(&state);
    an_impossible_form_is_refused(&state);
    ui_font_close(font);
}
