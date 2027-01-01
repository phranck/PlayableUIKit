/**
 * @file keys.c
 * @brief Keys, slots, words and lamps on the metal of the player.
 */
#include "key-parts.h"
#include "places.h"
#include <kit/members.h>
#include <string.h>

/** @brief At most a slot, cap, caption and two parts of a lamp per key, plus the focus ring, speed lamps and LIVE. */
#define MOST_PARTS (5 * ASSEMBLY_WHITE + 1 + 2 * ASSEMBLY_SPEED_LAMPS + 3)

/** @brief A step in placing keys, in the order of the controls on a player. */
typedef struct {
    ui_gathering *gathering;    /**< @brief Receives the parts or tries their states. */
    const assembly_keys *state; /**< @brief What the player shows. */
} row;

/**
 * @brief The dark slot shared by adjacent keys.
 * @param keys the player
 * @param first member number of the first key
 * @param place its upper left corner
 * @param count keys in the slot
 */
static void slot(row keys, uint32_t first, ui_point place, int count) {
    const float side = keys.state->places->key_side;
    const control_recess recess = {.metal = keys.state->metal,
                                   .width = side + (float)(count - 1) * (side + CONTROL_RECESS_GAP),
                                   .height = side,
                                   .corner = CONTROL_DISH_CORNER};
    ui_members_add(keys.gathering, SLOTS + first, control_recess_kind(), &recess, place.x - CONTROL_RECESS_ROOM,
                   place.y - CONTROL_RECESS_ROOM);
}

/**
 * @brief Centers a caption using the width of its one part, without measuring its letters again.
 * @param keys the player
 * @param button member number of the key, or zero for LIVE
 * @param center middle of the word on its baseline
 */
static void caption(row keys, uint32_t button, ui_point center) {
    const assembly_keys *const state = keys.state;
    if (state->font == NULL) {
        return;
    }
    control_caption print = {.metal = state->metal, .font = state->font, .text = state->captions[button]};
    if (button == assembly_button(ASSEMBLY_KEY_SLOWER)) {
        print.sign = CONTROL_MINUS_SIGN;
    } else if (button == assembly_button(ASSEMBLY_KEY_FASTER)) {
        print.sign = CONTROL_PLUS_SIGN;
    } else if (print.text == NULL) {
        return;
    }
    ui_gathering *const gathering = keys.gathering;
    const int before = gathering->arranged.count;
    const uint32_t member = button == 0U ? LIVE_WORD : WORDS + button;
    ui_members_add(gathering, member, control_caption_kind(), &print, center.x, center.y - CONTROL_CAPTION_BASE);
    if (gathering->arranged.count > before) {
        ui_rect *const place = &gathering->parts[before].place;
        const float left = center.x - place->w / 2.0F;
        place->x = button == 0U ? left : roundf(2.0F * left) / 2.0F;
    }
}

/**
 * @brief A round lamp above a key or the word LIVE.
 * @param keys the player
 * @param number member number of the lamp
 * @param center its middle
 * @param color its light
 * @param lit whether it shines
 */
static void lamp(row keys, uint32_t number, ui_point center, uint32_t color, bool lit) {
    const float room = CONTROL_LAMP_SIZE / 2.0F + CONTROL_LAMP_ROOM;
    const bool live = number == LIVE_LIGHT;
    const control_lamp light = {.metal = keys.state->metal,
                                .width = CONTROL_LAMP_SIZE,
                                .height = CONTROL_LAMP_SIZE,
                                .color = color,
                                .strength = lit ? 1.0F : 0.0F,
                                .blinks = (live && keys.state->pulsing) || number == LIGHTS + assembly_button(ASSEMBLY_KEY_MUTE),
                                .calm = live,
                                .still = keys.state->still};
    ui_members_add(keys.gathering, number, control_lamp_kind(), &light, center.x - room, center.y - room);
}

/**
 * @brief Adds a key and what is printed above and below it.
 * @param keys the player
 * @param number member number of the key
 * @param place upper left corner of the key
 * @param down whether the key stays down
 * @param light color of the lamp or zero for none
 */
static void button_at(row keys, uint32_t number, ui_point place, bool down, uint32_t light) {
    static const control_cap_color caps[ASSEMBLY_WHITE + 1] = {[ASSEMBLY_KEY_PLAY + 1] = CONTROL_GREEN_CAP,
                                                               [ASSEMBLY_KEY_STOP + 1] = CONTROL_RED_CAP,
                                                               [ASSEMBLY_KEY_MUTE + 1] = CONTROL_YELLOW_CAP};
    const assembly_keys *const state = keys.state;
    const float side = state->places->key_side;
    const bool chooses = number >= ASSEMBLY_AMBER;
    const bool play = number == assembly_button(ASSEMBLY_KEY_PLAY);
    const control_key key = {.metal = state->metal,
                             .color = caps[number],
                             .width = side,
                             .height = side,
                             .use = chooses ? CONTROL_CHOOSES : CONTROL_ACTS,
                             .on = down,
                             .down = down,
                             .at_once = chooses,
                             .locked = play && state->locked,
                             .focused = number == state->focused};
    ui_members_add(keys.gathering, number, control_key_kind(), &key, place.x - CONTROL_KEY_ROOM, place.y - CONTROL_KEY_ROOM);
    const float middle = place.x + side / 2.0F;
    if (!play || !state->places->low) {
        caption(keys, number, (ui_point){middle, place.y + state->places->caption_fall});
    }
    if (light != 0U) {
        const bool lit = down || (number == assembly_button(ASSEMBLY_KEY_AIRPLAY) && state->elsewhere);
        lamp(keys, LIGHTS + number, (ui_point){middle, place.y - CONTROL_RECESS_GAP - CONTROL_LAMP_RISE}, light, lit);
    }
}

/**
 * @brief A key at the place of its name.
 * @param keys the player
 * @param key its place
 * @param count how many keys begin a slot here, or zero while continuing one
 * @param down whether it stays down
 * @param light color of the lamp or zero for none
 */
static void button(row keys, assembly_key key, int count, bool down, uint32_t light) {
    const ui_point place = keys.state->places->keys[key];
    const uint32_t number = assembly_button(key);
    if (count > 0) {
        slot(keys, number, place, count);
    }
    button_at(keys, number, place, down, light);
}

/**
 * @brief The three keys for the color of the displays.
 * @param keys the player
 */
static void colors(row keys) {
    static const display_phosphor choices[] = {DISPLAY_AMBER, DISPLAY_BLUE, DISPLAY_WHITE};
    static const uint32_t lights[] = {CONTROL_AMBER_LIGHT, CONTROL_BLUE_LIGHT, CONTROL_WHITE_LIGHT};
    const assembly_arrangement *const places = keys.state->places;
    ui_point place = places->keys[ASSEMBLY_KEY_COLORS];
    slot(keys, ASSEMBLY_AMBER, place, BANK_KEYS);
    for (int index = 0; index < BANK_KEYS; index++) {
        button_at(keys, ASSEMBLY_AMBER + (uint32_t)index, place, keys.state->phosphor == choices[index], lights[index]);
        place.x += places->key_side + CONTROL_RECESS_GAP;
    }
}

/**
 * @brief The speed keys and their row of lamps.
 * @param keys the player
 */
static void speed(row keys) {
    button(keys, ASSEMBLY_KEY_SLOWER, BANK_KEYS, false, 0U);
    button(keys, ASSEMBLY_KEY_NORMAL, 0, false, 0U);
    button(keys, ASSEMBLY_KEY_FASTER, 0, false, 0U);
    const assembly_arrangement *const places = keys.state->places;
    const ui_point middle = places->keys[ASSEMBLY_KEY_NORMAL];
    const float first = middle.x + places->key_side / 2.0F - places->speed_step * (float)(ASSEMBLY_SPEED_LAMPS - 1) / 2.0F;
    const float above = middle.y - CONTROL_RECESS_GAP - CONTROL_LAMP_RISE;
    for (int index = 1; index <= ASSEMBLY_SPEED_LAMPS; index++) {
        const ui_point center = {first + (float)(index - 1) * places->speed_step, above};
        const uint32_t light = keys.state->normal == index ? CONTROL_GREEN_LIGHT : CONTROL_WHITE_LIGHT;
        lamp(keys, TEMPO + (uint32_t)index, center, light, keys.state->speed == index);
    }
}

/**
 * @brief The keys in the upper row, leaving plain metal for those without a use.
 * @param keys the player
 * @param mac whether the player has a place for the key back to the shelf
 */
static void upper(row keys, bool mac) {
    const assembly_keys *const state = keys.state;
    if (state->broadcast) {
        if (mac && state->chat) {
            button(keys, ASSEMBLY_KEY_CHAT, 1, false, 0U);
        }
        return;
    }
    speed(keys);
    if (state->chapters) {
        button(keys, ASSEMBLY_KEY_CHAPTERS, 1, state->open_list == assembly_button(ASSEMBLY_KEY_CHAPTERS), CONTROL_WHITE_LIGHT);
    }
    if (state->queue) {
        button(keys, ASSEMBLY_KEY_NEXT, 1, state->open_list == assembly_button(ASSEMBLY_KEY_NEXT), CONTROL_WHITE_LIGHT);
    }
}

/**
 * @brief Adds the banks from top to bottom and left to right.
 * @param keys the player
 */
static void gather(row keys) {
    const assembly_keys *const state = keys.state;
    const assembly_arrangement *const places = state->places;
    const bool mac = places->keys[ASSEMBLY_KEY_SHELF].x > 0.0F;
    caption(keys, 0U, places->live);
    lamp(keys, LIVE_LIGHT, (ui_point){places->live.x, places->live.y - places->live_rise}, CONTROL_RED_LIGHT,
         state->broadcast && state->on_air);
    if (places->large) {
        colors(keys);
        upper(keys, mac);
        if (!state->broadcast) {
            button(keys, ASSEMBLY_KEY_BACK, BANK_KEYS, false, 0U);
        }
    }
    const int bank = state->broadcast ? BANK_KEYS : 0;
    button(keys, ASSEMBLY_KEY_PLAY, places->large ? bank : 1, state->offers_pause, 0U);
    if (places->large) {
        if (!state->broadcast) {
            button(keys, ASSEMBLY_KEY_AHEAD, 0, false, 0U);
        }
        button(keys, ASSEMBLY_KEY_STOP, state->broadcast ? 0 : 2, false, 0U);
        button(keys, ASSEMBLY_KEY_MUTE, 0, state->muted, CONTROL_YELLOW_LIGHT);
    }
    if (mac) {
        button(keys, ASSEMBLY_KEY_SHELF, 1, state->detached, CONTROL_WHITE_LIGHT);
    }
    if (places->large) {
        button(keys, ASSEMBLY_KEY_AIRPLAY, 1, state->speakers, CONTROL_WHITE_LIGHT);
    }
}

/**
 * @brief Whether the keys can be shown.
 * @param given an ::assembly_keys
 * @return false without places, with invalid lamps or if a member refuses its state
 */
static bool fits(const void *given) {
    const assembly_keys *const state = given;
    if (state->places == NULL || state->speed < 0 || state->speed > ASSEMBLY_SPEED_LAMPS || state->normal < 0 ||
        state->normal > ASSEMBLY_SPEED_LAMPS || state->focused > ASSEMBLY_WHITE ||
        (state->phosphor != DISPLAY_BLUE && state->phosphor != DISPLAY_AMBER && state->phosphor != DISPLAY_WHITE)) {
        return false;
    }
    ui_gathering trial = ui_members_trial();
    gather((row){&trial, state});
    return ui_members_fit(&trial);
}

/**
 * @brief Arranges the keys with the one focus ring above all their neighbors.
 * @param memory the members
 * @param given an ::assembly_keys
 * @param time now
 * @param letters help of the host with letters
 * @param parts receives the parts of all banks
 * @return parts and time of the next change, or #UI_ARRANGED_NOT when memory runs out
 */
static ui_arranged arrange(void *memory, const void *given, double time, const ui_letters *letters, ui_part *parts) {
    const assembly_keys *const state = given;
    ui_gathering gathering = ui_members_begin(memory, time, letters, parts, MOST_PARTS);
    gather((row){&gathering, state});
    const ui_arranged result = ui_members_end(&gathering);
    if (state->focused != 0U) {
        const uint32_t name = ui_member_name(state->focused, CONTROL_KEY_RING);
        for (int index = 1; index < result.count; index++) {
            if (parts[index - 1].name == name) {
                const ui_part ring = parts[index - 1];
                memmove(&parts[index - 1], &parts[index], (size_t)(result.count - index) * sizeof *parts);
                parts[result.count - 1] = ring;
                break;
            }
        }
    }
    return result;
}

/**
 * @brief Hands a press to its key.
 * @param memory the members
 * @param part what was pressed or NULL
 * @param press what happened
 * @return the member number of the key when it acts, otherwise no action
 */
static ui_action press_keys(void *memory, const ui_part *part, const ui_press *press) {
    const ui_answer answer = ui_members_press(memory, part, press);
    if (answer.number >= ASSEMBLY_AMBER && answer.number <= ASSEMBLY_WHITE) {
        if (press->step == UI_PRESS_RAISED) {
            return (ui_action){answer.number == ASSEMBLY_WHITE ? ASSEMBLY_AMBER : answer.number + 1U, 0.0F};
        }
        if (press->step == UI_PRESS_LOWERED) {
            return (ui_action){answer.number == ASSEMBLY_AMBER ? ASSEMBLY_WHITE : answer.number - 1U, 0.0F};
        }
    }
    return (ui_action){answer.action.name == CONTROL_KEY_PRESSED ? answer.number : UI_ACTION_NONE, 0.0F};
}

const ui_kind *assembly_keys_kind(void) {
    static const ui_kind kind = {.memory = sizeof(ui_members),
                                 .most_parts = MOST_PARTS,
                                 .fits = fits,
                                 .arrange = arrange,
                                 .paint = ui_members_paint,
                                 .press = press_keys,
                                 .close = ui_members_close};
    return &kind;
}
