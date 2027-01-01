/**
 * @file form.c
 * @brief A form: where its labels, its fields and its keys lie, and which field a press belongs to.
 */
#include "head.h"
#include "tiles.h"
#include <compounds/form.h>

/** @brief Points between the tile and its fields at both ends. */
#define BESIDE 12.0F
/** @brief Points above the first label. */
#define ABOVE 10.0F
/** @brief Points below the last field. */
#define BELOW 12.0F
/** @brief Points between a field and the next label. */
#define BETWEEN 10.0F
/** @brief Points between a label and its field. */
#define BELOW_LABEL 3.0F
/** @brief Height of a field in points. */
#define FIELD_HEIGHT 36.0F
/** @brief Radius of the corners of a field, which is also how far a label is moved in, in points. */
#define FIELD_CORNER 6.0F
/** @brief The most parts all members together show: up to six of each field, eight of each key, and few for the head. */
#define MOST_PARTS 80

/**
 * @brief How far one field begins below the one before it.
 * @param state the state
 * @return the points, with the gap between both
 */
static float field_step(const compound_form *state) { return state->word_type.line + BELOW_LABEL + FIELD_HEIGHT + BETWEEN; }

/**
 * @brief How high the tile with the fields is.
 * @param state the state
 * @return the height in points
 */
static float tile_height(const compound_form *state) {
    return ABOVE + (float)state->field_count * field_step(state) - BETWEEN + BELOW;
}

/**
 * @brief Where the tile begins, below the head.
 * @param state the state, whose keys are there
 * @return the place in points, 0 without a head
 */
static float tile_top(const compound_form *state) {
    return compound_below_head(compound_head_height(state->name, compound_is_worded(state->keys, state->key_count)));
}

float compound_form_height(const compound_form *state) { return tile_top(state) + tile_height(state); }

/**
 * @brief Adds a field with its label.
 * @param gathering the arrangement
 * @param state     the state
 * @param index     place of the field
 * @param width     its width in points
 */
static void add_field(ui_gathering *gathering, const compound_form *state, int index, float width) {
    const compound_form_field *const field = &state->fields[index];
    const float top = tile_top(state) + ABOVE + (float)index * field_step(state);
    const control_label label = {.metal = state->metal,
                                 .type = state->word_type,
                                 .text = field->label,
                                 .width = width - 2.0F * FIELD_CORNER,
                                 .dimmed = field->writing.locked};
    ui_members_add(gathering, COMPOUND_FORM_LABEL + (uint32_t)index, control_label_kind(), &label, BESIDE + FIELD_CORNER, top);
    const float below = top + state->word_type.line + BELOW_LABEL;
    const control_recess recess = {
        .metal = state->metal, .form = CONTROL_WRITING_RECESS, .corner = FIELD_CORNER, .active = field->writing.active};
    compound_add_recess(gathering, COMPOUND_FORM_RECESS + (uint32_t)index, recess, (ui_rect){BESIDE, below, width, FIELD_HEIGHT});
    control_writing writing = field->writing;
    writing.metal = state->metal;
    writing.width = width;
    writing.height = FIELD_HEIGHT;
    ui_members_add(gathering, COMPOUND_FORM_WRITING + (uint32_t)index, control_writing_kind(), &writing, BESIDE, below);
}

/**
 * @brief Adds everything a form consists of. The head comes last, because the rest passes below it.
 * @param gathering the arrangement
 * @param state     the state, whose columns, fields and keys are there
 */
static void gather(ui_gathering *gathering, const compound_form *state) {
    const int columns = state->raster.columns - state->key_count;
    const float top = tile_top(state);
    const float height = tile_height(state);
    const float width = compound_raster_span(&state->raster, columns);
    compound_add_tile(gathering, COMPOUND_FORM_TILE, state->metal, (ui_rect){0.0F, top, width, height});
    for (int index = 0; index < state->field_count; index++) {
        add_field(gathering, state, index, width - 2.0F * BESIDE);
    }
    const char *words[COMPOUND_FORM_KEYS] = {0};
    for (int index = 0; index < state->key_count; index++) {
        const ui_rect place = {compound_column_start(&state->raster, columns + index), top, state->raster.unit, height};
        compound_add_key(gathering, COMPOUND_FORM_KEY + (uint32_t)index, &state->keys[index].key, state->metal, place);
        words[index] = state->keys[index].word;
    }
    if (top > 0.0F) {
        const compound_head head = {.metal = state->metal,
                                    .raster = &state->raster,
                                    .name = state->name,
                                    .name_type = state->name_type,
                                    .words = compound_is_worded(state->keys, state->key_count) ? words : NULL,
                                    .word_type = state->word_type,
                                    .from = columns,
                                    .count = state->key_count};
        const compound_head_numbers numbers = {COMPOUND_FORM_HEAD, COMPOUND_FORM_NAME, COMPOUND_FORM_WORD};
        compound_add_head(gathering, &head, numbers, 0.0F, top + height, state->covered);
    }
}

/**
 * @brief Whether a state can be shown, as ui_kind::fits says.
 * @param given the state, a ::compound_form
 * @return false when a number is out of range or a member refuses its state
 */
static bool fits(const void *given) {
    const compound_form *const state = given;
    const bool filled = state->fields != NULL && state->field_count >= 1 && state->field_count <= COMPOUND_FORM_FIELDS;
    const bool ended = state->keys != NULL && state->key_count >= 1 && state->key_count <= COMPOUND_FORM_KEYS;
    if (!filled || !ended || !compound_raster_fits(&state->raster) || !isfinite(state->covered)) {
        return false;
    }
    ui_gathering trial = ui_members_trial();
    gather(&trial, state);
    return ui_members_fit(&trial);
}

/**
 * @brief Arranges a form, as ui_kind::arrange says.
 * @param memory  its ::ui_members
 * @param given   its new state, a ::compound_form
 * @param time    now
 * @param letters help of the host with letters
 * @param parts   receives the parts of its members
 * @return the parts
 */
static ui_arranged arrange(void *memory, const void *given, double time, const ui_letters *letters, ui_part *parts) {
    ui_gathering gathering = ui_members_begin(memory, time, letters, parts, MOST_PARTS);
    gather(&gathering, given);
    return ui_members_end(&gathering);
}

/**
 * @brief Answers a press, as ui_kind::press says.
 * @param memory its ::ui_members
 * @param part   the part, or NULL
 * @param press  what happened
 * @return the action of a key or a field, as `compounds/form.h` names it
 */
static ui_action press_form(void *memory, const ui_part *part, const ui_press *press) {
    const ui_answer answer = ui_members_press(memory, part, press);
    if (answer.action.name == UI_ACTION_NONE) {
        return answer.action;
    }
    if (answer.number >= COMPOUND_FORM_WRITING) {
        const uint32_t first = answer.action.name == CONTROL_WRITING_PLACED ? COMPOUND_FORM_PLACED : COMPOUND_FORM_EXTENDED;
        return (ui_action){first + answer.number - COMPOUND_FORM_WRITING, answer.action.value};
    }
    return (ui_action){COMPOUND_FORM_PRESSED, (float)(answer.number - COMPOUND_FORM_KEY)};
}

const ui_kind *compound_form_kind(void) {
    static const ui_kind kind = {.memory = sizeof(ui_members),
                                 .most_parts = MOST_PARTS,
                                 .fits = fits,
                                 .arrange = arrange,
                                 .paint = ui_members_paint,
                                 .press = press_form,
                                 .close = ui_members_close};
    return &kind;
}
