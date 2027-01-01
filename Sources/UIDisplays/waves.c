/**
 * @file waves.c
 * @brief The analyzer as an oscilloscope.
 */
#include "styles.h"
#include "surface.h"
#include <kit/exact.h>
#include <math.h>
#include <string.h>

/** @brief How much larger the wave is drawn. Loud parts are pressed together before they reach the edge. */
#define GAIN 2.2
/** @brief The strength of the dotted line in the middle. */
#define CENTER_STRENGTH 0.45
/** @brief Columns from one of its dots to the next. */
#define CENTER_STEP 4
/** @brief The strength of a wave that has just passed. From there on it fades to nothing. */
#define GLOW_STRENGTH 0.42
/** @brief Seconds until it has. */
#define GLOW_TIME 0.2

/** @brief Where the line of a wave lies. */
typedef struct {
    int left;    /**< @brief Its first column. */
    int columns; /**< @brief Its width. */
    int middle;  /**< @brief The row of silence. */
    int half;    /**< @brief The most rows it goes up or down from there. */
} field;

/**
 * @brief Presses a value together, so that loud parts stay within the display. It is the hyperbolic tangent.
 * @param value any number
 * @return -1 to 1
 */
static double pressed(double value) {
    const double decay = ui_exact_decay(-2.0 * fabs(value));
    return copysign((1.0 - decay) / (1.0 + decay), value);
}

/**
 * @brief The row of a wave in a column. The sample farthest from the middle stands for all of its column, so no peak is lost.
 * @param samples #DISPLAY_SHOWN_SAMPLES samples
 * @param within  where the line lies
 * @param column  the column, counted from the first one of the line
 * @return the row
 */
static int row_at(const float *samples, const field *within, int column) {
    const int first = (int)((int64_t)column * DISPLAY_SHOWN_SAMPLES / within->columns);
    const int next = (int)(((int64_t)column + 1) * DISPLAY_SHOWN_SAMPLES / within->columns);
    float farthest = samples[first];
    for (int index = first + 1; index < next; index++) {
        if (fabsf(samples[index]) > fabsf(farthest)) {
            farthest = samples[index];
        }
    }
    return within->middle - display_whole(pressed(GAIN * (double)farthest) * (double)within->half);
}

/**
 * @brief Draws a wave. Each column has the dot of its row and the dots up to that of the column before, so they make one line.
 * @param shown    the display
 * @param within   where the line lies
 * @param samples  #DISPLAY_SHOWN_SAMPLES samples
 * @param strength its strength, 0 to 1
 */
static void draw_wave(display *shown, const field *within, const float *samples, double strength) {
    const uint32_t pixel = display_pixel(shown->phosphor, DISPLAY_BRIGHT, strength);
    int before = row_at(samples, within, 0);
    for (int column = 0; column < within->columns; column++) {
        const int row = row_at(samples, within, column);
        int from = row;
        if (before < row) {
            from = before + 1;
        } else if (before > row) {
            from = before - 1;
        }
        const int top = from < row ? from : row;
        const int bottom = from < row ? row : from;
        display_fill(shown, (display_area){within->left + column, top, 1, bottom - top + 1}, pixel);
        before = row;
    }
}

void display_draw_waves(display *shown, int inset, const display_history *history) {
    const int half = (shown->rows - 2 * inset - 1) / 2;
    const field within = {.left = inset, .columns = shown->columns - 2 * inset, .middle = inset + half, .half = half};
    if (within.columns < 1 || shown->rows - 2 * inset < 1) {
        return;
    }
    for (int column = 0; column < within.columns; column += CENTER_STEP) {
        display_light(shown, (display_area){within.left + column, within.middle, 1, 1}, DISPLAY_DIM, CENTER_STRENGTH);
    }
    float present[DISPLAY_SHOWN_SAMPLES] = {0.0F};
    if (history != NULL) {
        for (int index = 0; index < history->wave_count; index++) {
            // The oldest first, so that the younger ones lie over it
            const int place = (history->next_wave + DISPLAY_MOST_WAVES - history->wave_count + index) % DISPLAY_MOST_WAVES;
            const double age = (history->time - history->waves[place].time) / GLOW_TIME;
            if (age > 0.0 && age < 1.0) {
                draw_wave(shown, &within, history->waves[place].samples, GLOW_STRENGTH * (1.0 - age));
            }
        }
        display_wave_samples(history, present);
    }
    draw_wave(shown, &within, present, 1.0);
}
