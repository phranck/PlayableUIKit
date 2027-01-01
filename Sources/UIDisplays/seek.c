/**
 * @file seek.c
 * @brief The dots of the seek bar, kept apart from the words and numbers of the display.
 */
#include "panes.h"
#include "surface.h"
#include <displays/seek.h>
#include <stdlib.h>
#include <string.h>

/** @brief How much the part that lies ahead shines. */
#define AHEAD_STRENGTH 0.55

/** @brief A bar keeps its picture and a copy of the steps that have a chapter mark. */
typedef struct {
    display *dots;    /**< @brief The whole bar, or NULL before its first state. */
    int *marks;       /**< @brief The steps, or NULL until the first mark. */
    size_t capacity;  /**< @brief Bytes reserved for marks. */
    int place;        /**< @brief Where the handle stands, or -1 without one. */
    int count;        /**< @brief How many of them there are. */
    uint32_t picture; /**< @brief Picture number of the bar. */
} remembered;

/**
 * @brief Whether a state can be shown, as ui_kind::fits says.
 * @param given the state, a ::display_seek
 * @return false for an unknown light, a width out of range or impossible steps
 */
static bool fits(const void *given) {
    const display_seek *const state = given;
    if (!display_is_phosphor(state->phosphor) || state->columns < DISPLAY_SEEK_HANDLE ||
        !ui_side_fits(display_field_length(state->columns), 0.0F)) {
        return false;
    }
    if (!state->known) {
        return true;
    }
    const int last = state->columns - DISPLAY_SEEK_HANDLE;
    if (state->place < 0 || state->place > last) {
        return false;
    }
    if (state->keeps_marks) {
        return true;
    }
    if (state->count < 0 || state->count > last + 1 || (state->count > 0 && state->marks == NULL)) {
        return false;
    }
    int previous = -1;
    for (int index = 0; index < state->count; index++) {
        const int step = state->marks[index];
        if (step <= previous || step > last) {
            return false;
        }
        previous = step;
    }
    return true;
}

/**
 * @brief Draws the track, the marks and the handle in that order.
 * @param bar the bar with its new steps
 */
static void draw(const remembered *bar) {
    display *const dots = bar->dots;
    display_clear(dots);
    display_light(dots, (display_area){0, 2, dots->columns, 2}, DISPLAY_DIM, AHEAD_STRENGTH);
    if (bar->place < 0) {
        return;
    }
    const uint32_t heard = display_pixel(dots->phosphor, DISPLAY_NORMAL, 1.0);
    for (int index = 0; index < bar->count; index++) {
        dots->dots[bar->marks[index] + DISPLAY_SEEK_HANDLE / 2] = heard;
    }
    display_fill(dots, (display_area){0, 2, bar->place, 2}, heard);
    display_light(dots, (display_area){bar->place - 1, 0, DISPLAY_SEEK_HANDLE + 2, DISPLAY_SEEK_ROWS}, DISPLAY_GHOST, 1.0);
    display_light(dots, (display_area){bar->place, 0, DISPLAY_SEEK_HANDLE, DISPLAY_SEEK_ROWS}, DISPLAY_PEAK, 1.0);
}

/**
 * @brief Reuses the dots while the width stays the same and redraws only when a step or the light changes.
 * @param bar   the bar
 * @param state what it should show
 * @return false if memory runs out. The last picture then stays
 */
static bool update(remembered *bar, const display_seek *state) {
    const int place = state->known ? state->place : -1;
    const bool resized = bar->dots == NULL || bar->dots->columns != state->columns;
    int count = state->known ? state->count : 0;
    if (state->keeps_marks) {
        count = state->known && !resized ? bar->count : 0;
    }
    const size_t bytes = (size_t)count * sizeof *bar->marks;
    const bool marked = count != bar->count || (!state->keeps_marks && count > 0 && memcmp(bar->marks, state->marks, bytes) != 0);
    if (!resized && !marked && place == bar->place && bar->dots->phosphor == state->phosphor) {
        return true;
    }
    if (bytes > bar->capacity) {
        int *const marks = realloc(bar->marks, bytes);
        if (marks == NULL) {
            return false;
        }
        bar->marks = marks;
        bar->capacity = bytes;
    }
    if (resized) {
        display *const dots = display_open(state->columns, DISPLAY_SEEK_ROWS, state->phosphor);
        if (dots == NULL) {
            return false;
        }
        display_close(bar->dots);
        bar->dots = dots;
    }
    if (marked && count > 0) {
        memcpy(bar->marks, state->marks, bytes);
    }
    bar->dots->phosphor = state->phosphor;
    bar->place = place;
    bar->count = count;
    draw(bar);
    bar->picture = ui_picture_number(bar->picture, true);
    return true;
}

/**
 * @brief Arranges a seek bar, as ui_kind::arrange says.
 * @param memory  the bar
 * @param given   its new state, a ::display_seek
 * @param time    not needed because the handle moves in whole steps
 * @param letters not needed because the bar has no text
 * @param parts   receives the dots
 * @return the single part, or #UI_ARRANGED_NOT when memory runs out
 */
static ui_arranged arrange(void *memory, const void *given, double time, const ui_letters *letters, ui_part *parts) {
    (void)time;
    (void)letters;
    remembered *const bar = memory;
    if (!update(bar, given)) {
        return (ui_arranged){UI_ARRANGED_NOT, INFINITY};
    }
    const ui_rect place = {0.0F, 0.0F, display_field_length(bar->dots->columns), display_field_length(DISPLAY_SEEK_ROWS)};
    parts[0] = (ui_part){.name = DISPLAY_SEEK_BAR, .picture = bar->picture, .place = place};
    return (ui_arranged){1, INFINITY};
}

/**
 * @brief Paints the dots and the gaps between them.
 * @param memory the bar
 * @param part   its only part
 * @param target the clear picture
 */
static void paint(const void *memory, const ui_part *part, ui_target *target) {
    (void)part;
    const remembered *const bar = memory;
    display_pane_draw_dots(target, bar->dots, (display_area){0, 0, bar->dots->columns, DISPLAY_SEEK_ROWS});
}

/**
 * @brief Releases the dots and chapter marks.
 * @param memory the bar
 */
static void close(void *memory) {
    remembered *const bar = memory;
    display_close(bar->dots);
    free(bar->marks);
}

const ui_kind *display_seek_kind(void) {
    static const ui_kind kind = {
        .memory = sizeof(remembered), .most_parts = 1, .fits = fits, .arrange = arrange, .paint = paint, .close = close};
    return &kind;
}
