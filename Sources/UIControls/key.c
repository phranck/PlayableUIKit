/**
 * @file key.c
 * @brief A key: what it remembers of a press, when it is down, and when it asks the host for something.
 */
#include "caps.h"
#include "ring.h"
#include "shades.h"
#include <kit/kind.h>

/** @brief What a key remembers. */
typedef struct {
    control_key shown; /**< @brief The last state. */
    bool pressed;      /**< @brief True while a pointer or finger holds it down. */
    bool down;         /**< @brief Whether its picture shows it down. */
    uint32_t cap;      /**< @brief Number of its picture, #UI_PICTURE_NONE before the first state. */
    uint32_t ring;     /**< @brief Number of the picture of its ring. */
} remembered;

/** @brief What aids call a key for each of its uses. */
static const ui_aid_role ROLES[] = {
    [CONTROL_ACTS] = UI_AID_BUTTON, [CONTROL_SWITCHES] = UI_AID_SWITCH, [CONTROL_CHOOSES] = UI_AID_CHOICE};

/**
 * @brief Whether a number of a host names a shape, and whether everything that shape needs is there.
 * @param state the state
 * @return false for an unknown shape and for a picture key without a picture
 */
static bool has_shape(const control_key *state) {
    switch (state->shape) {
    case CONTROL_DISH:
    case CONTROL_OVAL:
    case CONTROL_ROUND:
    case CONTROL_SQUARE:
    case CONTROL_FLAT:
    case CONTROL_TILE_KEY:
        return true;
    case CONTROL_PICTURE_KEY:
        return state->picture != NULL;
    }
    return false;
}

/**
 * @brief Whether the area a key reaches can be used.
 * @param reach the area
 * @return true for none and for one with usable numbers
 */
static bool reach_fits(ui_rect reach) {
    return ui_length_fits(reach.w) && ui_length_fits(reach.h) && ui_length_fits(fabsf(reach.x)) && ui_length_fits(fabsf(reach.y));
}

/**
 * @brief Whether a state can be shown, as ui_kind::fits says.
 * @param given the state, a ::control_key
 * @return false when a number of it is out of range
 */
static bool fits(const void *given) {
    const control_key *const state = given;
    const bool used = state->use == CONTROL_ACTS || state->use == CONTROL_SWITCHES || state->use == CONTROL_CHOOSES;
    return control_is_metal(state->metal) && has_shape(state) && used && control_is_cap_color(state->color) &&
           ui_side_fits(state->width, CONTROL_KEY_ROOM) && ui_side_fits(state->height, CONTROL_KEY_ROOM) &&
           ui_length_fits(state->left_corner) && ui_length_fits(state->right_corner) && reach_fits(state->reach);
}

/**
 * @brief Numbers the pictures for a new state.
 * @param key   the key with its last state
 * @param state the new state
 * @param down  whether it is down now
 */
static void number_pictures(remembered *key, const control_key *state, bool down) {
    const control_key *const shown = &key->shown;
    const bool changed = fabsf(state->width - shown->width) > 0.0F || fabsf(state->height - shown->height) > 0.0F ||
                         state->metal != shown->metal || state->shape != shown->shape ||
                         fabsf(state->left_corner - shown->left_corner) > 0.0F ||
                         fabsf(state->right_corner - shown->right_corner) > 0.0F;
    key->cap = ui_picture_number(key->cap, changed || state->color != shown->color || state->picture != shown->picture ||
                                               down != key->down);
    key->ring = ui_picture_number(key->ring, changed);
}

/**
 * @brief Arranges a key, as ui_kind::arrange says.
 * @param memory  the key
 * @param given   its new state, a ::control_key
 * @param time    not needed, because a key changes at once
 * @param letters not needed, because a key has no text
 * @param parts   receives the key, its ring while it is focused, and its reach where it has one
 * @return the parts
 */
static ui_arranged arrange(void *memory, const void *given, double time, const ui_letters *letters, ui_part *parts) {
    (void)time;
    (void)letters;
    remembered *const key = memory;
    const control_key *const state = given;
    const bool down = state->down || key->pressed;
    number_pictures(key, state, down);
    key->shown = *state;
    key->down = down;
    const ui_rect cap = {CONTROL_KEY_ROOM, CONTROL_KEY_ROOM, state->width, state->height};
    ui_part *next = parts;
    *next++ =
        (ui_part){.name = CONTROL_KEY_CAP, .picture = key->cap, .place = ui_rect_grown(cap, control_cap_room(state->shape))};
    if (state->focused) {
        *next++ = (ui_part){.name = CONTROL_KEY_RING, .picture = key->ring, .place = ui_rect_grown(cap, CONTROL_RING_ROOM)};
    }
    ui_part *taker = parts;
    if (state->reach.w > 0.0F) {
        taker = next++;
        taker->name = CONTROL_KEY_REACH;
        taker->place = ui_rect_moved(state->reach, cap.x, cap.y);
    }
    taker->touch = UI_TOUCH_TAKES;
    taker->aid = (ui_aid){
        .role = ROLES[state->use], .disabled = state->locked, .value = state->use != CONTROL_ACTS && state->on ? 1.0F : 0.0F};
    return (ui_arranged){(int)(next - parts), INFINITY};
}

/**
 * @brief Paints a part of a key, as ui_kind::paint says.
 * @param memory the key
 * @param part   the part
 * @param target its clear picture
 */
static void paint(const void *memory, const ui_part *part, ui_target *target) {
    const remembered *const key = memory;
    const control_key *const state = &key->shown;
    const ui_rect whole = ui_target_area(target);
    if (part->name == CONTROL_KEY_RING) {
        control_draw_ring(target, state->metal, control_cap_corner(state));
        return;
    }
    control_draw_cap(target, ui_rect_grown(whole, -control_cap_room(state->shape)), state, key->down);
}

/**
 * @brief Answers a press, as ui_kind::press says. The key is down as long as the pointer that holds it is over it.
 * @param memory the key
 * @param part   the key itself or its reach, or NULL for a pointer beside it
 * @param press  what happened
 * @return #CONTROL_KEY_PRESSED when the host has to do what the key is for
 */
static ui_action press_key(void *memory, const ui_part *part, const ui_press *press) {
    remembered *const key = memory;
    bool acts = false;
    switch (press->step) {
    case UI_PRESS_DOWN:
        key->pressed = true;
        acts = key->shown.at_once;
        break;
    case UI_PRESS_MOVED:
        key->pressed = ui_rect_contains(part->place, press->x, press->y);
        break;
    case UI_PRESS_UP:
        acts = !key->shown.at_once && ui_rect_contains(part->place, press->x, press->y);
        key->pressed = false;
        break;
    case UI_PRESS_CANCELED:
        key->pressed = false;
        break;
    case UI_PRESS_CHOSEN:
        acts = true;
        break;
    case UI_PRESS_OVER:
    case UI_PRESS_AWAY:
    case UI_PRESS_ROLLED:
    case UI_PRESS_NOTCHED:
    case UI_PRESS_RAISED:
    case UI_PRESS_LOWERED:
    case UI_PRESS_RAISED_FAR:
    case UI_PRESS_LOWERED_FAR:
    case UI_PRESS_MOST:
    case UI_PRESS_LEAST:
        break;
    }
    return (ui_action){acts ? CONTROL_KEY_PRESSED : UI_ACTION_NONE, 0.0F};
}

const ui_kind *control_key_kind(void) {
    static const ui_kind kind = {
        .memory = sizeof(remembered), .most_parts = 3, .fits = fits, .arrange = arrange, .paint = paint, .press = press_key};
    return &kind;
}
