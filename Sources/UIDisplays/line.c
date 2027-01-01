/**
 * @file line.c
 * @brief A line that shows one text, and runs when the text is too long for it.
 */
#include "surface.h"
#include <math.h>
#include <stdlib.h>

/** @brief How many dots a text runs in a second. */
#define DOTS_PER_SECOND 22.0
/** @brief How long it rests at its beginning, in seconds. */
#define REST 2.5
/** @brief Empty columns before it comes again. */
#define AGAIN_GAP 30
/** @brief The widest text that runs, in columns. It stands twice in its picture, which is no wider than a display. */
#define WIDEST_RUN ((DISPLAY_LONGEST - AGAIN_GAP) / 2)
/** @brief Seconds a view waits longer than a step, because a rounded time could lie just before it. */
#define JUST_BEHIND 1.0e-6

/**
 * @brief Where a text that fits begins.
 * @param line    the line
 * @param columns width of the text
 * @return dots from the beginning of the line
 */
static int start_of(const display_line *line, int columns) {
    switch (line->alignment) {
    case DISPLAY_LEFT:
        break;
    case DISPLAY_CENTER:
        return (line->length - columns) / 2;
    case DISPLAY_RIGHT:
        return line->length - columns;
    }
    return 0;
}

/**
 * @brief Makes the picture of a line whose text is as it will be shown.
 * @param text      the text
 * @param columns   its width
 * @param line      the line
 * @param lettering how the text looks
 * @param phosphor  color of the light
 * @param letters   help of the host, or NULL
 * @param run       receives how the picture moves
 * @return the picture, or NULL
 */
static display *picture_of(const char *text, int columns, const display_line *line, display_lettering lettering,
                           display_phosphor phosphor, const ui_letters *letters, display_run *run) {
    const bool runs = columns > line->length && columns <= WIDEST_RUN && !line->still;
    const int again = columns + AGAIN_GAP;
    const int width = runs ? again + columns : columns;
    display *picture = display_open(width > 1 ? width : 1, display_face_rows(lettering.face), phosphor);
    if (picture == NULL) {
        return NULL;
    }
    display_write(picture, text, 0, 0, lettering, letters);
    *run = (display_run){start_of(line, columns), 0, -1};
    if (runs) {
        display_show(picture, (display_area){again, 0, columns, picture->rows}, picture, 0, 0);
        // Hebrew and Arabic are read from their right end, so they run the other way
        const bool back = display_text_from_the_right(text);
        *run = back ? (display_run){line->length - again - columns, again, 1} : (display_run){0, again, -1};
    }
    if (line->down && !display_turn(picture)) {
        display_close(picture);
        return NULL;
    }
    return picture;
}

display *display_open_line(const char *text, const display_line *line, display_lettering lettering, display_phosphor phosphor,
                           const ui_letters *letters, display_run *run) {
    lettering.size = 1;
    const int columns = display_text_columns(text, lettering, letters);
    if (columns <= line->length || (columns <= WIDEST_RUN && !line->still)) {
        return picture_of(text, columns, line, lettering, phosphor, letters, run);
    }
    char *const cut = display_text_shortened(text, line->length, lettering, letters);
    if (cut == NULL) {
        return NULL;
    }
    display *const picture =
        picture_of(cut, display_text_columns(cut, lettering, letters), line, lettering, phosphor, letters, run);
    free(cut);
    return picture;
}

double display_run_time(int step) { return step > 0 ? REST + (double)(step - 1) / DOTS_PER_SECOND : 0.0; }

/** @brief How far a picture that runs has got. */
typedef struct {
    double round; /**< @brief When its present round began, in seconds since the beginning. */
    int step;     /**< @brief The step it took last, 0 while it rests at its beginning. */
} progress;

/**
 * @brief How far a picture has got.
 * @param run     how it moves, with at least one step
 * @param seconds the time since it began
 * @return the round and the step
 */
static progress progress_at(display_run run, double seconds) {
    const double period = display_run_time(run.steps + 1);
    const double round = (double)(int64_t)(seconds / period) * period;
    const double since = seconds - round;
    const int step = since < REST ? 0 : 1 + (int)((since - REST) * DOTS_PER_SECOND);
    return (progress){round, step < run.steps ? step : run.steps};
}

int display_run_place(display_run run, double seconds) {
    return run.steps == 0 ? run.start : run.start + run.forward * progress_at(run, seconds).step;
}

double display_run_next(display_run run, double seconds) {
    if (run.steps == 0) {
        return INFINITY;
    }
    const progress now = progress_at(run, seconds);
    return now.round + display_run_time(now.step + 1) + JUST_BEHIND;
}
