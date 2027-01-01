/**
 * @file cover.c
 * @brief A cover: its slot, its picture or its initial, and the glass over it.
 */
#include "tiles.h"
#include <compounds/cover.h>
#include <controls/picture.h>

/** @brief The most parts all members together show: two of the glass and one each of the slot and the picture. */
#define MOST_PARTS 4

/**
 * @brief Adds everything a cover consists of.
 * @param gathering the arrangement
 * @param state     the state
 */
static void gather(ui_gathering *gathering, const compound_cover *state) {
    const float room = COMPOUND_COVER_ROOM;
    compound_add_recess(gathering, COMPOUND_COVER_SLOT, (control_recess){.metal = state->metal, .corner = state->corner},
                        (ui_rect){room, room, state->side, state->side});
    if (state->picture != NULL) {
        const control_picture picture = {
            .picture = state->picture, .width = state->side, .height = state->side, .corner = state->corner};
        ui_members_add(gathering, COMPOUND_COVER_PICTURE, control_picture_kind(), &picture, room, room);
    } else {
        const display_initial initial = {
            .text = state->initial, .phosphor = state->phosphor, .side = state->side, .corner = state->corner};
        ui_members_add(gathering, COMPOUND_COVER_INITIAL, display_initial_kind(), &initial, room, room);
    }
    const control_glass glass = {.width = state->side,
                                 .height = state->side,
                                 .corner = state->corner,
                                 .arrows = state->arrows,
                                 .pointed = state->pointed,
                                 .still = state->still};
    ui_members_add(gathering, COMPOUND_COVER_GLASS, control_glass_kind(), &glass, room, room);
}

/**
 * @brief Whether a state can be shown, as ui_kind::fits says.
 * @param given the state, a ::compound_cover
 * @return false when a member refuses its state
 */
static bool fits(const void *given) {
    ui_gathering trial = ui_members_trial();
    gather(&trial, given);
    return ui_members_fit(&trial);
}

/**
 * @brief Arranges a cover, as ui_kind::arrange says.
 * @param memory  its ::ui_members
 * @param given   its new state, a ::compound_cover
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

const ui_kind *compound_cover_kind(void) {
    static const ui_kind kind = {.memory = sizeof(ui_members),
                                 .most_parts = MOST_PARTS,
                                 .fits = fits,
                                 .arrange = arrange,
                                 .paint = ui_members_paint,
                                 .close = ui_members_close};
    return &kind;
}
