/**
 * @file test-view.c
 * @brief A host and a small invented interface: a knob that slides, a switch in front of it and a word in dots.
 */
#include "check.h"
#include <kit/kind.h>
#include <math.h>
#include <string.h>

/** @brief Parts of the invented interface. */
enum { KNOB = 1, SWITCH = 2, WORD = 3, PARTS = 3 };
/** @brief Its actions. */
enum { TURN_ON = 7, SLIDE = 8 };

/** @brief What the host shows. */
typedef struct {
    const char *word; /**< @brief The word in dots. */
    bool on;          /**< @brief State of the switch. */
    bool locked;      /**< @brief True when the switch cannot be operated. */
    bool passes;      /**< @brief True when the switch lets pointer and finger through to the knob. */
    int parts;        /**< @brief Number of parts to show. The kind refuses a negative one, and one more than it has is wrong. */
    ui_course course; /**< @brief Course of the knob, or no moments for one to the right. */
} state;

/** @brief What a view remembers. */
typedef struct {
    ui_course course; /**< @brief Course of the knob with its start. */
    ui_dots dots;     /**< @brief The word. */
    ui_press press;   /**< @brief The last press the kind was told. */
    uint32_t pressed; /**< @brief The part it belonged to. */
    int presses;      /**< @brief How many there were. */
} memory;

/** @brief Number of memories that were released. Only one thread runs these tests. */
static int released;
/** @brief What the kind that was asked last remembers about presses. */
static memory seen;

/** @brief The knob slides 30 points to the right within half a second. */
static const ui_moment TO_THE_RIGHT[] = {{0.0, 0.0F, 0.0F, 1.0F, 1.0F, 0.0F, 1.0F}, {0.5, 30.0F, 0.0F, 1.0F, 1.0F, 0.0F, 1.0F}};

/**
 * @brief Refuses a negative number of parts.
 * @param shown a ::state
 * @return false for one
 */
static bool fits(const void *shown) { return ((const state *)shown)->parts >= 0; }

/**
 * @brief Arranges the three parts.
 * @param remembered a ::memory
 * @param shown      a ::state
 * @param time       the present time
 * @param letters    help of the host with letters
 * @param parts      receives the parts
 * @return their number
 */
static ui_arranged arrange(void *remembered, const void *shown, double time, const ui_letters *letters, ui_part *parts) {
    memory *own = remembered;
    const state *now = shown;
    if (now->course.count > 0) {
        own->course = now->course;
    } else if (own->course.count == 0) {
        own->course = (ui_course){TO_THE_RIGHT, UI_COUNT(TO_THE_RIGHT), time, false};
    }
    ui_dots_close(&own->dots);
    const ui_letters_line line = {now->word, strlen(now->word), UI_LETTERS_TEXT, 4.0F, 4, 3};
    const bool drawn = ui_dots_open(&own->dots, letters, &line);
    parts[0] = (ui_part){.name = KNOB,
                         .picture = 1U,
                         .place = {0.0F, 0.0F, 40.0F, 20.0F},
                         .course = &own->course,
                         .touch = UI_TOUCH_TAKES,
                         .aid = {UI_AID_SLIDER, false, 0.3F, 0.0F, 1.0F}};
    parts[1] = (ui_part){.name = SWITCH,
                         .picture = now->on ? 2U : 1U,
                         .place = {20.0F, 0.0F, 20.0F, 20.0F},
                         .touch = now->passes ? UI_TOUCH_PASSES : UI_TOUCH_TAKES,
                         .aid = {UI_AID_SWITCH, now->locked, now->on ? 1.0F : 0.0F, 0.0F, 0.0F}};
    parts[2] = (ui_part){.name = WORD,
                         .picture = drawn ? 1U : UI_PICTURE_NONE,
                         .place = {0.0F, 0.0F, drawn ? (float)own->dots.columns : 4.0F, 4.0F},
                         .aid = {.role = UI_AID_TEXT}};
    return (ui_arranged){now->parts, time + 60.0};
}

/**
 * @brief Paints the dots of the word, and every other part black.
 * @param remembered a ::memory
 * @param part       the part
 * @param target     the target
 */
static void paint(const void *remembered, const ui_part *part, ui_target *target) {
    const memory *own = remembered;
    if (part->name != WORD) {
        ui_draw_rect(target, ui_target_area(target), ui_color_dark(255));
        return;
    }
    for (int row = 0; row < own->dots.rows; row++) {
        for (int column = 0; column < own->dots.columns; column++) {
            ui_draw_rect(target, (ui_rect){(float)column, (float)row, 1.0F, 1.0F},
                         ui_color_dark(own->dots.coverage[row * own->dots.columns + column]));
        }
    }
}

/**
 * @brief Turns the switch when it is lifted or chosen, and slides the knob.
 * @param remembered a ::memory
 * @param part       the pressed part, or NULL
 * @param what       the press
 * @return the action
 */
static ui_action press(void *remembered, const ui_part *part, const ui_press *what) {
    memory *own = remembered;
    own->press = *what;
    own->pressed = part != NULL ? part->name : UI_PART_NONE;
    own->presses++;
    seen = *own;
    if (part != NULL && part->name == SWITCH && (what->step == UI_PRESS_UP || what->step == UI_PRESS_CHOSEN)) {
        return (ui_action){TURN_ON, 1.0F - part->aid.value};
    }
    if (part != NULL && part->name == KNOB && what->step == UI_PRESS_MOVED) {
        return (ui_action){SLIDE, what->x / 40.0F};
    }
    return (ui_action){UI_ACTION_NONE, 0.0F};
}

/**
 * @brief Releases the word.
 * @param remembered a ::memory
 */
static void release(void *remembered) {
    memory *own = remembered;
    ui_dots_close(&own->dots);
    released++;
}

/** @brief The invented kind. */
static const ui_kind KIND = {.memory = sizeof(memory),
                             .most_parts = PARTS,
                             .fits = fits,
                             .arrange = arrange,
                             .paint = paint,
                             .press = press,
                             .close = release};

/**
 * @brief A host whose letters are two dots wide each and covered by their code.
 * @param host     an int that counts the calls
 * @param line     the text
 * @param columns  width in dots
 * @param coverage receives the dots, or NULL to only measure
 * @return the width in dots
 */
static int draw_letters(void *host, const ui_letters_line *line, int columns, uint8_t *coverage) {
    ++*(int *)host;
    for (int index = 0; coverage != NULL && index < line->rows * columns; index++) {
        coverage[index] = (uint8_t)line->text[(index % columns) / 2];
    }
    return 2 * (int)line->length;
}

/**
 * @brief A host that measures another width than it draws.
 * @param host     not read
 * @param line     the text
 * @param columns  not read
 * @param coverage NULL to only measure
 * @return another width for either call
 */
// NOLINTNEXTLINE(readability-non-const-parameter): `ui_letters` prescribes the type
static int draw_wrongly(void *host, const ui_letters_line *line, int columns, uint8_t *coverage) {
    (void)host;
    (void)columns;
    return coverage == NULL ? 2 * (int)line->length : 1;
}

/** @brief A time at which the course of the knob has not begun yet. */
#define AT_REST 0.0

/**
 * @brief Presses at a place while the knob rests.
 * @param view the view
 * @param step what the pointer does
 * @param x    its place in the middle of the height
 * @return the action
 */
static ui_action at(ui_view *view, ui_press_step step, float x) {
    return ui_view_press(view, &(ui_press){.step = step, .x = x, .y = 10.0F, .time = AT_REST, .turn = 2.0F});
}

/**
 * @brief The parts come back with their places, courses and aids, and with the time of the next change.
 * @param view  a view that showed nothing yet
 * @param shown a valid state
 */
static void a_state_becomes_parts(ui_view *view, const state *shown) {
    int count = -1;
    CHECK(ui_view_parts(view, &count) == NULL && count == 0, "%d parts before the first update", count);
    CHECK(ui_view_update(view, shown, 100.0), "a valid state was refused");
    const ui_part *parts = ui_view_parts(view, &count);
    CHECK(count == PARTS && parts[0].name == KNOB && parts[2].name == WORD, "%d parts", count);
    CHECK(parts[0].course != NULL && parts[0].course->start == 100.0, "the knob does not move");
    CHECK(ui_view_next(view) == 160.0, "next change at %g", ui_view_next(view));
    CHECK(ui_view_update(view, shown, 101.0), "a second update was refused");
    parts = ui_view_parts(view, &count);
    CHECK(parts[0].course->start == 100.0, "the course started anew at %g", parts[0].course->start);
}

/**
 * @brief The host paints a part in the size of its place, and no part that shows nothing.
 * @param view a view that shows the state
 */
static void a_part_is_painted(const ui_view *view) {
    uint32_t pixels[40 * 20] = {0U};
    CHECK(ui_view_paint(view, WORD, 1.0F, (uint8_t *)pixels), "the word was refused");
    // "AB" in letters of two dots
    CHECK(pixels[1] >> 24U == 'A' && pixels[2] >> 24U == 'B', "%u and %u", pixels[1] >> 24U, pixels[2] >> 24U);
    CHECK(!ui_view_paint(view, 99U, 1.0F, (uint8_t *)pixels), "a part that is not there");
    CHECK(!ui_view_paint(view, KNOB, 9.0F, (uint8_t *)pixels), "a scale out of range");
}

/**
 * @brief What cannot be shown is refused, and the parts stay as they were.
 * @param view  a view that shows the state
 * @param shown a valid state
 */
static void a_refused_state_changes_nothing(ui_view *view, const state *shown) {
    int count = 0;
    state wrong = *shown;
    wrong.on = true;
    wrong.word = "CDE";
    wrong.parts = UI_ARRANGED_NOT;
    CHECK(!ui_view_update(view, &wrong, 102.0), "a state the kind refused");
    CHECK(!ui_view_update(view, NULL, 102.0) && !ui_view_update(NULL, shown, 102.0), "nothing to show");
    CHECK(!ui_view_update(view, shown, (double)NAN) && !ui_view_update(view, shown, (double)INFINITY), "no time");
    const ui_part *parts = ui_view_parts(view, &count);
    CHECK(count == PARTS && parts[1].picture == 1U, "the parts changed");
    a_part_is_painted(view);
    wrong.word = shown->word;
    wrong.parts = PARTS + 1;
    CHECK(!ui_view_update(view, &wrong, 102.0), "more parts than announced");
    CHECK(ui_view_parts(view, &count)[1].picture == 1U && count == PARTS, "the parts changed");
}

/**
 * @brief The front part takes a press and keeps it.
 * @param view a view that shows the state
 */
static void a_press_becomes_an_action(ui_view *view) {
    CHECK(ui_view_part_at(view, 30.0F, 10.0F, AT_REST) == SWITCH, "part %u", ui_view_part_at(view, 30.0F, 10.0F, AT_REST));
    CHECK(ui_view_part_at(view, 2.0F, 2.0F, AT_REST) == KNOB, "a text took the press from the knob");
    CHECK(ui_view_part_at(view, 40.0F, 10.0F, AT_REST) == UI_PART_NONE, "the right edge belongs to the part");
    CHECK(at(view, UI_PRESS_MOVED, 5.0F).name == UI_ACTION_NONE, "moved without being pressed");
    (void)at(view, UI_PRESS_DOWN, 5.0F);
    const ui_action slid = at(view, UI_PRESS_MOVED, 30.0F);
    CHECK(slid.name == SLIDE && slid.value == 0.75F, "action %u with %g", slid.name, (double)slid.value);
    (void)at(view, UI_PRESS_CANCELED, 30.0F);
    CHECK(at(view, UI_PRESS_MOVED, 30.0F).name == UI_ACTION_NONE, "a canceled press went on");
    (void)at(view, UI_PRESS_DOWN, 30.0F);
    CHECK(at(view, UI_PRESS_UP, 30.0F).name == TURN_ON, "the switch did not turn");
}

/**
 * @brief Aids and keys name the part they operate, and a locked one takes nothing.
 * @param view  a view that shows the state
 * @param shown a valid state
 */
static void a_key_names_its_part(ui_view *view, const state *shown) {
    CHECK(ui_view_press(view, &(ui_press){.step = UI_PRESS_CHOSEN, .part = SWITCH}).name == TURN_ON,
          "a key did not turn the switch");
    state locked = *shown;
    locked.locked = true;
    CHECK(ui_view_update(view, &locked, 103.0), "a locked switch was refused");
    CHECK(ui_view_press(view, &(ui_press){.step = UI_PRESS_CHOSEN, .part = SWITCH}).name == UI_ACTION_NONE,
          "a locked switch turned");
    CHECK(ui_view_part_at(view, 30.0F, 10.0F, AT_REST) == UI_PART_NONE, "a press went through a locked switch");
}

/**
 * @brief A key operates a switch that lets every finger through, and no text.
 * @param view  a view
 * @param shown a valid state
 */
static void a_key_needs_no_touch(ui_view *view, const state *shown) {
    state passing = *shown;
    passing.passes = true;
    CHECK(ui_view_update(view, &passing, 103.0), "a switch behind glass was refused");
    CHECK(ui_view_part_at(view, 30.0F, 10.0F, AT_REST) == KNOB, "a finger did not get through");
    CHECK(ui_view_press(view, &(ui_press){.step = UI_PRESS_CHOSEN, .part = SWITCH}).name == TURN_ON, "a key did not turn it");
    const int before = seen.presses;
    (void)ui_view_press(view, &(ui_press){.step = UI_PRESS_CHOSEN, .part = WORD});
    CHECK(seen.presses == before, "a key operated a text");
}

/**
 * @brief A slider hears of every step a key can ask for.
 * @param view  a view
 * @param shown a valid state
 */
static void a_key_changes_a_value(ui_view *view, const state *shown) {
    const ui_press_step steps[] = {UI_PRESS_RAISED,      UI_PRESS_LOWERED, UI_PRESS_RAISED_FAR,
                                   UI_PRESS_LOWERED_FAR, UI_PRESS_MOST,    UI_PRESS_LEAST};
    CHECK(ui_view_update(view, shown, 103.0), "a valid state was refused");
    for (int index = 0; index < UI_COUNT(steps); index++) {
        (void)ui_view_press(view, &(ui_press){.step = steps[index], .part = KNOB});
        CHECK(seen.press.step == steps[index] && seen.pressed == KNOB, "step %d arrived as %d", (int)steps[index],
              (int)seen.press.step);
    }
}

/** @brief Where somebody presses while the knob is on a course, and whether it is there. */
typedef struct {
    float x;        /**< @brief The point. */
    float y;        /**< @brief The same downwards. */
    double elapsed; /**< @brief Seconds since the start of the course. */
    bool found;     /**< @brief True when the knob is at the point. */
} place_on_course;

/**
 * @brief Presses at places while the knob is on a course. It is 40 by 20 points large.
 * @param view   a view
 * @param course the course
 * @param places where and when
 * @param count  number of places
 */
static void press_on_course(ui_view *view, ui_course course, const place_on_course *places, int count) {
    const state moving = {.word = "AB", .parts = 1, .course = course};
    CHECK(ui_view_update(view, &moving, course.start), "a valid state was refused");
    for (int index = 0; index < count; index++) {
        const place_on_course place = places[index];
        const uint32_t part = ui_view_part_at(view, place.x, place.y, course.start + place.elapsed);
        CHECK(part == (place.found ? KNOB : UI_PART_NONE), "part %u at %g, %g after %g seconds", part, (double)place.x,
              (double)place.y, place.elapsed);
    }
}

/**
 * @brief A press finds a part where its course has brought it, and not where it rests.
 * @param view a view
 */
static void a_press_finds_a_moving_part(ui_view *view) {
    ui_course course = {TO_THE_RIGHT, UI_COUNT(TO_THE_RIGHT), 200.0, false};
    const place_on_course once[] = {{5.0F, 10.0F, -1.0, true},
                                    {5.0F, 10.0F, 0.25, false},
                                    {54.0F, 10.0F, 0.25, true},
                                    {56.0F, 10.0F, 0.25, false},
                                    {69.0F, 10.0F, 9.0, true}};
    press_on_course(view, course, once, UI_COUNT(once));
    course.repeats = true;
    const place_on_course again[] = {{54.0F, 10.0F, 5.25, true}, {69.0F, 10.0F, 5.25, false}};
    press_on_course(view, course, again, UI_COUNT(again));
}

/**
 * @brief A press finds a part that its course turns, resizes or fades.
 * @param view a view
 */
static void a_press_finds_a_turned_part(ui_view *view) {
    // Upright it reaches from 10 to 30 across and from -10 to 30 downwards, half as wide only to 20
    const ui_moment turned[] = {{0.0, 0.0F, 0.0F, 1.0F, 1.0F, 90.0F, 1.0F}, {1.0, 0.0F, 0.0F, 0.5F, 1.0F, 90.0F, 1.0F}};
    const place_on_course upright[] = {
        {20.0F, 28.0F, 0.0, true}, {5.0F, 10.0F, 0.0, false}, {20.0F, 28.0F, 1.0, false}, {12.0F, 18.0F, 1.0, true}};
    press_on_course(view, (ui_course){turned, UI_COUNT(turned), 200.0, false}, upright, UI_COUNT(upright));
    // Turned clockwise by 45 degrees, its right end points downwards. At the end nobody sees it any more
    const ui_moment slanted[] = {{0.0, 0.0F, 0.0F, 1.0F, 1.0F, 45.0F, 1.0F}, {1.0, 0.0F, 0.0F, 1.0F, 1.0F, 45.0F, 0.0F}};
    const place_on_course downwards[] = {
        {32.0F, 22.0F, 0.0, true}, {37.0F, 27.0F, 0.0, false}, {32.0F, -2.0F, 0.0, false}, {20.0F, 10.0F, 1.0, false}};
    press_on_course(view, (ui_course){slanted, UI_COUNT(slanted), 200.0, false}, downwards, UI_COUNT(downwards));
}

/**
 * @brief A part that is gone keeps no press.
 * @param view  the view
 * @param shown a valid state
 */
static void a_part_that_goes_loses_its_press(ui_view *view, const state *shown) {
    state fewer = *shown;
    fewer.parts = 1;
    CHECK(ui_view_update(view, shown, 104.0), "a valid state was refused");
    (void)at(view, UI_PRESS_DOWN, 30.0F);
    CHECK(ui_view_update(view, &fewer, 105.0) && ui_view_update(view, shown, 106.0), "a valid state was refused");
    CHECK(at(view, UI_PRESS_UP, 30.0F).name == UI_ACTION_NONE, "the switch turned although it was gone");
}

/**
 * @brief A part that is disabled while it is pressed loses its press, and its kind hears of it.
 * @param view  the view
 * @param shown a valid state
 */
static void a_disabled_part_loses_its_press(ui_view *view, const state *shown) {
    CHECK(ui_view_update(view, shown, 300.0), "a valid state was refused");
    (void)at(view, UI_PRESS_DOWN, 30.0F);
    state locked = *shown;
    locked.locked = true;
    CHECK(ui_view_update(view, &locked, 301.0), "a locked switch was refused");
    CHECK(seen.press.step == UI_PRESS_CANCELED && seen.pressed == SWITCH, "step %d for part %u", seen.press.step, seen.pressed);
    CHECK(seen.press.x == 30.0F && seen.press.time == 301.0, "at %g, %g", (double)seen.press.x, seen.press.time);
    CHECK(ui_view_next(view) == 301.0, "the view is not asked again before %g", ui_view_next(view));
    CHECK(ui_view_update(view, &locked, 301.0) && ui_view_next(view) == 361.0, "the view is asked forever");
}

/**
 * @brief A second finger ends the press of the first one, and a pointer that left is over no part.
 * @param view a view that shows the state
 */
static void a_view_follows_one_pointer(ui_view *view) {
    (void)at(view, UI_PRESS_DOWN, 5.0F);
    const int before = seen.presses;
    (void)at(view, UI_PRESS_DOWN, 6.0F);
    CHECK(seen.presses == before + 2 && seen.press.x == 6.0F, "%d presses", seen.presses - before);
    (void)at(view, UI_PRESS_UP, 6.0F);
    (void)at(view, UI_PRESS_OVER, 5.0F);
    CHECK(seen.pressed == KNOB, "the pointer is over part %u", seen.pressed);
    (void)at(view, UI_PRESS_AWAY, 5.0F);
    CHECK(seen.press.step == UI_PRESS_AWAY && seen.pressed == UI_PART_NONE, "the pointer stayed over part %u", seen.pressed);
    (void)at(view, UI_PRESS_DOWN, 5.0F);
    (void)at(view, UI_PRESS_AWAY, 5.0F);
    CHECK(seen.pressed == UI_PART_NONE, "the pointer left with part %u", seen.pressed);
    (void)at(view, UI_PRESS_CANCELED, 5.0F);
}

/**
 * @brief A wheel means the part it turns over, whether another one is pressed or not, and nothing beside all parts.
 * @param view a view that shows the state
 */
static void a_wheel_turns_over_a_part(ui_view *view) {
    (void)at(view, UI_PRESS_DOWN, 30.0F);
    (void)at(view, UI_PRESS_ROLLED, 5.0F);
    CHECK(seen.press.step == UI_PRESS_ROLLED && seen.pressed == KNOB, "it turned over part %u", seen.pressed);
    CHECK(seen.press.turn == 2.0F, "it turned by %g", (double)seen.press.turn);
    CHECK(at(view, UI_PRESS_UP, 30.0F).name == TURN_ON, "the pressed part lost its press");
    const int before = seen.presses;
    (void)at(view, UI_PRESS_NOTCHED, 50.0F);
    CHECK(seen.presses == before, "it turned over nothing");
}

/** @brief Every function answers without a view. */
static void no_view_is_no_mistake(void) {
    int count = -1;
    uint32_t pixel = 0U;
    CHECK(ui_view_parts(NULL, &count) == NULL && count == 0, "%d parts", count);
    CHECK(isinf(ui_view_next(NULL)) && !ui_view_paint(NULL, KNOB, 1.0F, (uint8_t *)&pixel), "something changes");
    CHECK(ui_view_part_at(NULL, 0.0F, 0.0F, AT_REST) == UI_PART_NONE, "a part without a view");
    CHECK(ui_view_press(NULL, &(ui_press){.step = UI_PRESS_DOWN}).name == UI_ACTION_NONE, "an action without a view");
}

/** @brief Letters need a host that draws them, and one that keeps its word. */
static void letters_come_from_the_host(void) {
    ui_dots dots = {0};
    int calls = 0;
    const ui_letters_line line = {"AB", 2U, UI_LETTERS_TEXT, 3.0F, 3, 2};
    const ui_letters good = {draw_letters, &calls, NULL};
    const ui_letters none = {NULL, NULL, NULL};
    const ui_letters wrong = {draw_wrongly, NULL, NULL};
    CHECK(ui_dots_open(&dots, &good, &line) && dots.columns == 4 && dots.rows == 3, "%d by %d", dots.columns, dots.rows);
    CHECK(calls == 2, "%d calls", calls);
    ui_dots_close(&dots);
    CHECK(dots.coverage == NULL && dots.columns == 0, "a released grid is not empty");
    CHECK(!ui_dots_open(&dots, &none, &line), "nobody draws");
    CHECK(!ui_dots_open(&dots, &wrong, &line) && dots.coverage == NULL, "another width");
}

/** @brief A line without text, too wide or beside its grid is not drawn. */
static void an_impossible_line_is_refused(void) {
    ui_dots dots = {0};
    int calls = 0;
    const ui_letters good = {draw_letters, &calls, NULL};
    const ui_letters_line line = {"AB", 2U, UI_LETTERS_TEXT, 3.0F, 3, 2};
    ui_letters_line bad = line;
    bad.length = 0U;
    CHECK(!ui_dots_open(&dots, &good, &bad), "nothing to draw");
    bad.length = (size_t)UI_DOTS_WIDEST;
    CHECK(!ui_dots_open(&dots, &good, &bad), "wider than allowed");
    bad = line;
    bad.size = 0.0F;
    CHECK(!ui_dots_open(&dots, &good, &bad), "letters without a size");
    bad.size = NAN;
    CHECK(!ui_dots_open(&dots, &good, &bad), "letters with an impossible size");
    bad = line;
    bad.baseline = line.rows + 1;
    CHECK(!ui_dots_open(&dots, &good, &bad), "a line below its grid");
    bad.baseline = 0;
    CHECK(!ui_dots_open(&dots, &good, &bad), "a line above its grid");
}

/** @brief Size of the pictures that are compared, in pixels. */
enum { CHANGE_COLUMNS = 5, CHANGE_ROWS = 4, CHANGE_PIXELS = CHANGE_COLUMNS * CHANGE_ROWS };
/** @brief A pixel with the least color. */
#define LEAST_COLOR 1U
/** @brief A pixel with the least opacity and no color. */
#define LEAST_OPACITY (1U << 24U)

/**
 * @brief Looks for what differs between two pictures.
 * @param before  the older picture, or NULL
 * @param after   the newer one, or NULL
 * @param columns width of both in pixels
 * @param rows    height of both in pixels
 * @param wanted  the area to find
 */
static void find_change(const uint32_t *before, const uint32_t *after, int columns, int rows, ui_pixel_area wanted) {
    const ui_pixel_area found = ui_pixels_changed((const uint8_t *)before, (const uint8_t *)after, columns, rows);
    CHECK(found.x == wanted.x && found.y == wanted.y && found.w == wanted.w && found.h == wanted.h,
          "%d, %d with %d by %d in a picture of %d by %d", found.x, found.y, found.w, found.h, columns, rows);
}

/** @brief Only the pixels between the outermost ones that differ count as changed, wherever they lie. */
static void what_changed_is_found(void) {
    const ui_pixel_area nothing = {0, 0, 0, 0};
    const ui_pixel_area whole = {0, 0, CHANGE_COLUMNS, CHANGE_ROWS};
    const uint32_t before[CHANGE_PIXELS] = {0U};
    uint32_t after[CHANGE_PIXELS] = {0U};
    find_change(before, after, CHANGE_COLUMNS, CHANGE_ROWS, nothing);
    find_change(NULL, after, CHANGE_COLUMNS, CHANGE_ROWS, whole);
    find_change(before, NULL, CHANGE_COLUMNS, CHANGE_ROWS, nothing);
    after[1 * CHANGE_COLUMNS + 2] = LEAST_COLOR;
    find_change(before, after, CHANGE_COLUMNS, CHANGE_ROWS, (ui_pixel_area){2, 1, 1, 1});
    // A later row reaches farther to both sides, and the last one less far
    after[2 * CHANGE_COLUMNS + 1] = LEAST_COLOR;
    after[2 * CHANGE_COLUMNS + 4] = LEAST_COLOR;
    after[3 * CHANGE_COLUMNS + 3] = LEAST_COLOR;
    find_change(before, after, CHANGE_COLUMNS, CHANGE_ROWS, (ui_pixel_area){1, 1, 4, 3});
    after[0] = LEAST_COLOR;
    find_change(before, after, CHANGE_COLUMNS, CHANGE_ROWS, whole);
}

/** @brief The last pixel counts like every other one, its opacity like its color, and a picture may be a single pixel or none. */
static void a_change_is_found_at_the_limits(void) {
    const ui_pixel_area nothing = {0, 0, 0, 0};
    const ui_pixel_area last = {CHANGE_COLUMNS - 1, CHANGE_ROWS - 1, 1, 1};
    const uint32_t before[CHANGE_PIXELS] = {0U};
    uint32_t after[CHANGE_PIXELS] = {0U};
    after[CHANGE_PIXELS - 1] = LEAST_COLOR;
    find_change(before, after, CHANGE_COLUMNS, CHANGE_ROWS, last);
    after[CHANGE_PIXELS - 1] = LEAST_OPACITY;
    find_change(before, after, CHANGE_COLUMNS, CHANGE_ROWS, last);
    find_change(before, after, 1, 1, nothing);
    after[0] = LEAST_COLOR;
    find_change(before, after, 1, 1, (ui_pixel_area){0, 0, 1, 1});
    find_change(before, after, 0, CHANGE_ROWS, nothing);
    find_change(before, after, CHANGE_COLUMNS, 0, nothing);
}

void test_view(void) {
    what_changed_is_found();
    a_change_is_found_at_the_limits();
    int calls = 0;
    const ui_letters letters = {draw_letters, &calls, NULL};
    const state shown = {.word = "AB", .parts = PARTS};
    ui_view *view = ui_view_open(&KIND, &letters);
    CHECK(view != NULL && ui_view_open(NULL, NULL) == NULL, "a view needs a kind and nothing else");
    a_state_becomes_parts(view, &shown);
    a_refused_state_changes_nothing(view, &shown);
    a_part_is_painted(view);
    a_press_becomes_an_action(view);
    a_key_names_its_part(view, &shown);
    a_key_needs_no_touch(view, &shown);
    a_key_changes_a_value(view, &shown);
    a_part_that_goes_loses_its_press(view, &shown);
    a_disabled_part_loses_its_press(view, &shown);
    a_view_follows_one_pointer(view);
    CHECK(ui_view_update(view, &shown, 302.0), "a valid state was refused");
    a_wheel_turns_over_a_part(view);
    a_press_finds_a_moving_part(view);
    a_press_finds_a_turned_part(view);
    no_view_is_no_mistake();
    // A second view remembers its own
    ui_view *other = ui_view_open(&KIND, NULL);
    int count = 0;
    uint32_t pixels[4 * 4] = {0U};
    CHECK(ui_view_update(other, &shown, 500.0) && ui_view_parts(other, &count)[0].course->start == 500.0,
          "two views share their memory");
    CHECK(!ui_view_paint(other, WORD, 1.0F, (uint8_t *)pixels), "a part without a picture was painted");
    ui_view_close(other);
    ui_view_close(view);
    ui_view_close(NULL);
    CHECK(released == 2, "%d memories released", released);
    letters_come_from_the_host();
    an_impossible_line_is_refused();
}
