/**
 * @file alert.c
 * @brief An alert: where its title, its text and its keys lie.
 */
#include "tiles.h"
#include "words.h"
#include <compounds/alert.h>
#include <kit/number.h>

/** @brief Points beside the title and the text at both ends. */
#define BESIDE 20.0F
/** @brief Points above the title. */
#define ABOVE_TITLE 22.0F
/** @brief Points between the title and the text. */
#define BELOW_TITLE 12.0F
/** @brief Points between the last line and the foot. */
#define ABOVE_FOOT 20.0F
/** @brief Points around the keys in the foot. */
#define AROUND_KEYS 12.0F
/** @brief Points between two keys. */
#define BETWEEN_KEYS 10.0F
/** @brief Points beside the word of a key at both ends. */
#define BESIDE_WORD 16.0F
/** @brief Least width of a key in points. */
#define LEAST_KEY 104.0F
/** @brief Radius of the corners of a key in points. */
#define KEY_CORNER 6.0F
/** @brief The most parts of a key with its recess. */
#define PARTS_OF_KEY 8
/** @brief The most parts of the panel, the title and the text. */
#define OTHER_PARTS 4
/** @brief The most parts all members together show. */
#define MOST_PARTS (COMPOUND_ALERT_KEYS * PARTS_OF_KEY + OTHER_PARTS)

/** @brief Where everything in an alert lies, from the upper left corner of its panel. */
typedef struct {
    float text;                        /**< @brief Upper edge of the text. */
    float foot;                        /**< @brief Upper edge of the foot. */
    float height;                      /**< @brief Height of the whole. */
    ui_rect keys[COMPOUND_ALERT_KEYS]; /**< @brief The keys. */
} layout;

/**
 * @brief The title or the text as a member.
 * @param state the state
 * @param ink   what sort of words they are
 * @param type  how they are set
 * @param words the words
 * @return the state of the member
 */
static control_label words_of(const compound_alert *state, control_ink ink, control_type type, const char *words) {
    return (control_label){.metal = state->metal,
                           .ink = ink,
                           .type = type,
                           .text = words,
                           .width = state->width - 2.0F * BESIDE,
                           .wraps = true,
                           .spoken = true};
}

/**
 * @brief How wide a key has to be for its word.
 * @param key the key, which has a word
 * @return the width in points
 */
static float key_width(const compound_key *key) {
    const control_label word = {.type = key->type, .text = key->word};
    return ui_number_most(control_label_width(&word) + 2.0F * BESIDE_WORD, LEAST_KEY);
}

/**
 * @brief Puts the keys into the foot.
 * @param state the state
 * @param top   where they begin
 * @param keys  receives their places
 * @return how much room they take downwards, in points
 */
static float place_keys(const compound_alert *state, float top, ui_rect keys[COMPOUND_ALERT_KEYS]) {
    const float room = state->width - 2.0F * AROUND_KEYS;
    float taken = -BETWEEN_KEYS;
    for (int index = 0; index < state->count; index++) {
        taken += key_width(&state->keys[index]) + BETWEEN_KEYS;
    }
    const bool stacked = taken > room;
    float x = stacked ? AROUND_KEYS : state->width - AROUND_KEYS - taken;
    float y = top;
    for (int index = 0; index < state->count; index++) {
        keys[index] = (ui_rect){x, y, stacked ? room : key_width(&state->keys[index]), CONTROL_FLAT_HEIGHT};
        if (stacked) {
            y += CONTROL_FLAT_HEIGHT + BETWEEN_KEYS;
        } else {
            x += keys[index].w + BETWEEN_KEYS;
        }
    }
    return stacked ? y - BETWEEN_KEYS - top : CONTROL_FLAT_HEIGHT;
}

/**
 * @brief Finds the place of everything.
 * @param state the state, whose keys are there
 * @return the places
 */
static layout lay_out(const compound_alert *state) {
    layout places = {0};
    const control_label title = words_of(state, CONTROL_PRINT_INK, state->title_type, state->title);
    float below = ABOVE_TITLE + control_label_height(&title);
    if (compound_has_words(state->text)) {
        const control_label text = words_of(state, CONTROL_SOFT_INK, state->text_type, state->text);
        places.text = below + BELOW_TITLE;
        below = places.text + control_label_height(&text);
    }
    places.foot = below + ABOVE_FOOT;
    places.height = places.foot + 2.0F * AROUND_KEYS + place_keys(state, places.foot + AROUND_KEYS, places.keys);
    return places;
}

float compound_alert_height(const compound_alert *state) { return lay_out(state).height; }

/**
 * @brief Adds a key with its recess.
 * @param gathering the arrangement
 * @param state     the state
 * @param index     place of the key
 * @param place     where it lies in the panel
 */
static void add_key(ui_gathering *gathering, const compound_alert *state, int index, ui_rect place) {
    const float x = CONTROL_PANEL_ROOM + place.x;
    const float y = CONTROL_PANEL_ROOM + place.y;
    compound_add_recess(gathering, COMPOUND_ALERT_RECESS + (uint32_t)index,
                        (control_recess){.metal = state->metal, .form = CONTROL_SEAMED_RECESS, .corner = KEY_CORNER},
                        (ui_rect){x, y, place.w, place.h});
    compound_key key = state->keys[index];
    key.tile_width = 0.0F;
    key.tile_height = 0.0F;
    key.key.metal = state->metal;
    key.key.shape = CONTROL_FLAT;
    key.key.width = place.w;
    key.key.height = place.h;
    key.key.left_corner = KEY_CORNER;
    key.key.right_corner = KEY_CORNER;
    ui_members_add(gathering, COMPOUND_ALERT_KEY + (uint32_t)index, compound_key_kind(), &key, x - CONTROL_KEY_ROOM,
                   y - CONTROL_KEY_ROOM);
}

/**
 * @brief Adds everything an alert consists of.
 * @param gathering the arrangement
 * @param state     the state, whose texts and keys are there
 */
static void gather(ui_gathering *gathering, const compound_alert *state) {
    const layout places = lay_out(state);
    const control_panel panel = {.metal = state->metal,
                                 .width = state->width,
                                 .height = places.height,
                                 .foot = places.height - places.foot,
                                 .floats = true};
    ui_members_add(gathering, COMPOUND_ALERT_PANEL, control_panel_kind(), &panel, 0.0F, 0.0F);
    const control_label title = words_of(state, CONTROL_PRINT_INK, state->title_type, state->title);
    ui_members_add(gathering, COMPOUND_ALERT_TITLE, control_label_kind(), &title, CONTROL_PANEL_ROOM + BESIDE,
                   CONTROL_PANEL_ROOM + ABOVE_TITLE);
    if (compound_has_words(state->text)) {
        const control_label text = words_of(state, CONTROL_SOFT_INK, state->text_type, state->text);
        ui_members_add(gathering, COMPOUND_ALERT_TEXT, control_label_kind(), &text, CONTROL_PANEL_ROOM + BESIDE,
                       CONTROL_PANEL_ROOM + places.text);
    }
    for (int index = 0; index < state->count; index++) {
        add_key(gathering, state, index, places.keys[index]);
    }
}

/**
 * @brief Whether a state can be shown, as ui_kind::fits says.
 * @param given the state, a ::compound_alert
 * @return false when a number is out of range, a word is missing or a member refuses its state
 */
static bool fits(const void *given) {
    const compound_alert *const state = given;
    const bool wide = state->width > 2.0F * BESIDE && state->width <= COMPOUND_ALERT_WIDTH;
    if (!wide || state->keys == NULL || state->count < 1 || state->count > COMPOUND_ALERT_KEYS) {
        return false;
    }
    for (int index = 0; index < state->count; index++) {
        if (!compound_has_words(state->keys[index].word)) {
            return false;
        }
    }
    ui_gathering trial = ui_members_trial();
    gather(&trial, state);
    return ui_members_fit(&trial);
}

/**
 * @brief Arranges an alert, as ui_kind::arrange says.
 * @param memory  its ::ui_members
 * @param given   its new state, a ::compound_alert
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
 * @return the key that was pressed, or nothing
 */
static ui_action press_alert(void *memory, const ui_part *part, const ui_press *press) {
    const ui_answer answer = ui_members_press(memory, part, press);
    if (answer.action.name == UI_ACTION_NONE) {
        return answer.action;
    }
    return (ui_action){COMPOUND_ALERT_PRESSED, (float)(answer.number - COMPOUND_ALERT_KEY)};
}

const ui_kind *compound_alert_kind(void) {
    static const ui_kind kind = {.memory = sizeof(ui_members),
                                 .most_parts = MOST_PARTS,
                                 .fits = fits,
                                 .arrange = arrange,
                                 .paint = ui_members_paint,
                                 .press = press_alert,
                                 .close = ui_members_close};
    return &kind;
}
