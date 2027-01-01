/**
 * @file way.c
 * @brief A way to another page: how its name and its note share the room, and what stands at both ends.
 */
#include "lamps.h"
#include "words.h"
#include <compounds/raster.h>
#include <compounds/way.h>
#include <controls/picture.h>
#include <controls/tile.h>
#include <kit/number.h>

/** @brief Points between the left edge and the first thing on the tile. */
#define BEFORE 12.0F
/** @brief Points between the right edge and the last one. */
#define AFTER 14.0F
/** @brief Points between two things side by side. */
#define BETWEEN 10.0F
/** @brief Points above and below a picture or two lines at least. */
#define ABOVE 9.0F
/** @brief Width and height of a picture in points. */
#define PICTURE_SIZE 48.0F
/** @brief Radius of its corners. */
#define PICTURE_CORNER 10.0F
/** @brief Width and height of the sign at the end in points. */
#define SIGN_SIZE 20.0F
/** @brief The share of the room a note keeps beside a long name. */
#define NOTE_SHARE (1.0F / 3.0F)
/** @brief The most parts all members together show. */
#define MOST_PARTS 12

/** @brief The room that is still free on a way. */
typedef struct {
    float left;   /**< @brief Where it begins, in points. */
    float right;  /**< @brief Where it ends. */
    float middle; /**< @brief The line everything is centered on, downwards. */
} free_room;

float compound_way_height(const compound_way *state) {
    const float lines = state->name_type.line + (compound_has_words(state->line) ? state->line_type.line : 0.0F);
    const float highest = state->picture != NULL ? ui_number_most(PICTURE_SIZE, lines) : lines;
    const bool higher = state->picture != NULL || compound_has_words(state->line);
    return higher ? highest + 2.0F * ABOVE : COMPOUND_WAY_HEIGHT;
}

/**
 * @brief Adds the tile, which is the key.
 * @param gathering the arrangement
 * @param state     the state
 */
static void add_tile(ui_gathering *gathering, const compound_way *state) {
    const control_key tile = {.metal = state->metal,
                              .shape = CONTROL_TILE_KEY,
                              .width = state->width,
                              .height = compound_way_height(state),
                              .left_corner = CONTROL_INNER_CORNER,
                              .right_corner = CONTROL_INNER_CORNER,
                              .use = state->lamp.there ? CONTROL_CHOOSES : CONTROL_ACTS,
                              .on = state->lamp.there && state->open,
                              .locked = state->locked,
                              .focused = state->focused};
    ui_members_add(gathering, COMPOUND_WAY_TILE, control_key_kind(), &tile, -CONTROL_KEY_ROOM, -CONTROL_KEY_ROOM);
}

/**
 * @brief Adds what stands at both ends.
 * @param gathering the arrangement
 * @param state     the state
 * @param room      the free room, which gets smaller
 */
static void add_ends(ui_gathering *gathering, const compound_way *state, free_room *room) {
    if (state->picture != NULL) {
        const control_picture picture = {.picture = state->picture,
                                         .width = PICTURE_SIZE,
                                         .height = PICTURE_SIZE,
                                         .corner = PICTURE_CORNER,
                                         .dimmed = state->locked};
        ui_members_add(gathering, COMPOUND_WAY_PICTURE, control_picture_kind(), &picture, room->left,
                       room->middle - PICTURE_SIZE / 2.0F);
        room->left += PICTURE_SIZE + BETWEEN;
    }
    if (state->lamp.there) {
        const compound_lamp_place place = {.metal = state->metal,
                                           .bed = CONTROL_LAMP_IN_TILE,
                                           .size = CONTROL_LAMP_SIZE,
                                           .left = room->right - CONTROL_LAMP_SIZE,
                                           .middle = room->middle};
        compound_add_lamp(gathering, COMPOUND_WAY_LAMP, &state->lamp, state->lamp.strength, place);
        room->right -= CONTROL_LAMP_SIZE + BETWEEN;
    } else if (state->sign.path != NULL) {
        const control_drawing sign = {
            .metal = state->metal, .outline = state->sign, .width = SIGN_SIZE, .height = SIGN_SIZE, .dimmed = state->locked};
        ui_members_add(gathering, COMPOUND_WAY_SIGN, control_sign_kind(), &sign, room->right - SIGN_SIZE,
                       room->middle - SIGN_SIZE / 2.0F);
        room->right -= SIGN_SIZE + BETWEEN;
    }
}

/**
 * @brief Adds the note at the right end of the free room.
 * @param gathering the arrangement
 * @param state     the state, which has a note
 * @param name      width of the name, when it has all the room it needs
 * @param room      the free room, which gets smaller
 */
static void add_note(ui_gathering *gathering, const compound_way *state, float name, free_room *room) {
    control_label note = {.metal = state->metal,
                          .ink = CONTROL_SOFT_INK,
                          .type = state->note_type,
                          .text = state->note,
                          .side = CONTROL_RIGHT,
                          .dimmed = state->locked};
    const float whole = room->right - room->left;
    const float most = ui_number_most(whole - name - BETWEEN, whole * NOTE_SHARE);
    note.width = ui_number_least(control_label_width(&note), most);
    ui_members_add(gathering, COMPOUND_WAY_NOTE, control_label_kind(), &note, room->right - note.width,
                   room->middle - note.type.line / 2.0F);
    room->right -= note.width + BETWEEN;
}

/**
 * @brief Adds everything a way consists of.
 * @param gathering the arrangement
 * @param state     the state
 */
static void gather(ui_gathering *gathering, const compound_way *state) {
    add_tile(gathering, state);
    free_room room = {BEFORE, state->width - AFTER, compound_way_height(state) / 2.0F};
    add_ends(gathering, state, &room);
    control_label name = {.metal = state->metal, .type = state->name_type, .text = state->name, .dimmed = state->locked};
    if (compound_has_words(state->note)) {
        add_note(gathering, state, control_label_width(&name), &room);
    }
    name.width = room.right - room.left;
    const float below = compound_has_words(state->line) ? state->line_type.line : 0.0F;
    const float top = room.middle - (name.type.line + below) / 2.0F;
    ui_members_add(gathering, COMPOUND_WAY_NAME, control_label_kind(), &name, room.left, top);
    if (compound_has_words(state->line)) {
        control_label line = name;
        line.ink = CONTROL_SOFT_INK;
        line.type = state->line_type;
        line.text = state->line;
        ui_members_add(gathering, COMPOUND_WAY_LINE, control_label_kind(), &line, room.left, top + name.type.line);
    }
}

/**
 * @brief Whether a state can be shown, as ui_kind::fits says.
 * @param given the state, a ::compound_way
 * @return false when a member refuses its own state
 */
static bool fits(const void *given) {
    ui_gathering trial = ui_members_trial();
    gather(&trial, given);
    return ui_members_fit(&trial);
}

/**
 * @brief Arranges a way, as ui_kind::arrange says.
 * @param memory  its ::ui_members
 * @param given   its new state, a ::compound_way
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
 * @return the action of its tile
 */
static ui_action press_way(void *memory, const ui_part *part, const ui_press *press) {
    return ui_members_press(memory, part, press).action;
}

const ui_kind *compound_way_kind(void) {
    static const ui_kind kind = {.memory = sizeof(ui_members),
                                 .most_parts = MOST_PARTS,
                                 .fits = fits,
                                 .arrange = arrange,
                                 .paint = ui_members_paint,
                                 .press = press_way,
                                 .close = ui_members_close};
    return &kind;
}
