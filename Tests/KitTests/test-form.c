/**
 * @file test-form.c
 * @brief A form: its size, where its fields and keys lie, and what it answers.
 */
#include "check.h"
#include <compounds/form.h>
#include <math.h>
#include <ui/member.h>

/** @brief Any time, because nothing here moves by itself. */
#define NOW 100.0
/** @brief Width of a column in these tests in points. */
#define UNIT 92.0F
/** @brief How much two places may differ, in points. */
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
 * @brief Where the first part of a member lies.
 * @param view   the form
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
 * @brief The fields lie below their labels, and the key is as high as all of them.
 * @param state the form
 */
static void a_form_has_its_places(const compound_form *state) {
    ui_view *const view = ui_view_open(compound_form_kind(), NULL);
    CHECK(ui_view_update(view, state, NOW), "a form was refused");
    CHECK(fabsf(compound_form_height(state) - 187.5F) < EXACT, "it is %g high", (double)compound_form_height(state));
    const ui_rect label = place_of(view, COMPOUND_FORM_LABEL + 1);
    const ui_rect field = place_of(view, COMPOUND_FORM_WRITING + 1);
    CHECK(fabsf(label.x - 18.0F) < EXACT && fabsf(label.y - 122.5F) < EXACT, "the second label begins at %g", (double)label.y);
    CHECK(fabsf(field.x - 12.0F) < EXACT && fabsf(field.y - 139.5F) < EXACT, "its field begins at %g", (double)field.y);
    CHECK(fabsf(field.w - 255.0F) < EXACT && fabsf(field.h - 36.0F) < EXACT, "it is %g wide", (double)field.w);
    const ui_rect key = place_of(view, COMPOUND_FORM_KEY);
    CHECK(fabsf(key.x - 280.5F) < EXACT && fabsf(key.h - 138.0F) < EXACT, "the key is %g high", (double)key.h);
    CHECK(fabsf(place_of(view, COMPOUND_FORM_WORD).x - key.x) < EXACT, "its word is not above it");
    ui_view_close(view);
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
    a_form_has_its_places(&state);
    a_form_tells_what_is_meant(&state);
    an_impossible_form_is_refused(&state);
    ui_font_close(font);
}
