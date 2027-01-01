/**
 * @file key.c
 * @brief A finished key: where its tile, its lamp, its sign and its word lie, and how long the lamp keeps its light.
 */
#include "lamps.h"
#include "tiles.h"
#include "words.h"
#include <compounds/key.h>
#include <controls/picture.h>
#include <kit/number.h>

/** @brief Width and height of a sign on a key in points. */
#define SIGN_SIZE 25.0F
/** @brief Points between two things on a key. */
#define BETWEEN 8.0F
/** @brief Least points beside a word at both ends of its key. */
#define BESIDE_WORD 10.0F
/** @brief How far beyond the cut corner of a picture the middle of its lamp lies, to the right and upwards, in points. */
#define BEYOND_PICTURE 1.0F
/** @brief Points from a lamp in the corner of a tile to both of its edges. */
#define BESIDE_CORNER_LAMP 7.0F
/** @brief Radius of the corners of a small picture in points. */
#define FLAG_CORNER 3.0F
/** @brief The most parts all members together show. */
#define MOST_PARTS 9

/** @brief What a finished key remembers. */
typedef struct {
    ui_members members; /**< @brief Its members. */
    float strength;     /**< @brief How strongly its lamp shines at present. */
    bool held;          /**< @brief True while a pointer or finger holds the key down. */
} remembered;

/** @brief Where the members of a key lie. */
typedef struct {
    ui_rect cap;  /**< @brief The key itself, on the surface of the whole. */
    float middle; /**< @brief The line the things on it are centered on. */
    float left;   /**< @brief Where the next one of them begins. */
} layout;

/**
 * @brief The key as a member, which reaches as far as its tile.
 * @param state the state
 * @return the state of the member
 */
static control_key key_of(const compound_key *state) {
    control_key key = state->key;
    key.reach = (ui_rect){0};
    if (state->tile_width > 0.0F) {
        key.reach = (ui_rect){(key.width - state->tile_width) / 2.0F, (key.height - state->tile_height) / 2.0F, state->tile_width,
                              state->tile_height};
    }
    return key;
}

/**
 * @brief What the sign and the word stand on.
 * @param state the state
 * @return the metal for a tile that is a key, and otherwise the cap
 */
static control_ink ink_on(const compound_key *state) {
    return state->key.shape == CONTROL_TILE_KEY ? CONTROL_PRINT_INK : CONTROL_CAP_INK;
}

/**
 * @brief The word as a member.
 * @param state the state, which has a word
 * @param taken points the other things on the key take, with the gap to the word
 * @return the state of the member. Alone, it has the whole key, so letters of a host lie in the middle as well
 */
static control_label word_of(const compound_key *state, float taken) {
    control_label label = {.metal = state->key.metal,
                           .ink = ink_on(state),
                           .cap = state->key.color,
                           .type = state->type,
                           .text = state->word,
                           .side = CONTROL_CENTER,
                           .dimmed = state->key.locked};
    const float room = state->key.width - 2.0F * BESIDE_WORD - taken;
    label.width = taken > 0.0F ? ui_number_least(control_label_width(&label), room) : room;
    return label;
}

/**
 * @brief Whether the lamp lies in the metal beside the key instead of on it.
 * @param state the state
 * @return true when it does
 */
static bool is_lamp_beside(const compound_key *state) { return state->key.shape == CONTROL_PICTURE_KEY || state->lamp_in_corner; }

/**
 * @brief The diameter of the lamp.
 * @param state the state
 * @return the larger one only for a lamp that has the cap for itself
 */
static float lamp_size(const compound_key *state) {
    const bool shared = state->sign.path != NULL || state->flag != NULL || compound_has_words(state->word);
    return shared || is_lamp_beside(state) ? CONTROL_LAMP_SIZE : CONTROL_CAP_LAMP_SIZE;
}

/**
 * @brief Adds the lamp.
 * @param gathering the arrangement
 * @param state     the state, which has a lamp
 * @param strength  how strongly it shines
 * @param place     where it begins when it lies on the key. It then says where the next thing does
 */
static void add_lamp(ui_gathering *gathering, const compound_key *state, float strength, layout *place) {
    const bool tiled = state->key.shape == CONTROL_TILE_KEY || is_lamp_beside(state);
    compound_lamp_place lamp = {.metal = state->key.metal,
                                .bed = tiled ? CONTROL_LAMP_IN_TILE : CONTROL_LAMP_IN_CAP,
                                .size = lamp_size(state),
                                .left = place->left,
                                .middle = place->middle};
    if (state->key.shape == CONTROL_PICTURE_KEY) {
        lamp.left = place->cap.x + place->cap.w + BEYOND_PICTURE - lamp.size / 2.0F;
        lamp.middle = place->cap.y - BEYOND_PICTURE;
    } else if (state->lamp_in_corner) {
        lamp.left = state->tile_width - BESIDE_CORNER_LAMP - lamp.size;
        lamp.middle = BESIDE_CORNER_LAMP + lamp.size / 2.0F;
    } else {
        place->left += lamp.size + BETWEEN;
    }
    compound_add_lamp(gathering, COMPOUND_KEY_LAMP, &state->lamp, strength, lamp);
}

/**
 * @brief Adds the sign.
 * @param gathering the arrangement
 * @param state     the state, which has a sign
 * @param place     where it begins. It then says where the next thing does
 */
static void add_sign(ui_gathering *gathering, const compound_key *state, layout *place) {
    const control_drawing sign = {.metal = state->key.metal,
                                  .ink = ink_on(state),
                                  .cap = state->key.color,
                                  .outline = state->sign,
                                  .width = SIGN_SIZE,
                                  .height = SIGN_SIZE,
                                  .dimmed = state->key.locked};
    ui_members_add(gathering, COMPOUND_KEY_SIGN, control_sign_kind(), &sign, place->left, place->middle - SIGN_SIZE / 2.0F);
    place->left += SIGN_SIZE + BETWEEN;
}

/**
 * @brief Adds the small picture.
 * @param gathering the arrangement
 * @param state     the state, which has such a picture
 * @param place     where it begins. It then says where the next thing does
 */
static void add_flag(ui_gathering *gathering, const compound_key *state, layout *place) {
    const control_picture flag = {.picture = state->flag,
                                  .width = COMPOUND_FLAG_WIDTH,
                                  .height = COMPOUND_FLAG_HEIGHT,
                                  .corner = FLAG_CORNER,
                                  .dimmed = state->key.locked,
                                  .let_in = true,
                                  .metal = state->key.metal};
    ui_members_add(gathering, COMPOUND_KEY_FLAG, control_picture_kind(), &flag, place->left - CONTROL_PICTURE_ROOM,
                   place->middle - COMPOUND_FLAG_HEIGHT / 2.0F - CONTROL_PICTURE_ROOM);
    place->left += COMPOUND_FLAG_WIDTH + BETWEEN;
}

/**
 * @brief How much room everything on a key but its word takes.
 * @param state the state
 * @return the points, with a gap behind each thing
 */
static float taken_by(const compound_key *state) {
    float taken = 0.0F;
    if (state->lamp.there && !is_lamp_beside(state)) {
        taken += lamp_size(state) + BETWEEN;
    }
    if (state->sign.path != NULL) {
        taken += SIGN_SIZE + BETWEEN;
    }
    if (state->flag != NULL) {
        taken += COMPOUND_FLAG_WIDTH + BETWEEN;
    }
    return taken;
}

/**
 * @brief Adds everything a key consists of.
 * @param gathering the arrangement
 * @param state     the state
 * @param strength  how strongly its lamp shines
 */
static void gather(ui_gathering *gathering, const compound_key *state, float strength) {
    const bool tiled = state->tile_width > 0.0F;
    const control_key key = key_of(state);
    layout place = {.cap = {CONTROL_KEY_ROOM, CONTROL_KEY_ROOM, key.width, key.height}};
    if (tiled) {
        compound_add_tile(gathering, COMPOUND_KEY_TILE, key.metal, (ui_rect){0.0F, 0.0F, state->tile_width, state->tile_height});
        place.cap = ui_rect_moved((ui_rect){0.0F, 0.0F, key.width, key.height}, -key.reach.x, -key.reach.y);
    }
    ui_members_add(gathering, COMPOUND_KEY_CAP, control_key_kind(), &key, place.cap.x - CONTROL_KEY_ROOM,
                   place.cap.y - CONTROL_KEY_ROOM);
    const float taken = taken_by(state);
    control_label word = {0};
    // Without a word there is one gap less
    float behind = -BETWEEN;
    if (compound_has_words(state->word)) {
        word = word_of(state, taken);
        behind = word.width;
    }
    place.middle = place.cap.y + place.cap.h / 2.0F;
    place.left = place.cap.x + (place.cap.w - taken - behind) / 2.0F;
    if (state->lamp.there) {
        add_lamp(gathering, state, strength, &place);
    }
    if (state->sign.path != NULL) {
        add_sign(gathering, state, &place);
    }
    if (state->flag != NULL) {
        add_flag(gathering, state, &place);
    }
    if (compound_has_words(state->word)) {
        ui_members_add(gathering, COMPOUND_KEY_WORD, control_label_kind(), &word, place.left,
                       place.middle - word.type.line / 2.0F);
    }
}

/**
 * @brief Whether a state can be shown, as ui_kind::fits says.
 * @param given the state, a ::compound_key
 * @return false when a member refuses its own state, something would lie on a picture, or a lamp has no tile to lie in
 */
static bool fits(const void *given) {
    const compound_key *const state = given;
    ui_gathering trial = ui_members_trial();
    gather(&trial, state, state->lamp.strength);
    const bool loaded = state->sign.path != NULL || state->flag != NULL || compound_has_words(state->word);
    const bool pictured = state->key.shape == CONTROL_PICTURE_KEY;
    const bool covered = loaded && pictured;
    const bool homeless = state->lamp_in_corner && !pictured && !(state->tile_width > 0.0F);
    return ui_length_fits(state->tile_width) && ui_length_fits(state->tile_height) && !covered && !homeless &&
           ui_members_fit(&trial);
}

/**
 * @brief Arranges a finished key, as ui_kind::arrange says.
 * @param memory  the key
 * @param given   its new state, a ::compound_key
 * @param time    now
 * @param letters help of the host with letters
 * @param parts   receives the parts of its members
 * @return the parts
 */
static ui_arranged arrange(void *memory, const void *given, double time, const ui_letters *letters, ui_part *parts) {
    remembered *const key = memory;
    const compound_key *const state = given;
    key->strength = key->held ? ui_number_most(key->strength, state->lamp.strength) : state->lamp.strength;
    ui_gathering gathering = ui_members_begin(&key->members, time, letters, parts, MOST_PARTS);
    gather(&gathering, state, key->strength);
    return ui_members_end(&gathering);
}

/**
 * @brief Answers a press, as ui_kind::press says.
 * @param memory the key
 * @param part   the part, or NULL
 * @param press  what happened
 * @return the action of its ::control_key
 */
static ui_action press_key(void *memory, const ui_part *part, const ui_press *press) {
    remembered *const key = memory;
    if (press->step == UI_PRESS_DOWN) {
        key->held = true;
    } else if (press->step == UI_PRESS_UP || press->step == UI_PRESS_CANCELED) {
        key->held = false;
    }
    return ui_members_press(&key->members, part, press).action;
}

const ui_kind *compound_key_kind(void) {
    static const ui_kind kind = {.memory = sizeof(remembered),
                                 .most_parts = MOST_PARTS,
                                 .fits = fits,
                                 .arrange = arrange,
                                 .paint = ui_members_paint,
                                 .press = press_key,
                                 .close = ui_members_close};
    return &kind;
}
