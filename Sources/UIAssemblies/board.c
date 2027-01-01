/**
 * @file board.c
 * @brief The lower display with its bars, messages and the area that takes a press.
 */
#include "readings.h"
#include <assemblies/board.h>
#include <kit/members.h>

/** @brief Empty dots around the bars. */
#define BAR_INSET 3
/** @brief A screen with the notice, the area and its focus ring. */
#define MOST_PARTS (DISPLAY_SCREEN_ANALYZER_LATTICE + 3)

/** @brief A board remembers what a press asks for, separate from the words on its glass. */
typedef struct {
    ui_members members; /**< @brief All its parts, first for painting and closing. */
    uint32_t action;    /**< @brief The request, or #UI_ACTION_NONE for a message that does nothing. */
} remembered;

/**
 * @brief Which words the board shows and how brightly.
 * @param state the board
 * @return a borrowed message, with a NULL text where only the bars show
 */
static display_message words(const assembly_board *state) {
    display_message message = {.inset = state->sample ? INSET : 0};
    if (state->message != NULL) {
        message.text = state->message;
        message.retry = state->retry;
        message.tone = state->quiet && state->retry == NULL ? DISPLAY_DIM : DISPLAY_BRIGHT;
    } else if (state->sample && state->dimmed) {
        message.text = state->muted;
        message.tone = DISPLAY_PEAK;
    }
    return message;
}

/**
 * @brief Puts the bars behind the words and the area over the glass.
 * @param gathering arrangement or trial
 * @param state the board
 */
static void gather(ui_gathering *gathering, const assembly_board *state) {
    const assembly_arrangement *const places = state->places;
    const assembly_display lower = places->lower;
    display_screen_grid grid = assembly_grid(lower, state->phosphor, places->columns, places->lower_rows);
    const display_analyzer analyzer = {.area = {BAR_INSET, BAR_INSET, grid.columns - 2 * BAR_INSET, grid.rows - 2 * BAR_INSET},
                                       .levels = state->levels,
                                       .channels = state->channels,
                                       .from_middle = state->from_middle,
                                       .dimmed = state->dimmed,
                                       .still = state->still};
    if (state->message == NULL && (state->levels != NULL || state->channels != NULL)) {
        grid.screen.analyzer = &analyzer;
    }
    ui_members_add(gathering, ASSEMBLY_BOARD_SCREEN, display_screen_grid_kind(), &grid, 0.0F, 0.0F);
    const display_notice notice = {words(state), state->phosphor, grid.columns, grid.rows};
    if (notice.message.text != NULL) {
        ui_members_add(gathering, ASSEMBLY_BOARD_NOTICE, display_notice_kind(), &notice, grid.left, grid.top);
    }
    if (!state->sample) {
        const control_area area = {.metal = state->metal,
                                   .width = lower.glass.w,
                                   .height = lower.glass.h,
                                   .corner = CONTROL_RING_AREA_CORNER,
                                   .focused = state->focused};
        ui_members_add(gathering, ASSEMBLY_BOARD_AREA, control_area_kind(), &area, -CONTROL_RING_ROOM, -CONTROL_RING_ROOM);
    }
}

/**
 * @brief Whether the board can show a state.
 * @param given an ::assembly_board
 * @return false without places for the large plate or when a member refuses its state
 */
static bool fits(const void *given) {
    const assembly_board *const state = given;
    const assembly_arrangement *const places = state->places;
    if (places == NULL || !places->large || places->columns < 1 || places->columns > DISPLAY_LONGEST || places->lower_rows < 1 ||
        places->lower_rows > DISPLAY_LONGEST) {
        return false;
    }
    ui_gathering trial = ui_members_trial();
    gather(&trial, state);
    return ui_members_fit(&trial);
}

/**
 * @brief Arranges the board and puts the shade above any words.
 * @param memory what the board remembers
 * @param given an ::assembly_board
 * @param time now
 * @param letters help with letters
 * @param parts receives the screen with any notice, area and ring
 * @return the parts and time of the next change, or #UI_ARRANGED_NOT when memory runs out
 */
static ui_arranged arrange(void *memory, const void *given, double time, const ui_letters *letters, ui_part *parts) {
    remembered *const board = memory;
    const assembly_board *const state = given;
    ui_gathering gathering = ui_members_begin(&board->members, time, letters, parts, MOST_PARTS);
    gather(&gathering, state);
    const ui_arranged result = ui_members_end(&gathering);
    if (result.count == UI_ARRANGED_NOT) {
        return result;
    }
    if (words(state).text != NULL) {
        assembly_under_shade(parts, result.count, ASSEMBLY_BOARD_SCREEN);
    }
    board->action = ASSEMBLY_BOARD_STYLE;
    if (state->message != NULL) {
        board->action = state->retry != NULL ? ASSEMBLY_BOARD_RETRY : UI_ACTION_NONE;
    }
    return result;
}

/**
 * @brief A key acts at once. A pointer that began on the board may leave it towards the top or left.
 * @param memory what the board remembers
 * @param part what was pressed or NULL
 * @param press what happened
 * @return the request for this state, or no action
 */
static ui_action press_board(void *memory, const ui_part *part, const ui_press *press) {
    const remembered *const board = memory;
    const bool released = part != NULL && press->step == UI_PRESS_UP && press->x <= part->place.x + part->place.w &&
                          press->y <= part->place.y + part->place.h;
    return (ui_action){released || press->step == UI_PRESS_CHOSEN ? board->action : UI_ACTION_NONE, 0.0F};
}

const ui_kind *assembly_board_kind(void) {
    static const ui_kind kind = {.memory = sizeof(remembered),
                                 .most_parts = MOST_PARTS,
                                 .fits = fits,
                                 .arrange = arrange,
                                 .paint = ui_members_paint,
                                 .density = ui_members_density,
                                 .press = press_board,
                                 .close = ui_members_close};
    return &kind;
}
