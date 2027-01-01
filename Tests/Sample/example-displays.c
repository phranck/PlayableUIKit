/**
 * @file example-displays.c
 * @brief Examples of displays with texts, with a drawing of the host and with a list.
 */
#include "making.h"
#include <controls/recess.h>
#include <displays/levels.h>
#include <displays/list.h>
#include <displays/screen.h>
#include <kit/number.h>

/** @brief Width of the glass in points. */
#define GLASS_WIDTH 270.0F
/** @brief Columns behind it. */
#define COLUMNS 130
/** @brief Height of a glass with one text in points. */
#define LOW_GLASS 50.0F
/** @brief Rows behind it. */
#define LOW_ROWS 20
/** @brief Height of a glass with several lines. */
#define HIGH_GLASS 90.0F
/** @brief Height of a list with four lines. */
#define LIST_GLASS 154.0F
/** @brief The place of the pointer over the second line of a list. */
#define LINE_X 90.0F
/** @brief See #LINE_X. */
#define LINE_Y 75.0F
/** @brief Bands of the analyzer. */
#define BANDS 32
/** @brief The loudest band comes again after so many. */
#define WAVE 9
/** @brief Seconds until the bars of the analyzer have risen. */
#define RISEN 0.05
/** @brief Dots that stay free around the bars. */
#define EDGE 2
/** @brief A text that is longer than a display. */
#define LONG_TEXT "Everything is playable, also what is longer than its display"

/** @brief A screen with one text and its name. */
typedef struct {
    const char *name;          /**< @brief Name of the example. */
    float height;              /**< @brief Height of its glass. */
    display_phosphor phosphor; /**< @brief Color of its light. */
    display_text text;         /**< @brief The text. */
} named_screen;

/** @brief An analyzer and its name. */
typedef struct {
    const char *name;          /**< @brief Name of the example. */
    display_analyzer analyzer; /**< @brief Its state without its area and its levels. */
    bool parted;               /**< @brief True when left and right stand side by side. */
} named_analyzer;

/** @brief A list and its name. */
typedef struct {
    const char *name;  /**< @brief Name of the example. */
    display_list list; /**< @brief Its state without its pane and its lines. */
    bool pointed;      /**< @brief True when a pointer is over its second line. */
} named_list;

/** @brief Every light, lettering, brightness and place of a text. */
static const named_screen SCREENS[] = {
    {"Blue",
     LOW_GLASS,
     DISPLAY_BLUE,
     {.text = "playable", .line = {.length = COLUMNS}, .lettering = {DISPLAY_NAME, DISPLAY_NORMAL, 1}}},
    {"White",
     LOW_GLASS,
     DISPLAY_WHITE,
     {.text = "playable", .line = {.length = COLUMNS}, .lettering = {DISPLAY_NAME, DISPLAY_NORMAL, 1}}},
    {"Amber",
     LOW_GLASS,
     DISPLAY_AMBER,
     {.text = "playable", .line = {.length = COLUMNS}, .lettering = {DISPLAY_NAME, DISPLAY_NORMAL, 1}}},
    {"Small letters",
     LOW_GLASS,
     DISPLAY_BLUE,
     {.text = "Küche", .row = 5, .line = {.length = COLUMNS}, .lettering = {.tone = DISPLAY_NORMAL}}},
    {"Tiny letters",
     LOW_GLASS,
     DISPLAY_BLUE,
     {.text = "HomePod mini", .row = 5, .line = {.length = COLUMNS}, .lettering = {DISPLAY_TINY, DISPLAY_NORMAL, 1}}},
    {"Numbers",
     LOW_GLASS,
     DISPLAY_BLUE,
     {.text = "-12:34", .row = 3, .line = {.length = COLUMNS}, .lettering = {DISPLAY_NUMBER, DISPLAY_NORMAL, 1}}},
    {"Faint",
     LOW_GLASS,
     DISPLAY_BLUE,
     {.text = "Faint", .row = 5, .line = {.length = COLUMNS}, .lettering = {.tone = DISPLAY_FAINT}}},
    {"Dim", LOW_GLASS, DISPLAY_BLUE, {.text = "Dim", .row = 5, .line = {.length = COLUMNS}, .lettering = {.tone = DISPLAY_DIM}}},
    {"Bright",
     LOW_GLASS,
     DISPLAY_BLUE,
     {.text = "Bright", .row = 5, .line = {.length = COLUMNS}, .lettering = {.tone = DISPLAY_BRIGHT}}},
    {"Brightest",
     LOW_GLASS,
     DISPLAY_BLUE,
     {.text = "Brightest", .row = 5, .line = {.length = COLUMNS}, .lettering = {.tone = DISPLAY_PEAK}}},
    {"In the middle",
     LOW_GLASS,
     DISPLAY_BLUE,
     {.text = "Middle",
      .row = 5,
      .line = {.length = COLUMNS, .alignment = DISPLAY_CENTER},
      .lettering = {.tone = DISPLAY_NORMAL}}},
    {"At the right",
     LOW_GLASS,
     DISPLAY_BLUE,
     {.text = "Right", .row = 5, .line = {.length = COLUMNS, .alignment = DISPLAY_RIGHT}, .lettering = {.tone = DISPLAY_NORMAL}}},
    {"Running",
     LOW_GLASS,
     DISPLAY_BLUE,
     {.text = LONG_TEXT, .row = 5, .line = {.length = COLUMNS}, .lettering = {.tone = DISPLAY_NORMAL}}},
    {"Cut off",
     LOW_GLASS,
     DISPLAY_BLUE,
     {.text = LONG_TEXT, .row = 5, .line = {.length = COLUMNS, .still = true}, .lettering = {.tone = DISPLAY_NORMAL}}},
    {"Several lines",
     HIGH_GLASS,
     DISPLAY_BLUE,
     {.text = LONG_TEXT, .line = {.length = COLUMNS}, .lettering = {.tone = DISPLAY_NORMAL}, .lines = 4}},
    {"Downwards",
     HIGH_GLASS,
     DISPLAY_BLUE,
     {.text = "Down", .column = 60, .line = {.length = 40, .down = true}, .lettering = {.tone = DISPLAY_NORMAL}}},
    {"Empty", LOW_GLASS, DISPLAY_BLUE, {.text = "", .line = {.length = COLUMNS}}},
};

/** @brief The analyzers. */
static const named_analyzer ANALYZERS[] = {
    {"One row of bars", {.dimmed = false}, false},
    {"Left and right", {.dimmed = false}, true},
    {"From the middle", {.from_middle = true}, false},
    {"Dimmed", {.dimmed = true}, false},
};

/** @brief The chapters of an episode. */
static const display_list_line CHAPTERS[] = {
    {.title = "Welcome", .behind = "00:00"},
    {.title = "What everybody asks", .behind = "04:12"},
    {.title = "A chapter whose name is longer than the line", .behind = "17:40"},
    {.title = "Letters", .behind = "42:05"},
    {.title = "Goodbye", .behind = "58:31"},
};
/** @brief The word that brings a removed line back. */
#define UNDO "Undo"
/** @brief A list with room for lines that somebody moves and removes. */
typedef struct {
    display_list list;                           /**< @brief The list. */
    display_list_line lines[UI_COUNT(CHAPTERS)]; /**< @brief Its lines. The chapters are the most. */
} made_list;
/** @brief The episodes that play next. What stands behind one is its time, also while it is removed. */
static const display_list_line QUEUE[] = {
    {.title = "Of maps and roads", .above = "The long way", .number = "1", .behind = "1:12"},
    {.title = "Night shift", .above = "Radio at night", .number = "2", .behind = "0:48"},
    {.title = "The old harbor", .above = "City walks", .number = "3", .behind = "0:36", .removed = true},
    {.title = "Letters", .above = "The long way", .number = "4", .behind = "0:55"},
};
/** @brief The lists. */
static const named_list LISTS[] = {
    {"Nothing is heard", {.form = DISPLAY_LIST_SINGLE, .count = UI_COUNT(CHAPTERS)}, false},
    {"One is heard", {.form = DISPLAY_LIST_SINGLE, .count = UI_COUNT(CHAPTERS), .present = 2, .heard = 0.4F}, false},
    {"Chosen with the keys", {.form = DISPLAY_LIST_SINGLE, .count = UI_COUNT(CHAPTERS), .present = 1, .chosen = 3}, false},
    {"Two texts", {.form = DISPLAY_LIST_DOUBLE, .count = UI_COUNT(QUEUE), .changes = true}, false},
    {"Below a pointer", {.form = DISPLAY_LIST_DOUBLE, .count = UI_COUNT(QUEUE), .changes = true}, true},
    {"Below a finger", {.form = DISPLAY_LIST_DOUBLE, .count = UI_COUNT(QUEUE), .changes = true, .touched = true}, false},
    {"More contrast", {.form = DISPLAY_LIST_DOUBLE, .count = UI_COUNT(QUEUE), .strong = true}, false},
    {"Empty", {.form = DISPLAY_LIST_DOUBLE, .empty = "Nothing plays next"}, false},
};

/**
 * @brief Begins an example with a recess for a glass.
 * @param set    the examples
 * @param title  its name
 * @param height height of the glass in points
 */
static void begin_glass(examples *set, example_title title, float height) {
    const control_recess recess = {
        .metal = set->metal, .form = CONTROL_DISPLAY_RECESS, .width = GLASS_WIDTH, .height = height, .corner = DISPLAY_CORNER};
    (void)example_alone(set, title, control_recess_kind(), &recess, sizeof recess,
                        (example_size){GLASS_WIDTH, height, CONTROL_RECESS_ROOM});
}

/**
 * @brief The levels of a sound in which every band has another height.
 * @return the levels
 */
static display_levels wave(void) {
    display_levels levels = {.count = BANDS};
    float reading[BANDS];
    for (int band = 0; band < BANDS; band++) {
        reading[band] = (float)(band % WAVE + 1) / (float)WAVE;
    }
    display_levels_take(&levels, reading, BANDS);
    (void)display_levels_advance(&levels, RISEN, true);
    return levels;
}

/**
 * @brief The bars of an analyzer, which a host draws.
 * @param set the examples
 */
static void make_drawing(examples *set) {
    set->drawing = display_open(COLUMNS, LOW_ROWS, DISPLAY_BLUE);
    if (set->drawing == NULL) {
        set->failed = true;
        return;
    }
    const display_levels levels = wave();
    display_draw_analyzer(set->drawing, 0, &levels, NULL, false);
    const display_screen screen = {.pane = {.phosphor = DISPLAY_BLUE, .width = GLASS_WIDTH, .height = LOW_GLASS},
                                   .drawing = set->drawing};
    begin_glass(set, (example_title){"Display", "Drawing of the host"}, LOW_GLASS);
    example_show(set, display_screen_kind(), example_keep(set, &screen, sizeof screen), EXAMPLE_MARGIN, EXAMPLE_MARGIN);
}

/**
 * @brief All analyzers.
 * @param set the examples
 */
static void make_analyzers(examples *set) {
    const display_levels levels = wave();
    const display_levels both[] = {levels, levels};
    const display_levels *const kept = example_keep(set, both, sizeof both);
    for (int index = 0; index < UI_COUNT(ANALYZERS); index++) {
        display_analyzer *const analyzer = example_keep(set, &ANALYZERS[index].analyzer, sizeof(display_analyzer));
        if (kept == NULL || analyzer == NULL) {
            return;
        }
        analyzer->area = (display_area){EDGE, EDGE, COLUMNS - 2 * EDGE, LOW_ROWS - 2 * EDGE};
        analyzer->levels = kept;
        analyzer->channels = ANALYZERS[index].parted ? kept : NULL;
        const display_screen screen = {.pane = {.phosphor = DISPLAY_BLUE, .width = GLASS_WIDTH, .height = LOW_GLASS},
                                       .analyzer = analyzer};
        begin_glass(set, (example_title){"Analyzer", ANALYZERS[index].name}, LOW_GLASS);
        example_show(set, display_screen_kind(), example_keep(set, &screen, sizeof screen), EXAMPLE_MARGIN, EXAMPLE_MARGIN);
    }
}

/**
 * @brief Removes a line, which then has the word that brings it back, or brings it back with its time.
 * @param line    the line
 * @param removed true to remove it
 */
static void remove_line(display_list_line *line, bool removed) {
    line->removed = removed;
    for (int index = 0; index < UI_COUNT(QUEUE); index++) {
        if (QUEUE[index].title == line->title) {
            line->behind = removed ? UNDO : QUEUE[index].behind;
        }
    }
}

/**
 * @brief The number of a line after another one, or itself, was moved.
 * @param number its number, from 1, or 0 for none
 * @param move   which line was moved, and where
 * @return its number now
 */
static int number_after(int number, display_list_move move) {
    const int index = number - 1;
    if (index < 0) {
        return number;
    }
    if (index == move.from) {
        return move.to + 1;
    }
    const int before = index > move.from ? index - 1 : index;
    return (before >= move.to ? before + 1 : before) + 1;
}

/**
 * @brief Moves a line. The numbers at the left edge stay in their order.
 * @param made the list
 * @param move which line, and where it goes
 */
static void move_line(made_list *made, display_list_move move) {
    const display_list_line moved = made->lines[move.from];
    const int step = move.to > move.from ? 1 : -1;
    for (int index = move.from; index != move.to; index += step) {
        made->lines[index] = made->lines[index + step];
    }
    made->lines[move.to] = moved;
    for (int index = 0; index < made->list.count; index++) {
        made->lines[index].number = QUEUE[index].number;
    }
    made->list.present = number_after(made->list.present, move);
    made->list.chosen = number_after(made->list.chosen, move);
}

/**
 * @brief Takes the actions of a list into its state.
 * @param held   the ::made_list
 * @param action its action
 */
static void answer_list(void *held, ui_action action) {
    made_list *const made = held;
    const int place = (int)action.value;
    if (action.name == DISPLAY_LIST_USED && made->lines[place].removed) {
        remove_line(&made->lines[place], false);
    } else if (action.name == DISPLAY_LIST_USED) {
        made->list.present = place + 1;
        made->list.heard = 0.0F;
    } else if (action.name == DISPLAY_LIST_SELECTED) {
        made->list.chosen = place + 1;
    } else if (action.name == DISPLAY_LIST_DISCARDED) {
        remove_line(&made->lines[place], true);
    } else if (action.name == DISPLAY_LIST_MOVED) {
        move_line(made, display_list_move_of(action.value));
    }
}

/**
 * @brief All lists.
 * @param set the examples
 */
static void make_lists(examples *set) {
    for (int index = 0; index < UI_COUNT(LISTS); index++) {
        made_list *const made = example_keep(set, &(made_list){.list = LISTS[index].list}, sizeof(made_list));
        if (made == NULL) {
            return;
        }
        const display_list_line *const lines = made->list.form == DISPLAY_LIST_SINGLE ? CHAPTERS : QUEUE;
        for (int line = 0; line < made->list.count; line++) {
            made->lines[line] = lines[line];
            if (lines[line].removed) {
                remove_line(&made->lines[line], true);
            }
        }
        made->list.pane = (display_pane){.phosphor = DISPLAY_BLUE, .width = GLASS_WIDTH, .height = LIST_GLASS};
        made->list.lines = made->lines;
        begin_glass(set, (example_title){"List", LISTS[index].name}, LIST_GLASS);
        example_show(set, display_list_kind(), &made->list, EXAMPLE_MARGIN, EXAMPLE_MARGIN);
        example_let_answer(set, answer_list, made);
        if (LISTS[index].pointed) {
            example_point_at(set, LINE_X, LINE_Y);
        }
    }
}

void make_displays(examples *set) {
    for (int index = 0; index < UI_COUNT(SCREENS); index++) {
        const named_screen *const shown = &SCREENS[index];
        const display_screen screen = {.pane = {.phosphor = shown->phosphor, .width = GLASS_WIDTH, .height = shown->height},
                                       .texts = &shown->text,
                                       .count = 1,
                                       .spoken = true};
        begin_glass(set, (example_title){"Display", shown->name}, shown->height);
        example_show(set, display_screen_kind(), example_keep(set, &screen, sizeof screen), EXAMPLE_MARGIN, EXAMPLE_MARGIN);
    }
    make_drawing(set);
    make_analyzers(set);
    make_lists(set);
}
