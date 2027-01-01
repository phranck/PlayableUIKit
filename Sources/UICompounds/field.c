/**
 * @file field.c
 * @brief A field: it stacks its items and tells each how much of it has scrolled out of the opening.
 */
#include "tiles.h"
#include <compounds/field.h>

/**
 * @brief A block with what the field gives it.
 * @param state the field
 * @param block the block of the host
 * @param top   where it begins in points
 * @return the state of the member
 */
static compound_block block_of(const compound_field *state, const compound_block *block, float top) {
    compound_block own = *block;
    own.metal = state->metal;
    own.raster = state->raster;
    own.covered = state->covered - top;
    return own;
}

/**
 * @brief A way with what the field gives it.
 * @param state the field
 * @param way   the way of the host
 * @return the state of the member
 */
static compound_way way_of(const compound_field *state, const compound_way *way) {
    compound_way own = *way;
    own.metal = state->metal;
    own.width = compound_raster_span(&state->raster, state->raster.columns);
    return own;
}

/**
 * @brief A form with what the field gives it.
 * @param state the field
 * @param form  the form of the host
 * @param top   where it begins in points
 * @return the state of the member
 */
static compound_form form_of(const compound_field *state, const compound_form *form, float top) {
    compound_form own = *form;
    own.metal = state->metal;
    own.raster = state->raster;
    own.covered = state->covered - top;
    return own;
}

/**
 * @brief How high an item is.
 * @param state the field
 * @param item  the item
 * @return the height in points
 */
static float item_height(const compound_field *state, const compound_field_item *item) {
    if (item->block != NULL) {
        const compound_block block = block_of(state, item->block, 0.0F);
        return compound_block_height(&block);
    }
    if (item->form != NULL) {
        const compound_form form = form_of(state, item->form, 0.0F);
        return compound_form_height(&form);
    }
    const compound_way way = way_of(state, item->way);
    return compound_way_height(&way);
}

float compound_field_top(const compound_field *state, int index) {
    float top = 0.0F;
    for (int before = 0; before < index; before++) {
        top += item_height(state, &state->items[before]) + CONTROL_SEAM;
    }
    return top;
}

float compound_field_height(const compound_field *state) { return compound_field_top(state, state->count) - CONTROL_SEAM; }

ui_rect compound_field_preview(const compound_field *state, int index) {
    const compound_field_item *const item = &state->items[index];
    if (item->block == NULL || !item->block->previews) {
        return (ui_rect){0};
    }
    const float top = compound_field_top(state, index);
    const compound_block block = block_of(state, item->block, top);
    return ui_rect_moved(compound_block_preview(&block), 0.0F, top);
}

/**
 * @brief Adds an item.
 * @param gathering the arrangement
 * @param state     the field
 * @param index     place of the item
 * @param top       where it begins in points
 */
static void add_item(ui_gathering *gathering, const compound_field *state, int index, float top) {
    const compound_field_item *const item = &state->items[index];
    const uint32_t number = (uint32_t)index + 1U;
    if (item->block != NULL) {
        const compound_block block = block_of(state, item->block, top);
        ui_members_add(gathering, number, compound_block_kind(), &block, 0.0F, top);
    } else if (item->form != NULL) {
        const compound_form form = form_of(state, item->form, top);
        ui_members_add(gathering, number, compound_form_kind(), &form, 0.0F, top);
    } else {
        const compound_way way = way_of(state, item->way);
        ui_members_add(gathering, number, compound_way_kind(), &way, 0.0F, top);
    }
}

/**
 * @brief Whether a state can be shown, as ui_kind::fits says.
 * @param given the state, a ::compound_field
 * @return false when a number is out of range, an item is not exactly one thing or refuses its state
 */
static bool fits(const void *given) {
    const compound_field *const state = given;
    if (!compound_raster_fits(&state->raster) || !isfinite(state->covered) || state->items == NULL || state->count < 1 ||
        state->count > COMPOUND_FIELD_ITEMS) {
        return false;
    }
    ui_gathering trial = ui_members_trial();
    for (int index = 0; index < state->count; index++) {
        const compound_field_item *const item = &state->items[index];
        const int things = (item->block != NULL ? 1 : 0) + (item->way != NULL ? 1 : 0) + (item->form != NULL ? 1 : 0);
        if (things != 1) {
            return false;
        }
        // Its height is only known once it can be shown, and a trial asks for no place
        add_item(&trial, state, index, 0.0F);
    }
    return ui_members_fit(&trial);
}

/**
 * @brief Arranges a field, as ui_kind::arrange says.
 * @param memory  its ::ui_members
 * @param given   its new state, a ::compound_field
 * @param time    now
 * @param letters help of the host with letters
 * @param parts   receives the parts of its items
 * @return the parts
 */
static ui_arranged arrange(void *memory, const void *given, double time, const ui_letters *letters, ui_part *parts) {
    const compound_field *const state = given;
    ui_gathering gathering = ui_members_begin(memory, time, letters, parts, COMPOUND_FIELD_PARTS);
    float top = 0.0F;
    for (int index = 0; index < state->count; index++) {
        add_item(&gathering, state, index, top);
        top += item_height(state, &state->items[index]) + CONTROL_SEAM;
    }
    return ui_members_end(&gathering);
}

/**
 * @brief Answers a press, as ui_kind::press says.
 * @param memory its ::ui_members
 * @param part   the part, or NULL
 * @param press  what happened
 * @return the action of an item, whose name also holds the number of the item
 */
static ui_action press_field(void *memory, const ui_part *part, const ui_press *press) {
    const ui_answer answer = ui_members_press(memory, part, press);
    if (answer.action.name == UI_ACTION_NONE) {
        return answer.action;
    }
    return (ui_action){ui_member_name(answer.number, answer.action.name), answer.action.value};
}

const ui_kind *compound_field_kind(void) {
    static const ui_kind kind = {.memory = sizeof(ui_members),
                                 .most_parts = COMPOUND_FIELD_PARTS,
                                 .fits = fits,
                                 .arrange = arrange,
                                 .paint = ui_members_paint,
                                 .press = press_field,
                                 .close = ui_members_close};
    return &kind;
}
