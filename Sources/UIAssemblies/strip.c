/**
 * @file strip.c
 * @brief Two lines beside the bars of a small player. Only the lines turn when the player stands upright.
 */
#include "digits.h"
#include "places.h"
#include "readings.h"
#include <assemblies/progress.h>
#include <assemblies/strip.h>
#include <kit/members.h>
#include <string.h>

/** @brief Empty dots along the line, between parts and beside bars on a lying strip. */
#define EDGE 3
/** @brief Empty columns beside the upright bars. */
#define SIDE 2
/** @brief The usual length reserved for the name and the time. */
#define LETTERS 60
/** @brief Length reserved for the name on the shortest upright phones. */
#define SHORT_LETTERS 46
/** @brief Rows of bars left on a phone before shortening the name. */
#define SHORT_ROWS 15
/** @brief The short side of the analyzer holds six bars. */
#define BARS 6
/** @brief Columns per bar, including the gap after it. */
#define STEP 4
/** @brief Fewest bars worth showing on a lying strip. */
#define FEWEST_BARS 4
/** @brief Fewest rows of bars worth showing. */
#define LOWEST_BARS 8
/** @brief Shortest plate on a Mac with room for bars, in points. */
#define MAC_LENGTH 448.0F
/** @brief First row of the name on the low strip and empty rows around its bars. */
#define LOW_NAME 2
/** @brief First row of the second line there. */
#define LOW_TIME 11
/** @brief Columns left free at the end of the name, including the margin before it. */
#define LOW_BESIDE 34
/** @brief Columns from the end of the strip to the first bar. */
#define LOW_BARS 26
/** @brief Screen, listener sign and switch. The switch has no focus ring. */
#define MOST_PARTS (DISPLAY_SCREEN_ANALYZER_LATTICE + 2)

/** @brief Text room and the place of the analyzer, even when its bars are hidden. */
typedef struct {
    int width;         /**< @brief Dots along the name. */
    display_area bars; /**< @brief The area of the bars, empty where none fit. */
} division;

/**
 * @brief How long the name may be on a strip with bars. A phone leaves more room for the name on a long strip.
 * @param state the strip
 * @param elapsed the clock reading
 * @return the dots along a line
 */
static int name_length(const assembly_strip *state, assembly_clock elapsed) {
    const int length = state->places->strip_length;
    if (state->places->low) {
        return length - LOW_BESIDE + (state->sample ? 2 : 0);
    }
    int width = LETTERS;
    if (state->sample || state->plate.kind == ASSEMBLY_ON_MAC) {
        if (state->sample ? state->length > 0.0 : state->length > state->position) {
            elapsed = assembly_clock_text(state->length);
        }
    } else if (length < LETTERS + 3 * EDGE + SHORT_ROWS) {
        width = SHORT_LETTERS;
    } else if (length * 3 / 10 > width) {
        width = length * 3 / 10;
    }
    const int digits = display_text_columns(elapsed.text, (display_lettering){.face = DISPLAY_NUMBER}, NULL);
    return digits > width ? digits : width;
}

/**
 * @brief Leaves the lettering all the room where the analyzer does not fit.
 * @param state the strip
 * @param elapsed the clock reading
 * @return the length of the name and the area for the bars
 */
static division divide(const assembly_strip *state, assembly_clock elapsed) {
    const assembly_arrangement *const places = state->places;
    const int length = places->strip_length;
    const int depth = places->strip_depth;
    const int width = name_length(state, elapsed);
    if (places->low) {
        return (division){width, {length - LOW_BARS, LOW_NAME, STEP * BARS - 1, depth - 2 * LOW_NAME}};
    }
    const int room = length - width - 3 * EDGE;
    const int count = places->lies ? (room + 1) / STEP : BARS;
    const int rows = places->lies ? depth - 2 * EDGE : room;
    const bool short_mac =
        !state->sample && state->plate.kind == ASSEMBLY_ON_MAC && fmaxf(state->plate.width, state->plate.height) < MAC_LENGTH;
    if (short_mac || count < FEWEST_BARS || rows < LOWEST_BARS) {
        return (division){.width = length - 2 * EDGE};
    }
    const int columns = STEP * count - 1;
    const int column = places->lies ? length - EDGE - columns : SIDE;
    const int row = places->lies ? EDGE : length - EDGE - rows;
    return (division){width, {column, row, columns, rows}};
}

/**
 * @brief Writes the time after the word for a broadcast. A second blank separates them where there is room.
 * @param state the strip with its nonempty word
 * @param elapsed its time on air
 * @param width dots along the line
 * @param letters help with the word
 * @param out receives both with room for two blanks and a closing zero
 */
static void on_air(const assembly_strip *state, assembly_clock elapsed, int width, const ui_letters *letters, char *out) {
    const size_t size = strlen(state->live);
    memcpy(out, state->live, size);
    out[size] = ' ';
    if (!state->sample) {
        out[size + 1U] = ' ';
        memcpy(out + size + 2U, elapsed.text, sizeof elapsed.text);
        if (display_text_columns(out, (display_lettering){.face = DISPLAY_SMALL}, letters) <= width) {
            return;
        }
    }
    memcpy(out + size + 1U, elapsed.text, sizeof elapsed.text);
}

/**
 * @brief Whether the listener count takes the place of the time.
 * @param state the strip
 * @return true only on the low strip during a broadcast
 */
static bool shows_count(const assembly_strip *state) {
    return state->places->low && state->broadcast && state->state == NULL && state->counts_listeners &&
           (state->listeners > 0U || state->sample);
}

/**
 * @brief Places two lines of small letters above the tabs.
 * @param state the strip
 * @param elapsed its clock reading
 * @param width room for the name
 * @param gathering arrangement or trial. Only an arrangement needs the actual words
 * @param out temporary room for a word, two blanks and a clock reading
 * @param texts receives the two lines, borrowing their text from the state and out
 */
static void low_lines(const assembly_strip *state, const assembly_clock *elapsed, int width, const ui_gathering *gathering,
                      char *out, display_text *texts) {
    const bool word = state->state != NULL;
    const char *second = word ? state->state : elapsed->text;
    int column = EDGE;
    if (shows_count(state)) {
        column += DISPLAY_HEADPHONES_COLUMNS + (state->sample ? 3 : 4);
        if (gathering->members != NULL) {
            *assembly_digits(out, state->listeners, 1) = '\0';
            second = out;
        }
    } else if (gathering->members != NULL && !word && state->broadcast && state->live != NULL && state->live[0] != '\0') {
        on_air(state, *elapsed, width, gathering->letters, out);
        second = out;
    }
    texts[0] = assembly_line(state->name, EDGE, LOW_NAME, width, DISPLAY_SMALL, DISPLAY_BRIGHT, state->still || state->paused);
    const int room = state->sample ? state->places->strip_length - column : width;
    texts[1] = assembly_line(second, column, LOW_TIME, room, DISPLAY_SMALL, word ? DISPLAY_BRIGHT : DISPLAY_NORMAL,
                             !word || state->still);
}

/**
 * @brief Places a name and a clock or state word on the long strip. Turned letters have their feet on the left.
 * @param state the strip
 * @param elapsed its clock reading
 * @param width room along the name
 * @param texts receives two lines with borrowed text
 */
static void long_lines(const assembly_strip *state, const assembly_clock *elapsed, int width, display_text *texts) {
    const assembly_arrangement *const places = state->places;
    const bool down = !places->lies;
    const bool word = state->state != NULL;
    const display_face face = word ? DISPLAY_SMALL : DISPLAY_NUMBER;
    const display_tone tone = state->strong || state->sample ? DISPLAY_NORMAL : DISPLAY_DIM;
    const int small = display_face_rows(DISPLAY_SMALL);
    const int across = places->strip_depth - SIDE - small;
    const int below = places->strip_depth - EDGE - display_face_rows(face) - (word ? SIDE : 0);
    const int length = word ? places->strip_length - 2 * EDGE : width;
    texts[0] = assembly_line(state->name, down ? across : EDGE, EDGE, width, DISPLAY_SMALL, tone, state->still || state->paused);
    texts[1] = assembly_line(word ? state->state : elapsed->text, down ? SIDE + (word ? 1 : -1) : EDGE, down ? EDGE : below,
                             length, face, DISPLAY_BRIGHT, !word || state->still);
    texts[0].line.down = down;
    texts[1].line.down = down;
}

/**
 * @brief Adds the screen with two lines and optional bars.
 * @param gathering arrangement or trial
 * @param state the strip
 */
static void add_screen(ui_gathering *gathering, const assembly_strip *state) {
    const assembly_arrangement *const places = state->places;
    const int length = places->strip_length;
    const int depth = places->strip_depth;
    display_screen_grid grid =
        assembly_grid(places->upper, state->phosphor, places->lies ? length : depth, places->lies ? depth : length);
    const bool need_time = !places->low || (gathering->members != NULL && !shows_count(state) && state->state == NULL);
    const assembly_clock elapsed = need_time ? assembly_clock_text(state->position) : (assembly_clock){0};
    const division room = divide(state, elapsed);
    display_text texts[2];
    char second[CONTROL_CAPTION_BYTES + 1 + ASSEMBLY_CLOCK_BYTES];
    if (places->low) {
        low_lines(state, &elapsed, room.width, gathering, second, texts);
    } else {
        long_lines(state, &elapsed, room.width, texts);
    }
    const display_analyzer analyzer = {.area = room.bars,
                                       .levels = state->levels,
                                       .from_middle = state->from_middle,
                                       .dimmed = state->dimmed,
                                       .still = state->still};
    grid.screen.analyzer = state->levels != NULL && room.bars.columns > 0 ? &analyzer : NULL;
    grid.screen.texts = texts;
    grid.screen.count = UI_COUNT(texts);
    grid.screen.spoken = true;
    ui_members_add(gathering, ASSEMBLY_STRIP_SCREEN, display_screen_grid_kind(), &grid, 0.0F, 0.0F);
}

/**
 * @brief Adds the sign and switch of a broadcast above the tabs. The switch reaches to the foot of the plate.
 * @param gathering arrangement or trial
 * @param state the strip
 */
static void gather(ui_gathering *gathering, const assembly_strip *state) {
    add_screen(gathering, state);
    const assembly_arrangement *const places = state->places;
    if (!places->low || !state->broadcast) {
        return;
    }
    const assembly_display place = places->upper;
    const float left = place.dots.x - place.glass.x;
    if (shows_count(state)) {
        const display_headphones sign = {state->phosphor, state->sample};
        ui_members_add(gathering, ASSEMBLY_STRIP_SIGN, display_headphones_kind(), &sign, left + EDGE * DISPLAY_DOT_PITCH,
                       place.dots.y - place.glass.y + LOW_TIME * DISPLAY_DOT_PITCH);
    }
    const float half = state->plate.height / 2.0F;
    const float end = left + DISPLAY_DOT_PITCH * (float)(places->strip_length - LOW_BARS);
    const control_area area = {.width = end + RECESS_WALL, .height = half};
    ui_members_add(gathering, ASSEMBLY_STRIP_COUNT, control_area_kind(), &area, -RECESS_WALL - CONTROL_RING_ROOM,
                   half - place.glass.y - CONTROL_RING_ROOM);
}

/**
 * @brief Whether the strip can show a state.
 * @param given the new state, an ::assembly_strip
 * @return false for a missing or invalid plate, an invalid time or a member that refuses its state
 */
static bool fits(const void *given) {
    const assembly_strip *const state = given;
    const assembly_arrangement *const places = state->places;
    if (places == NULL || places->large || state->plate.large || !ui_side_fits(state->plate.width, 0.0F) ||
        !ui_side_fits(state->plate.height, 0.0F) || places->strip_length <= 2 * EDGE || places->strip_length > DISPLAY_LONGEST ||
        places->strip_depth < 1 || places->strip_depth > DISPLAY_LONGEST || !isfinite(state->position) ||
        !isfinite(state->length) || (state->live != NULL && strlen(state->live) >= CONTROL_CAPTION_BYTES)) {
        return false;
    }
    ui_gathering trial = ui_members_trial();
    gather(&trial, state);
    return ui_members_fit(&trial);
}

/**
 * @brief Places the sign under the shade. On a phone the screen already speaks the count, so the switch is touch only.
 * @param memory what the strip remembers
 * @param given an ::assembly_strip
 * @param time now
 * @param letters help with letters
 * @param parts receives the screen and switch
 * @return the parts and time of the next change, or #UI_ARRANGED_NOT when memory runs out
 */
static ui_arranged arrange(void *memory, const void *given, double time, const ui_letters *letters, ui_part *parts) {
    const assembly_strip *const state = given;
    ui_gathering gathering = ui_members_begin(memory, time, letters, parts, MOST_PARTS);
    gather(&gathering, state);
    const ui_arranged result = ui_members_end(&gathering);
    if (shows_count(state)) {
        assembly_under_shade(parts, result.count, ASSEMBLY_STRIP_SCREEN);
    }
    if (result.count > 0 && !state->sample && ui_member_number(parts[result.count - 1].name) == ASSEMBLY_STRIP_COUNT) {
        parts[result.count - 1].aid.role = UI_AID_NONE;
    }
    return result;
}

/**
 * @brief Passes a press to the switch.
 * @param memory what the strip remembers
 * @param part what was pressed or NULL
 * @param press what happened
 * @return #CONTROL_AREA_PRESSED to switch the second line, or no action
 */
static ui_action press_strip(void *memory, const ui_part *part, const ui_press *press) {
    const ui_action action = ui_members_press(memory, part, press).action;
    // The touch-only switch keeps a finger until release, even if it strays outside the glass.
    if (part != NULL && part->aid.role == UI_AID_NONE && press->step == UI_PRESS_UP) {
        return (ui_action){CONTROL_AREA_PRESSED, 0.0F};
    }
    return action;
}

const ui_kind *assembly_strip_kind(void) {
    static const ui_kind kind = {.memory = sizeof(ui_members),
                                 .most_parts = MOST_PARTS,
                                 .fits = fits,
                                 .arrange = arrange,
                                 .paint = ui_members_paint,
                                 .density = ui_members_density,
                                 .press = press_strip,
                                 .close = ui_members_close};
    return &kind;
}
