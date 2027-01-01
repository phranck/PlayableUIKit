/**
 * @file page-head.c
 * @brief The head of a page: where its key and its display lie, and where the texts stand on the display.
 */
#include "tiles.h"
#include <compounds/page-head.h>
#include <displays/screen.h>
#include <kit/number.h>

/** @brief Points from the left edge of the field to the key. */
#define BEFORE_KEY 14.0F
/** @brief Columns of dots beside the texts at both ends. */
#define BESIDE_TEXT 4
/** @brief Upper row of the title. */
#define TITLE_ROW 4
/** @brief Upper row of the text. */
#define TEXT_ROW 18
/** @brief The most lines of the text. */
#define TEXT_LINES 3
/** @brief The most parts all members together show: up to six of the key, five of the screen and the recess. */
#define MOST_PARTS 12

/**
 * @brief Where the display begins.
 * @param state the state
 * @return points below the upper edge of the head
 */
static float display_top(const compound_page_head *state) {
    return state->back.path == NULL ? 0.0F : COMPOUND_PAGE_HEAD_KEY + COMPOUND_PAGE_HEAD_GAP;
}

float compound_page_head_height(const compound_page_head *state) { return display_top(state) + COMPOUND_DISPLAY_HEIGHT; }

/**
 * @brief Adds the display with its recess.
 * @param gathering the arrangement
 * @param state     the state, whose raster is possible
 */
static void add_display(ui_gathering *gathering, const compound_page_head *state) {
    const display_pane pane = {.phosphor = state->phosphor,
                               .width = compound_raster_span(&state->raster, state->raster.columns),
                               .height = COMPOUND_DISPLAY_HEIGHT};
    const display_line line = {.length = display_pane_columns(&pane) - 2 * BESIDE_TEXT, .still = state->still};
    const display_text texts[] = {
        {.text = state->title, .column = BESIDE_TEXT, .row = TITLE_ROW, .line = line, .lettering = {.tone = DISPLAY_PEAK}},
        {.text = state->text,
         .column = BESIDE_TEXT,
         .row = TEXT_ROW,
         .line = line,
         .lettering = {.tone = DISPLAY_NORMAL},
         .lines = TEXT_LINES}};
    const display_screen screen = {.pane = pane, .texts = texts, .count = UI_COUNT(texts), .spoken = true};
    const compound_display_numbers numbers = {COMPOUND_PAGE_HEAD_RECESS, COMPOUND_PAGE_HEAD_SCREEN};
    compound_add_display(gathering, numbers, state->metal, &screen, COMPOUND_PAGE_HEAD_ROOM,
                         COMPOUND_PAGE_HEAD_ROOM + display_top(state));
}

/**
 * @brief Adds everything a head consists of.
 * @param gathering the arrangement
 * @param state     the state, whose raster is possible
 */
static void gather(ui_gathering *gathering, const compound_page_head *state) {
    add_display(gathering, state);
    if (state->back.path == NULL) {
        return;
    }
    const compound_key key = {.key = {.metal = state->metal,
                                      .shape = CONTROL_ROUND,
                                      .width = COMPOUND_PAGE_HEAD_KEY,
                                      .height = COMPOUND_PAGE_HEAD_KEY,
                                      .focused = state->focused},
                              .sign = state->back};
    // The room around the head is that of a key, so the surfaces of both begin at the same height.
    ui_members_add(gathering, COMPOUND_PAGE_HEAD_RETURN, compound_key_kind(), &key, BEFORE_KEY, 0.0F);
}

/**
 * @brief Whether a state can be shown, as ui_kind::fits says.
 * @param given the state, a ::compound_page_head
 * @return false when the raster is out of range, a text is missing or a member refuses its state
 */
static bool fits(const void *given) {
    const compound_page_head *const state = given;
    if (!compound_raster_fits(&state->raster)) {
        return false;
    }
    ui_gathering trial = ui_members_trial();
    gather(&trial, state);
    return ui_members_fit(&trial);
}

/**
 * @brief Arranges a head, as ui_kind::arrange says.
 * @param memory  its ::ui_members
 * @param given   its new state, a ::compound_page_head
 * @param time    now
 * @param letters help of the host with letters
 * @param parts   receives the parts of its members
 * @return the parts, and when a running title takes its next step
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
 * @return the way back, or nothing
 */
static ui_action press_head(void *memory, const ui_part *part, const ui_press *press) {
    const ui_answer answer = ui_members_press(memory, part, press);
    return (ui_action){.name = answer.action.name == UI_ACTION_NONE ? (uint32_t)UI_ACTION_NONE : COMPOUND_PAGE_HEAD_BACK};
}

const ui_kind *compound_page_head_kind(void) {
    static const ui_kind kind = {.memory = sizeof(ui_members),
                                 .most_parts = MOST_PARTS,
                                 .fits = fits,
                                 .arrange = arrange,
                                 .paint = ui_members_paint,
                                 .press = press_head,
                                 .close = ui_members_close};
    return &kind;
}
