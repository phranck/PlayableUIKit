/**
 * @file module.c
 * @brief A module: where its display, its key and its fader lie, and what its two lines look like.
 */
#include "lamps.h"
#include "tiles.h"
#include <compounds/module.h>
#include <controls/caption.h>
#include <kit/number.h>

/** @brief Rows of dots of the display beside a key. */
#define GLASS_ROWS 22
/** @brief Rows both lines take together. */
#define TEXT_ROWS 20
/** @brief Rows from the first line to the second one. */
#define TEXT_STEP 10
/** @brief Columns of dots beside the lines at both ends. */
#define BESIDE_TEXT 3
/** @brief Points from the upper edge of the key to the line its caption stands on: the key, its slot, and the metal below. */
#define CAPTION_FALL (CONTROL_DISH_SIDE + CONTROL_RECESS_GAP + 15.0F)
/** @brief Points from the slot of the key to the middle of the lamp above it. */
#define LAMP_RISE 7.0F
/** @brief The most parts all members together show: ten lights and three others of the fader, five of the screen, two each of the
 * key and the lamp, both recesses and the caption. */
#define MOST_PARTS 25

/** @brief Where everything in a module lies, on its surface. */
typedef struct {
    ui_rect glass; /**< @brief The glass of the display. */
    ui_rect key;   /**< @brief The key, without a size where there is none. */
    float base;    /**< @brief The line the caption stands on. The track of the fader ends there as well. */
} layout;

float compound_module_glass_height(void) { return display_glass_length(GLASS_ROWS); }

/**
 * @brief Finds the place of everything.
 * @param state the state
 * @return the places
 */
static layout lay_out(const compound_module *state) {
    const float edge = COMPOUND_MODULE_ROOM + COMPOUND_MODULE_WALL;
    const float across = state->width - 2.0F * COMPOUND_MODULE_WALL;
    if (!state->has_key) {
        return (layout){.glass = {edge, edge, across, COMPOUND_MODULE_HEIGHT - 2.0F * COMPOUND_MODULE_WALL}};
    }
    const float slot = CONTROL_DISH_SIDE + 2.0F * CONTROL_RECESS_GAP;
    const ui_rect glass = {edge, edge, across - COMPOUND_MODULE_GAP - slot, compound_module_glass_height()};
    const ui_rect key = {COMPOUND_MODULE_ROOM + state->width - CONTROL_RECESS_GAP - CONTROL_DISH_SIDE,
                         glass.y + glass.h + COMPOUND_MODULE_WALL - CONTROL_RECESS_GAP - CONTROL_DISH_SIDE, CONTROL_DISH_SIDE,
                         CONTROL_DISH_SIDE};
    return (layout){.glass = glass, .key = key, .base = key.y + CAPTION_FALL};
}

/**
 * @brief Adds the display with its two lines.
 * @param gathering the arrangement
 * @param state     the state
 * @param glass     where its glass lies
 */
static void add_display(ui_gathering *gathering, const compound_module *state, ui_rect glass) {
    compound_add_recess(gathering, COMPOUND_MODULE_RECESS,
                        (control_recess){.metal = state->metal, .form = CONTROL_DISPLAY_RECESS, .corner = DISPLAY_CORNER}, glass);
    const display_pane pane = {.phosphor = state->phosphor, .width = glass.w, .height = glass.h};
    const display_line line = {.length = display_pane_columns(&pane) - 2 * BESIDE_TEXT, .still = state->still};
    const int row = 1 + (display_pane_rows(&pane) - TEXT_ROWS) / 2;
    const display_tone quiet = state->strong ? DISPLAY_NORMAL : DISPLAY_FAINT;
    const display_text texts[] = {{.text = state->name,
                                   .column = BESIDE_TEXT,
                                   .row = row,
                                   .line = line,
                                   .lettering = {.tone = state->lit ? DISPLAY_BRIGHT : quiet}},
                                  {.text = state->detail,
                                   .column = BESIDE_TEXT,
                                   .row = row + TEXT_STEP,
                                   .line = line,
                                   .lettering = {.face = DISPLAY_TINY, .tone = state->lit ? DISPLAY_NORMAL : quiet}}};
    const display_screen screen = {.pane = pane, .texts = texts, .count = UI_COUNT(texts), .spoken = true};
    ui_members_add(gathering, COMPOUND_MODULE_SCREEN, display_screen_kind(), &screen, glass.x, glass.y);
}

/**
 * @brief Adds the key with its slot, its lamp and its caption.
 * @param gathering the arrangement
 * @param state     the state, which has a key
 * @param places    where they lie
 */
static void add_key(ui_gathering *gathering, const compound_module *state, const layout *places) {
    const ui_rect place = places->key;
    compound_add_recess(gathering, COMPOUND_MODULE_SLOT, (control_recess){.metal = state->metal, .corner = CONTROL_DISH_CORNER},
                        place);
    control_key key = state->key;
    key.metal = state->metal;
    key.shape = CONTROL_DISH;
    key.width = place.w;
    key.height = place.h;
    ui_members_add(gathering, COMPOUND_MODULE_KEY, control_key_kind(), &key, place.x - CONTROL_KEY_ROOM,
                   place.y - CONTROL_KEY_ROOM);
    const float middle = place.x + place.w / 2.0F;
    if (state->lamp.there) {
        compound_lamp lamp = state->lamp;
        lamp.still = state->still;
        compound_add_lamp(gathering, COMPOUND_MODULE_LAMP, &lamp, lamp.strength,
                          (compound_lamp_place){.metal = state->metal,
                                                .size = CONTROL_LAMP_SIZE,
                                                .left = middle - CONTROL_LAMP_SIZE / 2.0F,
                                                .middle = place.y - CONTROL_RECESS_GAP - LAMP_RISE});
    }
    if (state->caption != NULL) {
        const control_caption caption = {.metal = state->metal, .font = state->font, .text = state->caption};
        ui_members_add(gathering, COMPOUND_MODULE_CAPTION, control_caption_kind(), &caption,
                       middle - control_caption_width(&caption) / 2.0F, places->base - CONTROL_CAPTION_BASE);
    }
}

/**
 * @brief Adds the fader. It is as wide as the straight part of the recess above it, without its round corners.
 * @param gathering the arrangement
 * @param state     the state, which has a fader
 * @param places    where the display and the line of the caption lie
 */
static void add_fader(ui_gathering *gathering, const compound_module *state, const layout *places) {
    control_fader fader = state->fader;
    fader.metal = state->metal;
    fader.width = places->glass.w - 2.0F * DISPLAY_CORNER;
    fader.still = state->still;
    const float top = places->base - (CONTROL_FADER_TRACK + CONTROL_FADER_HEIGHT) / 2.0F;
    ui_members_add(gathering, COMPOUND_MODULE_FADER, control_fader_kind(), &fader,
                   places->glass.x + DISPLAY_CORNER - CONTROL_FADER_ROOM, top - CONTROL_FADER_ROOM);
}

/**
 * @brief Adds everything a module consists of.
 * @param gathering the arrangement
 * @param state     the state, whose width is a possible length
 */
static void gather(ui_gathering *gathering, const compound_module *state) {
    const layout places = lay_out(state);
    add_display(gathering, state, places.glass);
    if (state->has_key) {
        add_key(gathering, state, &places);
    }
    if (state->has_fader) {
        add_fader(gathering, state, &places);
    }
}

/**
 * @brief Whether a state can be shown, as ui_kind::fits says.
 * @param given the state, a ::compound_module
 * @return false when the width is out of range, a fader has no key beside it or a member refuses its state
 */
static bool fits(const void *given) {
    const compound_module *const state = given;
    if (!ui_side_fits(state->width, COMPOUND_MODULE_ROOM) || (state->has_fader && !state->has_key)) {
        return false;
    }
    ui_gathering trial = ui_members_trial();
    gather(&trial, state);
    return ui_members_fit(&trial);
}

/**
 * @brief Arranges a module, as ui_kind::arrange says.
 * @param memory  its ::ui_members
 * @param given   its new state, a ::compound_module
 * @param time    now
 * @param letters help of the host with letters
 * @param parts   receives the parts of its members
 * @return the parts, and when a running line takes its next step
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
 * @return what the key or the fader asks for
 */
static ui_action press_module(void *memory, const ui_part *part, const ui_press *press) {
    const ui_answer answer = ui_members_press(memory, part, press);
    if (answer.action.name == UI_ACTION_NONE) {
        return answer.action;
    }
    const bool moved = answer.number == COMPOUND_MODULE_FADER;
    return (ui_action){moved ? COMPOUND_MODULE_MOVED : COMPOUND_MODULE_PRESSED, answer.action.value};
}

const ui_kind *compound_module_kind(void) {
    static const ui_kind kind = {.memory = sizeof(ui_members),
                                 .most_parts = MOST_PARTS,
                                 .fits = fits,
                                 .arrange = arrange,
                                 .paint = ui_members_paint,
                                 .press = press_module,
                                 .close = ui_members_close};
    return &kind;
}
