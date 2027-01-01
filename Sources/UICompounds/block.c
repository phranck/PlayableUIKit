/**
 * @file block.c
 * @brief A block of a field: how its keys fall into rows, and what lies above, beside and below them.
 */
#include "head.h"
#include "tiles.h"
#include <compounds/block.h>
#include <kit/number.h>

/** @brief Free points a preview needs to stand beside the keys. With less it gets a row of its own. */
#define LEAST_PREVIEW 330.0F
/** @brief Width of the widest preview in points. */
#define WIDEST_PREVIEW 420.0F
/** @brief Points beside a preview at both ends of its tile at least. */
#define BESIDE_PREVIEW 8.0F
/** @brief The most parts all members together show: up to eight of each key with its word, and few for heads and blank tiles. */
#define MOST_PARTS 400
/** @brief Width of the display in points. In a narrow tile it is narrower. */
#define SCREEN_WIDTH 72.0F
/** @brief Its height in points. */
#define SCREEN_HEIGHT 44.0F
/** @brief Rows of a letter without what hangs below its line. They stand in the middle of the display. */
#define LETTER_ROWS 7

/** @brief How a block is divided. */
typedef struct {
    int columns;      /**< @brief Keys in a full row. */
    int rows;         /**< @brief Rows of keys. */
    int left_over;    /**< @brief Columns the last row leaves free. */
    bool worded;      /**< @brief Whether a key has a word. */
    float first_head; /**< @brief Height of the first head, 0 for none. */
    float next_head;  /**< @brief Height of the head of every further row, 0 for none. */
    float keys;       /**< @brief Height of a row of keys without its head. */
    bool beside;      /**< @brief Whether there is a preview beside the last keys. */
    bool below;       /**< @brief Whether there is one below them. */
} division;

/**
 * @brief Whether something in a block is a picture.
 * @param key a key of it
 * @return true for a key with a picture, false for one without and for a display
 */
static bool has_picture(const compound_block_key *key) { return key->shown == NULL && key->key.key.picture != NULL; }

/**
 * @brief Divides a block.
 * @param state its state, whose columns and keys are there
 * @return the division
 */
static division divide(const compound_block *state) {
    division parts = {.columns = state->raster.columns};
    parts.rows = (state->count + parts.columns - 1) / parts.columns;
    parts.left_over = parts.rows * parts.columns - state->count;
    parts.worded = compound_is_worded(state->keys, state->count);
    parts.first_head = compound_head_height(state->name, parts.worded);
    parts.next_head = compound_head_height(NULL, parts.worded);
    parts.keys = has_picture(&state->keys[0]) ? state->raster.unit : COMPOUND_KEYS_HEIGHT;
    const float room = parts.left_over > 0 ? compound_raster_span(&state->raster, parts.left_over) : 0.0F;
    parts.beside = state->previews && room - 2.0F * BESIDE_PREVIEW >= LEAST_PREVIEW;
    parts.below = state->previews && !parts.beside;
    return parts;
}

/**
 * @brief Where the keys of a row begin, below its head.
 * @param parts the division
 * @param row   the row, from 0. The one after the last begins where a preview below the keys does
 * @return the place in points
 */
static float keys_top(const division *parts, int row) {
    const float further = parts->keys + CONTROL_SEAM + compound_below_head(parts->next_head);
    return compound_below_head(parts->first_head) + (float)row * further;
}

/**
 * @brief Where a preview below the keys begins.
 * @param parts the division
 * @return the place in points
 */
static float below_keys(const division *parts) { return keys_top(parts, parts->rows - 1) + parts->keys + CONTROL_SEAM; }

/**
 * @brief The tile beside the last keys.
 * @param state the state
 * @param parts its division, with columns left over
 * @return where it lies
 */
static ui_rect free_tile(const compound_block *state, const division *parts) {
    return (ui_rect){compound_column_start(&state->raster, parts->columns - parts->left_over), keys_top(parts, parts->rows - 1),
                     compound_raster_span(&state->raster, parts->left_over), parts->keys};
}

/**
 * @brief The tile below the keys.
 * @param state the state
 * @param parts its division
 * @return where it lies
 */
static ui_rect preview_tile(const compound_block *state, const division *parts) {
    return (ui_rect){0.0F, below_keys(parts), compound_raster_span(&state->raster, parts->columns), COMPOUND_KEYS_HEIGHT};
}

/**
 * @brief Adds the head of a row.
 * @param gathering the arrangement
 * @param state     the state
 * @param parts     its division
 * @param row       the row, from 0, which has a head
 */
static void add_head(ui_gathering *gathering, const compound_block *state, const division *parts, int row) {
    const char *words[COMPOUND_BLOCK_KEYS] = {0};
    const int first = row * parts->columns;
    const int count = state->count - first < parts->columns ? state->count - first : parts->columns;
    for (int index = 0; index < count; index++) {
        words[index] = state->keys[first + index].word;
    }
    const compound_head head = {.metal = state->metal,
                                .raster = &state->raster,
                                .name = row == 0 ? state->name : NULL,
                                .name_type = state->name_type,
                                .words = parts->worded ? words : NULL,
                                .word_type = state->word_type,
                                .count = count};
    const compound_head_numbers numbers = {
        .tile = COMPOUND_BLOCK_HEAD + (uint32_t)row, .name = COMPOUND_BLOCK_NAME, .words = COMPOUND_BLOCK_WORD + (uint32_t)first};
    const float height = row == 0 ? parts->first_head : parts->next_head;
    const float top = keys_top(parts, row);
    compound_add_head(gathering, &head, numbers, top - CONTROL_SEAM - height, top + parts->keys, state->covered);
}

/**
 * @brief Adds the display in the middle of its tile, with its text in the middle of the dots.
 * @param gathering the arrangement
 * @param state     the state
 * @param text      what the display shows
 * @param tile      where its tile lies
 */
static void add_display(ui_gathering *gathering, const compound_block *state, const char *text, ui_rect tile) {
    const display_pane pane = {.phosphor = state->phosphor,
                               .width = ui_number_least(SCREEN_WIDTH, tile.w - 2.0F * CONTROL_RECESS_ROOM),
                               .height = SCREEN_HEIGHT};
    const display_text texts[] = {{.text = text,
                                   .row = (display_pane_rows(&pane) - LETTER_ROWS) / 2,
                                   .line = {.length = display_pane_columns(&pane), .alignment = DISPLAY_CENTER},
                                   .lettering = {.tone = DISPLAY_PEAK}}};
    const display_screen screen = {.pane = pane, .texts = texts, .count = UI_COUNT(texts), .spoken = true};
    const compound_display_numbers numbers = {COMPOUND_BLOCK_RECESS, COMPOUND_BLOCK_SCREEN};
    compound_add_display(gathering, numbers, state->metal, &screen, tile.x + (tile.w - pane.width) / 2.0F,
                         tile.y + (tile.h - pane.height) / 2.0F);
}

/**
 * @brief Adds everything a block consists of. The heads come last, because keys pass below them.
 * @param gathering the arrangement
 * @param state     the state, whose columns and keys are there
 */
static void gather(ui_gathering *gathering, const compound_block *state) {
    const division parts = divide(state);
    if (parts.left_over > 0) {
        compound_add_tile(gathering, COMPOUND_BLOCK_FREE, state->metal, free_tile(state, &parts));
    }
    if (parts.below) {
        compound_add_tile(gathering, COMPOUND_BLOCK_PREVIEW, state->metal, preview_tile(state, &parts));
    }
    for (int index = 0; index < state->count; index++) {
        const ui_rect place = {compound_column_start(&state->raster, index % parts.columns),
                               keys_top(&parts, index / parts.columns), state->raster.unit, parts.keys};
        const uint32_t number = COMPOUND_BLOCK_KEY + (uint32_t)index;
        const compound_block_key *const key = &state->keys[index];
        if (key->shown != NULL) {
            compound_add_tile(gathering, number, state->metal, place);
            add_display(gathering, state, key->shown, place);
        } else {
            compound_add_key(gathering, number, &key->key, state->metal, place);
        }
    }
    for (int row = 0; row < parts.rows; row++) {
        if (row == 0 ? parts.first_head > 0.0F : parts.next_head > 0.0F) {
            add_head(gathering, state, &parts, row);
        }
    }
}

/**
 * @brief Whether a state can be shown, as ui_kind::fits says.
 * @param given the state, a ::compound_block
 * @return false when a number is out of range, only some keys have a picture, there is more than one display, or a member refuses
 * its state
 */
static bool fits(const void *given) {
    const compound_block *const state = given;
    if (!compound_raster_fits(&state->raster) || !isfinite(state->covered) || state->keys == NULL || state->count < 1 ||
        state->count > COMPOUND_BLOCK_KEYS) {
        return false;
    }
    int pictures = 0;
    int displays = 0;
    for (int index = 0; index < state->count; index++) {
        pictures += has_picture(&state->keys[index]) ? 1 : 0;
        displays += state->keys[index].shown != NULL ? 1 : 0;
    }
    if (displays > 1 || (pictures > 0 && pictures < state->count)) {
        return false;
    }
    ui_gathering trial = ui_members_trial();
    gather(&trial, state);
    return ui_members_fit(&trial);
}

/**
 * @brief Arranges a block, as ui_kind::arrange says.
 * @param memory  its ::ui_members
 * @param given   its new state, a ::compound_block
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
 * @return #COMPOUND_BLOCK_PRESSED with the place of the key, or nothing
 */
static ui_action press_block(void *memory, const ui_part *part, const ui_press *press) {
    const ui_answer answer = ui_members_press(memory, part, press);
    if (answer.action.name != CONTROL_KEY_PRESSED) {
        return (ui_action){UI_ACTION_NONE, 0.0F};
    }
    return (ui_action){COMPOUND_BLOCK_PRESSED, (float)(answer.number - COMPOUND_BLOCK_KEY)};
}

const ui_kind *compound_block_kind(void) {
    static const ui_kind kind = {.memory = sizeof(ui_members),
                                 .most_parts = MOST_PARTS,
                                 .fits = fits,
                                 .arrange = arrange,
                                 .paint = ui_members_paint,
                                 .press = press_block,
                                 .close = ui_members_close};
    return &kind;
}

float compound_block_height(const compound_block *state) {
    const division parts = divide(state);
    return below_keys(&parts) + (parts.below ? COMPOUND_KEYS_HEIGHT : -CONTROL_SEAM);
}

ui_rect compound_block_preview(const compound_block *state) {
    const division parts = divide(state);
    if (!parts.beside && !parts.below) {
        return (ui_rect){0};
    }
    ui_rect place = parts.beside ? free_tile(state, &parts) : preview_tile(state, &parts);
    const float width = ui_number_least(place.w - 2.0F * BESIDE_PREVIEW, WIDEST_PREVIEW);
    place.x += (place.w - width) / 2.0F;
    place.w = width;
    return place;
}
