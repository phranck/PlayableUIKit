/**
 * @file list.c
 * @brief A list in a display: which lines are in sight, and what pointer, finger, wheel and keys do to them.
 */
#include "lines.h"
#include "panes.h"
#include <kit/number.h>
#include <math.h>

/** @brief Empty rows above the first line. */
#define LIST_TOP 2
/** @brief Rows from the middle of a list without a line up to its words. */
#define EMPTY_RISE 4
/** @brief How far a pointer moves before it carries a line, and a finger before it scrolls or carries, in points. */
#define POINTER_THRESHOLD 3.0F
/** @brief See #POINTER_THRESHOLD. */
#define FINGER_THRESHOLD 8.0F
/** @brief How near an edge a carried line lets the list go on, in points. */
#define CARRY_EDGE 14.0F
/** @brief Seconds from one line to the next while it does. */
#define CARRY_SECONDS 0.15

/** @brief What a hand does. */
typedef enum {
    HAND_RESTS,   /**< @brief Nothing. The default. */
    HAND_PRESSES, /**< @brief It is down and has not moved yet. */
    HAND_SCROLLS, /**< @brief A finger moves the list. */
    HAND_CARRIES  /**< @brief It carries a line. */
} hand_action;

/** @brief What a list remembers. */
typedef struct {
    display_pane_memory pane;      /**< @brief The glass with its dots. */
    display_list shown;            /**< @brief The last state. Its texts are not read. */
    int words[DISPLAY_LIST_SIGHT]; /**< @brief The results of display_line_word() for the lines in sight. */
    int first;                     /**< @brief Index of the first line in sight. */
    bool scrolled;                 /**< @brief True once somebody scrolled. It does not follow the present line any more. */
    float rest;                    /**< @brief What is left of a way that was less than a line, in lines. */
    bool over;                     /**< @brief True while a pointer is over it. */
    float x;                       /**< @brief Where pointer or finger was last. */
    float y;                       /**< @brief The same downwards. */
    hand_action hand;              /**< @brief What it does. */
    float start;                   /**< @brief Where it went down. */
    int line;                      /**< @brief Index of the line it went down on, or -1. */
    bool carries;                  /**< @brief True when it can carry that line. */
    int target;                    /**< @brief Where a carried line would get to. */
    double onward;                 /**< @brief When the list goes on under it. */
    int clicked;                   /**< @brief Number of the line that was clicked last, from 1, or 0. */
    double clicked_at;             /**< @brief When that was. */
} remembered;

/** @brief No action. */
static const ui_action NOTHING = {UI_ACTION_NONE, 0.0F};

/**
 * @brief Keeps a whole number between 0 and an upper limit.
 * @param value the number
 * @param most  the limit. The result is 0 when it is negative
 * @return the number within the limits
 */
static int within(int value, int most) {
    const int limited = value < most ? value : most;
    return limited > 0 ? limited : 0;
}

display_list_move display_list_move_of(float value) {
    const int both = (int)ui_number_within(value, (float)(DISPLAY_LIST_LINES * DISPLAY_LIST_LINES - 1));
    return (display_list_move){both / DISPLAY_LIST_LINES, both % DISPLAY_LIST_LINES};
}

int display_list_sight(const display_list *list) {
    return within((display_pane_rows(&list->pane) - LIST_TOP) / display_line_pitch(list->form), DISPLAY_LIST_SIGHT);
}

/**
 * @brief How many lines a list shows at once.
 * @param state the list
 * @return the lines, not more than it has
 */
static int seen_lines(const display_list *state) { return within(display_list_sight(state), state->count); }

/**
 * @brief Where a row of lines begins on the surface.
 * @param state the list
 * @param row   the row, 0 for the first one in sight
 * @return its upper edge in points
 */
static float top_of(const display_list *state, int row) {
    return display_pane_place(&state->pane, (display_area){0, LIST_TOP + row * display_line_pitch(state->form), 1, 1}).y;
}

/**
 * @brief Height of a line in points, with the gap below it.
 * @param state the list
 * @return the height
 */
static float line_height(const display_list *state) { return (float)display_line_pitch(state->form) * DISPLAY_DOT_PITCH; }

/**
 * @brief The line at a height. Beyond the edges of a full list the nearest one is meant.
 * @param list the list
 * @param y    the height on the surface
 * @return its index, or -1 below the last one
 */
static int line_at(const remembered *list, float y) {
    const display_list *const state = &list->shown;
    const float most = (float)(display_list_sight(state) - 1);
    const int row = (int)ui_number_within((y - top_of(state, 0)) / line_height(state), most);
    return row < seen_lines(state) ? list->first + row : -1;
}

/**
 * @brief What of a line in sight is below pointer or finger.
 * @param list the list
 * @param line index of the line
 * @return the tool, or #LINE_ITSELF
 */
static line_tool tool_at(const remembered *list, int line) {
    const display_pane *const pane = &list->shown.pane;
    const float left = display_pane_place(pane, (display_area){0, 0, 1, 1}).x;
    const int columns = display_pane_columns(pane);
    const int column = (int)ui_number_within((list->x - left) / DISPLAY_DOT_PITCH, (float)(columns - 1));
    return display_line_tool(&list->shown, columns, list->words[within(line - list->first, DISPLAY_LIST_SIGHT - 1)], column);
}

/**
 * @brief Whether the lines of a state can be shown.
 * @param state the state
 * @return false when there are too many, one has no title or a number means none of them
 */
static bool lines_fit(const display_list *state) {
    if (state->count < 0 || state->count > DISPLAY_LIST_LINES || (state->count > 0 && state->lines == NULL)) {
        return false;
    }
    for (int index = 0; index < state->count; index++) {
        if (state->lines[index].title == NULL) {
            return false;
        }
    }
    return state->present >= 0 && state->present <= state->count && state->chosen >= 0 && state->chosen <= state->count;
}

/**
 * @brief Whether a state can be shown, as ui_kind::fits says.
 * @param given the state, a ::display_list
 * @return false when its glass has no room for a line, or a number or a line of it cannot be shown
 */
static bool fits(const void *given) {
    const display_list *const state = given;
    const bool named = state->form == DISPLAY_LIST_SINGLE || state->form == DISPLAY_LIST_DOUBLE;
    const bool measured = state->heard >= 0.0F && state->heard <= 1.0F && state->twice >= 0.0 && isfinite(state->twice);
    return named && measured && display_pane_fits(&state->pane) && display_list_sight(state) >= 1 && lines_fit(state);
}

/**
 * @brief Lets the list begin with another line, as far as there are enough behind it.
 * @param list the list
 * @param line index of the line
 */
static void scroll_to(remembered *list, int line) {
    list->first = within(line, list->shown.count - seen_lines(&list->shown));
    list->scrolled = true;
}

/**
 * @brief Moves the list on. What is less than a line waits for the next time.
 * @param list  the list
 * @param lines how many lines, towards its end above 0
 */
static void scroll_by(remembered *list, float lines) {
    const float most = (float)DISPLAY_LIST_LINES;
    const float way = ui_number_within(list->rest + lines + most, 2.0F * most) - most;
    const int whole = (int)way;
    list->rest = way - (float)whole;
    if (whole != 0) {
        scroll_to(list, list->first + whole);
    }
}

/**
 * @brief Takes a new state, and brings those lines into sight that belong there.
 * @param list  the list
 * @param state the state
 */
static void take_state(remembered *list, const display_list *state) {
    const bool chose = state->chosen > 0 && state->chosen != list->shown.chosen;
    if (state->count != list->shown.count || state->form != list->shown.form) {
        // Another line may have come under the hand
        list->hand = HAND_RESTS;
        list->clicked = 0;
    }
    list->shown = *state;
    list->shown.lines = NULL;
    list->shown.empty = NULL;
    const int seen = seen_lines(state);
    list->first = within(list->scrolled ? list->first : state->present - 1 - seen / 2, state->count - seen);
    const int line = state->chosen - 1;
    if (chose && (line < list->first || line >= list->first + seen)) {
        scroll_to(list, line < list->first ? line : line - seen + 1);
    }
}

/**
 * @brief Finds where a carried line would get to, and moves the list on while the hand is at an edge of it.
 * @param list the list
 * @param time now
 * @return when the list moves on again, or infinity
 */
static double carry(remembered *list, double time) {
    if (list->hand != HAND_CARRIES) {
        return INFINITY;
    }
    const int most = list->shown.count - seen_lines(&list->shown);
    const bool back = list->y < CARRY_EDGE && list->first > 0;
    const bool on = list->y > list->shown.pane.height - CARRY_EDGE && list->first < most;
    if (!back && !on) {
        list->onward = time + CARRY_SECONDS;
    } else if (time >= list->onward) {
        scroll_to(list, list->first + (on ? 1 : -1));
        list->onward = time + CARRY_SECONDS;
    }
    const int line = line_at(list, list->y);
    list->target = line >= 0 ? line : list->shown.count - 1;
    return back || on ? list->onward : INFINITY;
}

/**
 * @brief Which line is shown at a place while one is carried.
 * @param list  the list
 * @param place index of the place
 * @return index of the line
 */
static int line_shown_at(const remembered *list, int place) {
    if (list->hand != HAND_CARRIES) {
        return place;
    }
    if (place == list->target) {
        return list->line;
    }
    const int other = place > list->target ? place - 1 : place;
    return other >= list->line ? other + 1 : other;
}

/**
 * @brief Draws the lines in sight, or the words of an empty list.
 * @param list    the list
 * @param state   its state
 * @param letters help of the host, or NULL
 * @return the dots, or NULL when memory runs out
 */
static display *draw_lines(remembered *list, const display_list *state, const ui_letters *letters) {
    const int columns = display_pane_columns(&state->pane);
    const int rows = display_pane_rows(&state->pane);
    display *const drawn = display_open(columns, rows, state->pane.phosphor);
    if (drawn == NULL) {
        return NULL;
    }
    if (state->count == 0 && state->empty != NULL) {
        const display_lettering lettering = {.tone = state->strong ? DISPLAY_NORMAL : DISPLAY_DIM};
        const int column = (columns - display_text_columns(state->empty, lettering, letters)) / 2;
        display_write(drawn, state->empty, column, rows / 2 - EMPTY_RISE, lettering, letters);
    }
    const bool points = list->over && !state->touched && list->hand != HAND_CARRIES;
    const int pointed = points ? line_at(list, list->y) : -1;
    const int number = state->form == DISPLAY_LIST_DOUBLE ? display_line_numbers(state, letters) : 0;
    for (int row = 0; row < seen_lines(state); row++) {
        const int place = list->first + row;
        const line_look look = {.index = line_shown_at(list, place),
                                .row = LIST_TOP + row * display_line_pitch(state->form),
                                .pointed = place == pointed,
                                .carried = list->hand == HAND_CARRIES && place == list->target,
                                .number = number};
        list->words[row] = display_line_word(&state->lines[look.index], letters);
        if (!display_line_draw(drawn, state, &look, letters)) {
            display_close(drawn);
            return NULL;
        }
    }
    return drawn;
}

/**
 * @brief The place of a line for aids. The first one reaches to the upper edge of the display, and the last one of a full display
 * to the lower edge.
 * @param list the list
 * @param row  its row in sight
 * @return the part
 */
static ui_part line_part(const remembered *list, int row) {
    const display_list *const state = &list->shown;
    const float top = row == 0 ? 0.0F : top_of(state, row);
    const float bottom = row == display_list_sight(state) - 1 ? state->pane.height : top_of(state, row + 1);
    const int line = line_shown_at(list, list->first + row);
    ui_part part = {.name = DISPLAY_LIST_LINE + (uint32_t)line, .place = {0.0F, top, state->pane.width, bottom - top}};
    part.aid.role = state->form == DISPLAY_LIST_SINGLE ? UI_AID_CHOICE : UI_AID_BUTTON;
    part.aid.value = state->form == DISPLAY_LIST_SINGLE && line + 1 == state->present ? 1.0F : 0.0F;
    return part;
}

/**
 * @brief Arranges a list, as ui_kind::arrange says.
 * @param memory  the list
 * @param given   its new state, a ::display_list
 * @param time    now
 * @param letters help of the host with letters
 * @param parts   receives its glass and the places of its lines
 * @return the parts, and when it moves on under a carried line, or #UI_ARRANGED_NOT when memory runs out
 */
static ui_arranged arrange(void *memory, const void *given, double time, const ui_letters *letters, ui_part *parts) {
    remembered *const list = memory;
    const display_list *const state = given;
    take_state(list, state);
    const double next = carry(list, time);
    display *const drawn = draw_lines(list, state, letters);
    if (drawn == NULL) {
        return (ui_arranged){UI_ARRANGED_NOT, INFINITY};
    }
    (void)display_pane_take(&list->pane, &state->pane, drawn);
    parts[0] = display_pane_part(&list->pane, DISPLAY_PANE_FRAME);
    parts[0].touch = UI_TOUCH_TAKES;
    parts[0].aid.role = UI_AID_LIST;
    parts[1] = display_pane_part(&list->pane, DISPLAY_PANE_DOTS);
    parts[2] = display_pane_part(&list->pane, DISPLAY_PANE_SHADE);
    const int seen = seen_lines(state);
    for (int row = 0; row < seen; row++) {
        parts[DISPLAY_PANE_SHADE + row] = line_part(list, row);
    }
    return (ui_arranged){DISPLAY_PANE_SHADE + seen, next};
}

/**
 * @brief Paints a part of a list, as ui_kind::paint says.
 * @param memory the list
 * @param part   the part
 * @param target its clear picture
 */
static void paint(const void *memory, const ui_part *part, ui_target *target) {
    display_pane_paint(&((const remembered *)memory)->pane, part, target);
}

/**
 * @brief An action that means a line.
 * @param name the action
 * @param line index of the line
 * @return the action
 */
static ui_action about(uint32_t name, int line) { return (ui_action){name, (float)line}; }

/**
 * @brief Answers a click. Beside the tools of a line a pointer needs two of them, because one would interrupt what plays.
 * @param list the list
 * @param time when
 * @return the action
 */
static ui_action click(remembered *list, double time) {
    const display_list *const state = &list->shown;
    const int line = line_at(list, list->y);
    const ui_rect whole = {0.0F, 0.0F, state->pane.width, state->pane.height};
    if (line < 0 || line != list->line || !ui_rect_contains(whole, list->x, list->y)) {
        return NOTHING;
    }
    const bool removed = list->words[within(line - list->first, DISPLAY_LIST_SIGHT - 1)] > 0;
    const bool alone = state->touched || state->twice <= 0.0;
    const bool again = !alone && list->clicked == line + 1 && time - list->clicked_at <= state->twice;
    const line_tool tool = tool_at(list, line);
    list->clicked = tool == LINE_ITSELF && again ? 0 : line + 1;
    list->clicked_at = time;
    if (tool == LINE_ITSELF) {
        return (alone || again) && !removed ? about(DISPLAY_LIST_USED, line) : NOTHING;
    }
    // The word that brings a line back stands where its cross was, so the second click of two would undo the first
    if (tool == LINE_GRIP || again) {
        return NOTHING;
    }
    return about(removed ? DISPLAY_LIST_USED : DISPLAY_LIST_DISCARDED, line);
}

/**
 * @brief Lets a hand take hold of the list.
 * @param list the list, with the place of the hand
 */
static void take_hold(remembered *list) {
    const display_list *const state = &list->shown;
    list->hand = HAND_PRESSES;
    list->start = list->y;
    list->rest = 0.0F;
    list->line = line_at(list, list->y);
    const bool movable = list->line >= 0 && state->changes && state->form == DISPLAY_LIST_DOUBLE &&
                         list->words[within(list->line - list->first, DISPLAY_LIST_SIGHT - 1)] == 0;
    // A finger scrolls everywhere but at the grip
    list->carries = movable && (!state->touched || tool_at(list, list->line) == LINE_GRIP);
}

/**
 * @brief Moves the hand that is down.
 * @param list   the list, with the new place of the hand
 * @param before where it was
 * @param time   when
 */
static void drag(remembered *list, float before, double time) {
    const bool touched = list->shown.touched;
    const bool far = fabsf(list->y - list->start) > (touched ? FINGER_THRESHOLD : POINTER_THRESHOLD);
    if (list->hand == HAND_PRESSES && far) {
        if (list->carries) {
            list->hand = HAND_CARRIES;
            list->target = list->line;
            list->onward = time + CARRY_SECONDS;
            // The lines stay where they are under the hand
            list->scrolled = true;
        } else if (touched) {
            list->hand = HAND_SCROLLS;
        }
    }
    if (list->hand == HAND_SCROLLS) {
        scroll_by(list, (before - list->y) / line_height(&list->shown));
    }
}

/**
 * @brief Lets go of the list.
 * @param list the list, with the place of the hand
 * @param time when
 * @return the action
 */
static ui_action let_go(remembered *list, double time) {
    const hand_action did = list->hand;
    list->hand = HAND_RESTS;
    if (did == HAND_PRESSES) {
        return click(list, time);
    }
    if (did != HAND_CARRIES || list->target == list->line) {
        return NOTHING;
    }
    return about(DISPLAY_LIST_MOVED, list->line * DISPLAY_LIST_LINES + list->target);
}

/**
 * @brief Answers what pointer, finger or wheel does.
 * @param list  the list
 * @param press what happened
 * @return the action
 */
static ui_action point(remembered *list, const ui_press *press) {
    const float before = list->y;
    if (press->step == UI_PRESS_AWAY || press->step == UI_PRESS_CANCELED) {
        list->over = list->over && press->step == UI_PRESS_CANCELED;
        list->hand = HAND_RESTS;
        return NOTHING;
    }
    list->x = press->x;
    list->y = press->y;
    switch (press->step) {
    case UI_PRESS_OVER:
        list->over = true;
        break;
    case UI_PRESS_DOWN:
        take_hold(list);
        break;
    case UI_PRESS_MOVED:
        drag(list, before, press->time);
        break;
    case UI_PRESS_UP:
        return let_go(list, press->time);
    case UI_PRESS_ROLLED:
        scroll_by(list, press->turn / line_height(&list->shown));
        break;
    case UI_PRESS_NOTCHED:
        scroll_by(list, press->turn);
        break;
    default:
        break;
    }
    return NOTHING;
}

/**
 * @brief Lets the arrow keys choose a line. They begin at the present one.
 * @param list the list
 * @param step how many lines further down
 * @return the action
 */
static ui_action choose(const remembered *list, int step) {
    const display_list *const state = &list->shown;
    const int from = state->chosen > 0 ? state->chosen : state->present;
    return state->count > 0 ? about(DISPLAY_LIST_SELECTED, within(from - 1 + step, state->count - 1)) : NOTHING;
}

/**
 * @brief Answers a key or an aid.
 * @param list the list
 * @param part the list itself or one of its lines
 * @param step what it asks for
 * @return the action
 */
static ui_action operate(const remembered *list, const ui_part *part, ui_press_step step) {
    const int page = seen_lines(&list->shown);
    switch (step) {
    case UI_PRESS_CHOSEN:
        if (part->name >= DISPLAY_LIST_LINE) {
            return about(DISPLAY_LIST_USED, (int)(part->name - DISPLAY_LIST_LINE));
        }
        return list->shown.chosen > 0 ? about(DISPLAY_LIST_USED, list->shown.chosen - 1) : NOTHING;
    case UI_PRESS_RAISED:
        return choose(list, 1);
    case UI_PRESS_LOWERED:
        return choose(list, -1);
    case UI_PRESS_RAISED_FAR:
        return choose(list, page);
    case UI_PRESS_LOWERED_FAR:
        return choose(list, -page);
    case UI_PRESS_MOST:
        return choose(list, DISPLAY_LIST_LINES);
    case UI_PRESS_LEAST:
        return choose(list, -DISPLAY_LIST_LINES);
    default:
        return NOTHING;
    }
}

/**
 * @brief Answers a press, as ui_kind::press says.
 * @param memory the list
 * @param part   the list or a line of it, or NULL for a pointer beside it
 * @param press  what happened
 * @return one of the actions of a list, or none
 */
static ui_action press_list(void *memory, const ui_part *part, const ui_press *press) {
    remembered *const list = memory;
    const bool by_key = press->step >= UI_PRESS_CHOSEN && press->step <= UI_PRESS_LEAST;
    if (!by_key) {
        const ui_press away = {.step = UI_PRESS_AWAY};
        return point(list, part != NULL ? press : &away);
    }
    // Under a hand the lines are not where a key means them
    return part != NULL && list->hand == HAND_RESTS ? operate(list, part, press->step) : NOTHING;
}

/**
 * @brief Releases what a list holds, as ui_kind::close says.
 * @param memory the list
 */
static void close(void *memory) { display_close(((remembered *)memory)->pane.drawn); }

const ui_kind *display_list_kind(void) {
    static const ui_kind kind = {.memory = sizeof(remembered),
                                 .most_parts = DISPLAY_PANE_SHADE + DISPLAY_LIST_SIGHT,
                                 .fits = fits,
                                 .arrange = arrange,
                                 .paint = paint,
                                 .press = press_list,
                                 .close = close};
    return &kind;
}
