/**
 * @file waterfall.c
 * @brief The analyzer as a waterfall: spectra one behind the other, each with a light below its curve that fades downward.
 *
 * A curve may stand between two rows of dots. Both then share its light, so it glides instead of jumping from row to row.
 */
#include "styles.h"
#include "surface.h"
#include <kit/number.h>
#include <math.h>
#include <string.h>

/** @brief The fewest rows a waterfall is measured for. A lower display shows the lower part of that one. */
#define LEAST_ROWS 13
/** @brief The most rows of a waterfall. In a higher display it stands at the floor. */
#define MOST_ROWS 79
/** @brief The most lines at once. */
#define MOST_LINES 17
/** @brief Columns that stay free at either side. */
#define SIDE 1
/** @brief The strength of the spectrum at the back. That at the front has all of it. */
#define BACK_STRENGTH 0.3
/** @brief The strength right below a curve, as a share of that of the curve. */
#define FILL_STRENGTH 0.56
/** @brief How far down the light below a curve reaches at most, as a share of the height. It never goes below the floor of its
 * curve, so quiet lines close to each other stay dark between. */
#define FILL_LENGTH 0.35
/** @brief The strength of each of two dots that share a line in equal parts. */
#define HALF_STRENGTH 0.65
/** @brief How much faster the strength of a dot changes than its part of the line. So nearly always one dot has the line alone,
 * and it looks thin. */
#define SHARPNESS 2.0
/** @brief How many strengths a dot has above none. */
#define SHADES 96

/** @brief How a waterfall stands in a display. All but the time is in dots. */
typedef struct {
    int rows;        /**< @brief Height of the display it is for. */
    int lines;       /**< @brief Spectra that stand in it at once. */
    int down;        /**< @brief Rows from the floor of the one at the back to that of the one at the front. */
    int across;      /**< @brief Columns from the left end of the one at the front to that of the one at the back. */
    int peak;        /**< @brief Rows of a full level. */
    double interval; /**< @brief Seconds from one spectrum to the next. */
} slant;

/** @brief In a display of the usual height. Every height has its values on the line through this one and #HIGHEST. */
static const slant USUAL = {27, 8, 14, 22, 13, 0.15};
/** @brief In the highest display. */
static const slant HIGHEST = {MOST_ROWS, MOST_LINES, 48, 42, 30, 0.13};

/** @brief A spectrum on its way from the back to the front. */
typedef struct {
    const float *bands; /**< @brief Its bands, or NULL for silence. */
    int count;          /**< @brief Their number. */
    double left;        /**< @brief Column of its left end. It may lie between two. */
    double length;      /**< @brief Columns from there to its right end. */
    double ground;      /**< @brief Row of its floor. */
    double height;      /**< @brief Rows of a full level over the floor. */
    double present;     /**< @brief How much of it is there. The first one grows, and the last one sinks. */
    double strength;    /**< @brief The strength of its curve. */
    int first;          /**< @brief The first column it lights. */
    int last;           /**< @brief The last one. */
    double before;      /**< @brief Row of its curve at the left edge of the next column. */
} line;

/**
 * @brief Keeps a number between 0 and 1.
 * @param value the number
 * @return the nearest one within
 */
static double share_of(double value) { return fmin(fmax(value, 0.0), 1.0); }

/**
 * @brief How much of a dot lies between two places. A dot reaches half a dot to each side of its own place.
 * @param dot  the place of the dot
 * @param from the first place
 * @param to   the second one
 * @return 0 to 1
 */
static double cover_of(int dot, double from, double to) {
    return share_of(fmin(to, (double)dot + 0.5) - fmax(from, (double)dot - 0.5));
}

/**
 * @brief A measure between the usual display and the highest one.
 * @param usual   the measure in the usual one
 * @param highest that in the highest one
 * @param share   where the display stands between them. Below 0 it is lower than the usual one
 * @return the measure
 */
static double between(double usual, double highest, double share) { return usual + (highest - usual) * share; }

/**
 * @brief How a waterfall stands in a display.
 * @param columns width of the display
 * @param rows    its height
 * @return the measures. A narrow display leans less, so that each line has two columns at least
 */
static slant slant_in(int columns, int rows) {
    const int least = rows > LEAST_ROWS ? rows : LEAST_ROWS;
    const int height = least < MOST_ROWS ? least : MOST_ROWS;
    const double share = (double)(height - USUAL.rows) / (double)(HIGHEST.rows - USUAL.rows);
    const int down = display_whole(between(USUAL.down, HIGHEST.down, share));
    const int across = display_whole(between(USUAL.across, HIGHEST.across, share));
    const int peak = display_whole(between(USUAL.peak, HIGHEST.peak, share));
    const int room = columns - 2 * SIDE - 2;
    return (slant){.rows = height,
                   .lines = display_whole(between(USUAL.lines, HIGHEST.lines, share)),
                   .down = down,
                   .across = across < room ? across : room,
                   .peak = peak < height - down ? peak : height - down,
                   .interval = between(USUAL.interval, HIGHEST.interval, share)};
}

/**
 * @brief The row of a curve.
 * @param curve  the spectrum
 * @param column the column, which may lie between two
 * @return the row, which may lie between two
 */
static double row_at(const line *curve, double column) {
    if (curve->bands == NULL) {
        return curve->ground;
    }
    const double level = display_band_at(curve->bands, curve->count, share_of((column - curve->left) / curve->length));
    return curve->ground - level * curve->height * curve->present;
}

/**
 * @brief Puts a spectrum into its place.
 * @param measure  how the waterfall stands
 * @param index    its number, from 0 for the newest at the back
 * @param progress how far all of them are on the way to the place of the next one, 0 to 1
 * @param columns  width of the display
 * @return the spectrum without its bands
 */
static line line_at(const slant *measure, int index, double progress, int columns) {
    const double share = ((double)(index - 1) + progress) / (double)(measure->lines - 1);
    double present = 1.0;
    if (index == 0) {
        present = progress;
    } else if (index == measure->lines) {
        present = 1.0 - progress;
    }
    const double left = (double)SIDE + (double)measure->across * (1.0 - share);
    const double length = (double)(columns - 2 * SIDE - measure->across - 1);
    return (line){.left = left,
                  .length = length,
                  .ground = (double)(measure->rows - 1) - (double)measure->down * (1.0 - share),
                  .height = (double)(measure->peak - 1),
                  .present = present,
                  .strength = BACK_STRENGTH + (1.0 - BACK_STRENGTH) * share_of(share),
                  .first = (int)fmax(0.0, ceil(left - 1.0)),
                  .last = (int)fmin((double)(columns - 1), floor(left + length + 1.0))};
}

/**
 * @brief Lays a spectrum over what a column holds. It hides what is behind it, apart from its own light below the curve.
 * @param curve  the spectrum, which moves on by this column
 * @param column the column
 * @param cells  the strength of each dot of the column
 * @param rows   their number
 */
static void lay_over(line *curve, int column, float *cells, int rows) {
    // The curve is one dot high, and where it is steep as high as it climbs in this column, so the columns do not overlap
    const double after = row_at(curve, (double)column + 0.5);
    const double middle = (curve->before + after) / 2.0;
    const double half = fmax(1.0, fabs(after - curve->before)) / 2.0;
    const double top = middle - half;
    const double bottom = middle + half;
    const double fade = fmin((double)rows * FILL_LENGTH, curve->ground + 0.5 - bottom);
    const double present = curve->present * cover_of(column, curve->left - 0.5, curve->left + curve->length + 0.5);
    const int dark = (int)fmin((double)rows, ceil(bottom + fmax(0.5, fade)));
    for (int row = (int)fmax(0.0, floor(top + 0.5)); row < dark; row++) {
        const double fill = fade > 0.0 ? curve->strength * FILL_STRENGTH * share_of(1.0 - ((double)row - bottom) / fade) : 0.0;
        const double lit = share_of(HALF_STRENGTH + (cover_of(row, top, bottom) - 0.5) * SHARPNESS);
        const double behind = (double)cells[row];
        cells[row] = (float)(behind + (fill - behind) * present * cover_of(row, top, (double)rows));
        const double below = (double)cells[row];
        cells[row] = (float)(below + (curve->strength - below) * present * lit);
    }
    for (int row = dark > 0 ? dark : 0; row < rows; row++) {
        cells[row] = (float)((double)cells[row] * (1.0 - present));
    }
    curve->before = after;
}

/**
 * @brief Puts all spectra into their places.
 * @param measure how the waterfall stands
 * @param count   number of bands in each spectrum
 * @param history the stored spectra, or `NULL` for silence
 * @param columns width of the display
 * @param lines   receives one line more than stand in it at once, because the newest rises while the oldest sinks
 */
static void place_lines(const slant *measure, int count, const display_history *history, int columns,
                        line lines[MOST_LINES + 1]) {
    const double steps = history != NULL ? history->time / measure->interval : 0.0;
    const double newest = floor(steps);
    for (int index = 0; index <= measure->lines; index++) {
        line *const curve = &lines[index];
        *curve = line_at(measure, index, steps - newest, columns);
        // A step keeps its spectrum for as long as it is shown
        curve->bands = history != NULL ? display_history_bands(history, (newest - (double)index) * measure->interval) : NULL;
        curve->count = count;
        curve->before = row_at(curve, (double)curve->first - 0.5);
    }
}

void display_draw_waterfall(display *shown, int count, const display_history *history) {
    const slant measure = slant_in(shown->columns, shown->rows);
    if (measure.across < 0) {
        return;
    }
    line lines[MOST_LINES + 1] = {{0}};
    place_lines(&measure, count, history, shown->columns, lines);
    uint32_t pixels[SHADES + 1] = {0U};
    for (int shade = 1; shade <= SHADES; shade++) {
        pixels[shade] = display_pixel(shown->phosphor, DISPLAY_BRIGHT, (double)shade / (double)SHADES);
    }
    for (int column = 0; column < shown->columns; column++) {
        float cells[MOST_ROWS] = {0.0F};
        for (int index = 0; index <= measure.lines; index++) {
            if (column >= lines[index].first && column <= lines[index].last) {
                lay_over(&lines[index], column, cells, measure.rows);
            }
        }
        for (int row = 0; row < measure.rows; row++) {
            const int shade = display_whole((double)cells[row] * (double)SHADES);
            if (shade > 0) {
                display_fill(shown, (display_area){column, shown->rows - measure.rows + row, 1, 1}, pixels[shade]);
            }
        }
    }
}
