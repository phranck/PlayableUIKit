/**
 * @file readout.c
 * @brief The words, chapter, times and seek bar on the upper display.
 */
#include "digits.h"
#include "readings.h"
#include <assemblies/readout.h>
#include <kit/members.h>
#include <kit/text.h>
#include <stdlib.h>
#include <string.h>

/** @brief Columns the listener count stands to the left of its word. */
#define LISTENER_COLUMNS 61
/** @brief Free columns between the count and its word on a sample page. */
#define LISTENER_GAP 6
/** @brief Rows from the top of a number to that of the small word after it. */
#define WORD_DROP 7
/** @brief Ten digits each for the chapter number and count, the slash and the blank. */
#define CHAPTER_PREFIX 22U
/** @brief A screen with all its running texts, and the seek bar with its area and ring. */
#define MOST_PARTS (DISPLAY_SCREEN_ANALYZER_LATTICE + SEEK_PARTS)

/** @brief The texts keep their indices while the player changes between episode and broadcast. */
enum {
    KIND,    /**< @brief What is on. */
    STATE,   /**< @brief The state of the sound. */
    NAME,    /**< @brief The podcast. */
    TITLE,   /**< @brief The episode or broadcast. */
    CHAPTER, /**< @brief The chapter with its number. */
    ELAPSED, /**< @brief Time heard. */
    REST,    /**< @brief Time left or listeners. */
    WORD,    /**< @brief Listener word. */
    TEXTS    /**< @brief How many lines. */
};

/** @brief The assembled chapter line. The title is part of the same allocation. */
typedef struct {
    char *line;        /**< @brief Number, count and title, or NULL before the first chapter. */
    const char *title; /**< @brief Where the title begins in the line. */
    int number;        /**< @brief Chapter number from one. */
    int count;         /**< @brief How many chapters there were. */
} chapter_line;

/** @brief The members and the current chapter line. */
typedef struct {
    ui_members members;   /**< @brief The members, first for painting. */
    chapter_line chapter; /**< @brief Last line made for the screen. */
} remembered;

/**
 * @brief Keeps a chapter line until a number or the title changes.
 * @param chapter the previous line
 * @param timeline episode with at least one chapter
 * @param number the chapter to show, from one
 * @return the line, valid until the next change, or NULL if memory runs out
 */
static const char *chapter_text(chapter_line *chapter, const assembly_timeline *timeline, int number) {
    const char *const title = timeline->chapters[number - 1].title;
    if (title == NULL) {
        return "";
    }
    if (chapter->number == number && chapter->count == timeline->count && ui_text_same(chapter->title, title)) {
        return chapter->line;
    }
    const size_t bytes = strlen(title) + 1U;
    char *const line = bytes <= SIZE_MAX - CHAPTER_PREFIX ? malloc(CHAPTER_PREFIX + bytes) : NULL;
    if (line == NULL) {
        return NULL;
    }
    char *next = assembly_digits(line, (uint64_t)number, 1);
    *next++ = '/';
    next = assembly_digits(next, (uint64_t)timeline->count, 1);
    *next++ = ' ';
    memcpy(next, title, bytes);
    free(chapter->line);
    *chapter = (chapter_line){line, next, number, timeline->count};
    return line;
}

/**
 * @brief The number on the right, with a minus for the time left in an episode.
 * @param state what is playing
 * @param out receives the text in #ASSEMBLY_CLOCK_BYTES plus one byte for the minus, initially zero
 */
static void right_number(const assembly_readout *state, char *out) {
    if (state->broadcast) {
        if (state->listeners > 0U) {
            (void)assembly_digits(out, state->listeners, 1);
        }
        return;
    }
    const assembly_seeking *const seek = &state->seeking;
    if (seek->span.length > 0.0) {
        const double heard = seek->edge_to_edge ? floor(seek->position) : seek->position;
        const assembly_clock rest = assembly_clock_text(seek->span.start + seek->span.length - heard);
        out[0] = '-';
        memcpy(out + 1, rest.text, sizeof rest.text);
    }
}

/**
 * @brief Adds the screen with a place of its own for each text.
 * @param gathering arrangement or trial
 * @param state the new state
 * @param chapter line for the chapter or an empty string
 */
static void add_screen(ui_gathering *gathering, const assembly_readout *state, const char *chapter) {
    const assembly_arrangement *const places = state->seeking.places;
    const bool sample = state->seeking.edge_to_edge;
    const assembly_lines rows = sample ? assembly_sample_lines(places->lines.count) : places->lines;
    const assembly_display upper = places->upper;
    const bool live = state->broadcast;
    const int end = places->columns - INSET;
    const int rest = places->rest_column;
    const int side = places->state_column;
    const int time = live ? rows.live_time : rows.time;
    const display_tone quiet = state->strong ? DISPLAY_NORMAL : DISPLAY_DIM;
    assembly_clock elapsed = {0};
    char number[ASSEMBLY_CLOCK_BYTES + 1] = {0};
    if (gathering->members != NULL) {
        elapsed = assembly_clock_text(state->seeking.position);
        right_number(state, number);
    }
    display_text texts[TEXTS];
    texts[KIND] = assembly_line(state->kind, INSET, rows.kind, side - 2 - INSET, DISPLAY_SMALL, quiet, true);
    texts[STATE] = assembly_line(state->state, side, rows.kind, end - side, DISPLAY_SMALL, DISPLAY_NORMAL, true);
    texts[STATE].line.alignment = DISPLAY_RIGHT;
    texts[NAME] = assembly_line(state->name, INSET, live ? rows.live_name : rows.name, end - INSET, DISPLAY_NAME, DISPLAY_BRIGHT,
                                state->still);
    texts[TITLE] = assembly_line(state->title, INSET, live ? rows.live_title : rows.title, end - INSET, DISPLAY_SMALL,
                                 DISPLAY_NORMAL, state->still);
    texts[CHAPTER] = assembly_line(chapter, INSET, rows.chapter, end - INSET, DISPLAY_SMALL, quiet, state->still);
    texts[ELAPSED] = assembly_line(elapsed.text, INSET, time, rest - 1 - INSET, DISPLAY_NUMBER, DISPLAY_BRIGHT, true);
    const bool listeners = live && state->listeners > 0U;
    texts[WORD] =
        assembly_line(listeners ? state->listener_word : NULL, rest, time + WORD_DROP, end - rest, DISPLAY_SMALL, quiet, true);
    texts[WORD].line.alignment = DISPLAY_RIGHT;
    int before = live ? LISTENER_COLUMNS : 0;
    if (sample && listeners && gathering->members != NULL) {
        before = display_text_columns(texts[WORD].text, texts[WORD].lettering, gathering->letters) + LISTENER_GAP;
    }
    texts[REST] = assembly_line(number, rest - before, time, end - rest, DISPLAY_NUMBER, DISPLAY_NORMAL, true);
    texts[REST].line.alignment = DISPLAY_RIGHT;
    display_screen_grid grid = assembly_grid(upper, state->seeking.phosphor, places->columns, rows.count);
    grid.screen.texts = texts;
    grid.screen.count = TEXTS;
    grid.screen.spoken = true;
    ui_members_add(gathering, ASSEMBLY_READOUT_SCREEN, display_screen_grid_kind(), &grid, 0.0F, 0.0F);
}

/**
 * @brief Adds the screen and, for an episode, its seek bar.
 * @param gathering arrangement or trial
 * @param state the new state
 * @param chapter line for the chapter or an empty string
 */
static void gather(ui_gathering *gathering, const assembly_readout *state, const char *chapter) {
    add_screen(gathering, state, chapter);
    if (!state->broadcast) {
        ui_members_add(gathering, ASSEMBLY_READOUT_SEEK, assembly_seeking_kind(), &state->seeking, 0.0F, 0.0F);
    }
}

/**
 * @brief Whether an upper display can show a state.
 * @param given the new state, an ::assembly_readout
 * @return false without places for the large plate, for invalid time or when a member refuses its state
 */
static bool fits(const void *given) {
    const assembly_readout *const state = given;
    const assembly_arrangement *const places = state->seeking.places;
    if (places == NULL || !places->large || !isfinite(state->seeking.position) || places->lines.count < 1 ||
        places->lines.count > DISPLAY_LONGEST || places->lines.time > DISPLAY_LONGEST ||
        places->lines.live_time > DISPLAY_LONGEST || places->columns <= 2 * INSET || places->columns > DISPLAY_LONGEST ||
        places->state_column <= INSET + 2 || places->state_column >= places->columns - INSET ||
        places->rest_column <= INSET + 1 || places->rest_column >= places->columns - INSET) {
        return false;
    }
    ui_gathering trial = ui_members_trial();
    gather(&trial, state, "");
    return ui_members_fit(&trial);
}

/**
 * @brief Arranges the upper display and puts the seek bar below the shade, leaving the focus ring above it.
 * @param memory what the display remembers
 * @param given new state, an ::assembly_readout
 * @param time now
 * @param letters help of the host with letters
 * @param parts receives the display and the seek bar
 * @return the parts and time of the next moving text, or #UI_ARRANGED_NOT when memory runs out
 */
static ui_arranged arrange(void *memory, const void *given, double time, const ui_letters *letters, ui_part *parts) {
    remembered *const readout = memory;
    const assembly_readout *const state = given;
    const assembly_seeking *const seek = &state->seeking;
    const int number = state->broadcast ? 0 : assembly_chapter_at(seek->timeline, seek->position);
    const char *const chapter = number > 0 ? chapter_text(&readout->chapter, seek->timeline, number) : "";
    if (chapter == NULL) {
        return (ui_arranged){UI_ARRANGED_NOT, INFINITY};
    }
    ui_gathering gathering = ui_members_begin(&readout->members, time, letters, parts, MOST_PARTS);
    gather(&gathering, state, chapter);
    const ui_arranged result = ui_members_end(&gathering);
    assembly_under_shade(parts, result.count, ASSEMBLY_READOUT_SCREEN);
    return result;
}

/**
 * @brief Passes a press to the seek bar.
 * @param memory the display
 * @param part what was pressed or NULL
 * @param press what happened
 * @return the action of the sliding area, or none
 */
static ui_action press_readout(void *memory, const ui_part *part, const ui_press *press) {
    return ui_members_press(memory, part, press).action;
}

/**
 * @brief Releases the screen, the seek bar and the chapter line.
 * @param memory the display
 */
static void close(void *memory) {
    remembered *const readout = memory;
    ui_members_close(&readout->members);
    free(readout->chapter.line);
}

const ui_kind *assembly_readout_kind(void) {
    static const ui_kind kind = {.memory = sizeof(remembered),
                                 .most_parts = MOST_PARTS,
                                 .fits = fits,
                                 .arrange = arrange,
                                 .paint = ui_members_paint,
                                 .press = press_readout,
                                 .close = close};
    return &kind;
}
