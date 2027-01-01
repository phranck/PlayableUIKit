/**
 * @file levels.c
 * @brief How the bars of an analyzer rise and fall, how they are drawn, and which drawing belongs to a style.
 */
#include "styles.h"
#include <displays/levels.h>
#include <math.h>
#include <string.h>

/** @brief How far the mark over it falls. It still hangs over the beat that put it there when the eye looks for it. */
#define PEAK_FALL 0.5F
/** @brief The longest time that counts at once, after a pause of the clock, in seconds. */
#define LONGEST_STEP 0.1
/** @brief The level below which nothing is left to show. */
#define SILENCE 0.02F

/** @brief Columns of a bar. */
#define BAR_COLUMNS 3
/** @brief Columns from one bar to the next. */
#define BAR_STEP 4
/** @brief Bars that stay free between left and right. */
#define FREE_BARS 2
/** @brief How far a bar from the middle reaches, compared with its half. */
#define MIDDLE_REACH 1.3F
/** @brief The strength at the root of a bar. */
#define ROOT_STRENGTH 0.7
/** @brief The strength at its outer end. Unlit dots shine a little as well, so this is 60 percent of the light at its root. */
#define END_STRENGTH 0.32
/** @brief The strength of a mark. */
#define MARK_STRENGTH 0.95F
/** @brief Dark rows a mark needs between it and its bar. */
#define MARK_CLEARANCE 1

int display_whole(double value) { return (int)floor(value + 0.5); }

double display_band_at(const float *bands, int count, double place) {
    if (count < 2) {
        return (double)bands[0];
    }
    const double exact = place * (double)(count - 1);
    const int band = (int)exact < count - 2 ? (int)exact : count - 2;
    return (double)bands[band] + ((double)bands[band + 1] - (double)bands[band]) * (exact - (double)band);
}

void display_levels_take(display_levels *levels, const float *reading, int count) {
    const int bands = count < levels->count ? count : levels->count;
    for (int band = 0; band < bands; band++) {
        float loudest = 0.0F;
        for (int index = band * count / bands; index < (band + 1) * count / bands; index++) {
            loudest = fmaxf(loudest, reading[index]);
        }
        levels->waiting[band] = fmaxf(levels->waiting[band], fminf(loudest, 1.0F));
    }
}

bool display_levels_advance(display_levels *levels, double time, bool sounding) {
    return display_levels_advance_with_history(levels, NULL, time, sounding);
}

bool display_levels_advance_with_history(display_levels *levels, display_history *history, double time, bool sounding) {
    const double seconds = fmin(fmax(time - levels->time, 0.0), LONGEST_STEP);
    const float step = (float)seconds;
    bool shows = false;
    levels->time = time;
    for (int band = 0; band < levels->count; band++) {
        const float fallen = fmaxf(levels->bands[band] - (float)DISPLAY_LEVEL_FALL * step, 0.0F);
        levels->bands[band] = fmaxf(fallen, sounding ? levels->waiting[band] : 0.0F);
        levels->waiting[band] = 0.0F;
        levels->peaks[band] = fmaxf(fmaxf(levels->peaks[band] - PEAK_FALL * step, 0.0F), levels->bands[band]);
        shows = shows || levels->peaks[band] >= SILENCE;
    }
    return display_history_advance(levels, history, seconds, sounding) || shows;
}

void display_levels_clear(display_levels *levels) { *levels = (display_levels){.count = levels->count, .time = levels->time}; }

void display_levels_clear_with_history(display_levels *levels, display_history *history) {
    display_levels_clear(levels);
    if (history != NULL) {
        memset(history, 0, sizeof *history);
    }
}

/** @brief Height of a bar and of its mark, 0 to 1. */
typedef struct {
    float level; /**< @brief The bar. */
    float peak;  /**< @brief The mark. */
} height;

/**
 * @brief The height of a bar.
 * @param levels the levels
 * @param bar    the bar
 * @param bars   number of bars
 * @return the loudest of its bands, or what lies between two bands where there are more bars than those
 */
static height height_of(const display_levels *levels, int bar, int bars) {
    const int count = levels->count;
    height most = {0.0F, 0.0F};
    if (bars > count && count > 1) {
        const float place = (float)bar * (float)(count - 1) / (float)(bars - 1);
        const int band = (int)place < count - 2 ? (int)place : count - 2;
        const float share = (int)place > band ? 1.0F : place - floorf(place);
        most.level = levels->bands[band] * (1.0F - share) + levels->bands[band + 1] * share;
        most.peak = levels->peaks[band] * (1.0F - share) + levels->peaks[band + 1] * share;
        return most;
    }
    for (int band = bar * count / bars; band < (bar + 1) * count / bars; band++) {
        most.level = fmaxf(most.level, levels->bands[band]);
        most.peak = fmaxf(most.peak, levels->peaks[band]);
    }
    return most;
}

/** @brief Hosts using Boolean callbacks expect single precision. The four styles match the double precision of the design. */
typedef struct {
    bool from_middle; /**< @brief When true, bars grow both ways from the middle. By default they grow from the floor. */
    bool precise; /**< @brief Use double precision for the four styles. Boolean callbacks keep the default single precision. */
} bar_style;

/**
 * @brief Computes the light at a row in the precision of the calling interface.
 * @param step row from the root, starting at `0`
 * @param reach number of rows in the bar, at least `1`
 * @param precise `true` for the four styles, `false` for the Boolean callbacks
 * @return the light from `ROOT_STRENGTH` to `END_STRENGTH`
 */
static double bar_strength(int step, int reach, bool precise) {
    if (precise) {
        return ROOT_STRENGTH + (reach > 1 ? (END_STRENGTH - ROOT_STRENGTH) * (double)step / (double)(reach - 1) : 0.0);
    }
    const float share = reach > 1 ? (float)step / (float)(reach - 1) : 0.0F;
    return (double)((float)ROOT_STRENGTH + ((float)END_STRENGTH - (float)ROOT_STRENGTH) * share);
}

/**
 * @brief Lights a part of a bar. The light fades evenly from its root to its end.
 * @param shown  the display
 * @param column its first column
 * @param root   row of its root
 * @param reach  its rows
 * @param upward -1 for a bar that grows upwards, 1 for one that grows downwards
 * @param style how the host draws its bars
 */
static void draw_bar(display *shown, int column, int root, int reach, int upward, bar_style style) {
    for (int step = 0; step < reach; step++) {
        const double strength = bar_strength(step, reach, style.precise);
        display_light(shown, (display_area){column, root + upward * step, BAR_COLUMNS, 1}, DISPLAY_BRIGHT, strength);
    }
}

/**
 * @brief The rows a height takes.
 * @param share the height, 0 to 1 or a little more
 * @param rows  the rows of a full one
 * @return the rows, halves rounded upwards
 */
static int rows_of(float share, int rows) { return (int)roundf(share * (float)rows); }

/**
 * @brief Brings the rows of a bar within its limits. A bar without any sound still has one row.
 * @param reach the rows
 * @param most  the most rows
 * @return 1 to `most`
 */
static int within(int reach, int most) {
    const int least = reach > 1 ? reach : 1;
    return least < most ? least : most;
}

/**
 * @brief Draws the levels as bars in one channel or across the whole analyzer.
 * @param shown the display
 * @param area the space for the bars
 * @param levels the sound
 * @param bars how many fit, or `0` for none
 * @param style direction and precision of the bars
 */
static void draw_bars(display *shown, display_area area, const display_levels *levels, int bars, bar_style style) {
    const int bottom = area.row + area.rows;
    const int half = area.rows / 2;
    for (int bar = 0; bar < bars; bar++) {
        const int column = area.column + bar * BAR_STEP;
        const height high = height_of(levels, bar, bars);
        if (style.from_middle) {
            const int reach = within(rows_of(high.level * MIDDLE_REACH, half), half);
            draw_bar(shown, column, area.row + half - 1, reach, -1, style);
            draw_bar(shown, column, area.row + half, reach, 1, style);
            continue;
        }
        const int reach = within(rows_of(high.level, area.rows), area.rows);
        const int peak = rows_of(high.peak, area.rows);
        const int mark = peak < area.rows - 1 ? peak : area.rows - 1;
        draw_bar(shown, column, bottom - 1, reach, -1, style);
        if (mark >= reach + MARK_CLEARANCE) {
            display_light(shown, (display_area){column, bottom - mark - 1, BAR_COLUMNS, 1}, DISPLAY_BRIGHT,
                          (double)MARK_STRENGTH);
        }
    }
}

/**
 * @brief Draws bars over a whole display, as many as fit.
 * @param shown    the display
 * @param inset    dots that stay free at every edge
 * @param levels   how high the bars are
 * @param channels the levels of left and right, which then stand side by side, or NULL
 * @param style direction and precision of the bars
 */
static void fill_with_bars(display *shown, int inset, const display_levels *levels, const display_levels channels[2],
                           bar_style style) {
    // The gap behind the last bar may lie outside
    const int columns = display_columns(shown) - 2 * inset + 1;
    const int bars = columns / BAR_STEP;
    // What the last bar leaves over goes to both sides
    display_area area = {inset + columns % BAR_STEP / 2, inset, columns, display_rows(shown) - 2 * inset};
    if (channels == NULL) {
        draw_bars(shown, area, levels, bars, style);
        return;
    }
    const int each = (bars - FREE_BARS) / 2;
    draw_bars(shown, area, &channels[0], each, style);
    area.column += BAR_STEP * (bars - each);
    draw_bars(shown, area, &channels[1], each, style);
}

void display_draw_bars(display *shown, display_area area, const display_levels *levels, int bars, bool from_middle) {
    draw_bars(shown, area, levels, bars, (bar_style){.from_middle = from_middle});
}

void display_draw_analyzer(display *shown, int inset, const display_levels *levels, const display_levels channels[2],
                           bool from_middle) {
    fill_with_bars(shown, inset, levels, channels, (bar_style){.from_middle = from_middle});
}

void display_draw_analyzer_style(display *shown, int inset, const display_levels *levels, const display_levels channels[2],
                                 display_style style, const display_history *history) {
    switch (style) {
    case DISPLAY_OSCILLOSCOPE:
        display_draw_waves(shown, inset, history);
        return;
    case DISPLAY_WATERFALL:
        display_draw_waterfall(shown, levels->count, history);
        return;
    case DISPLAY_FROM_FLOOR:
    case DISPLAY_FROM_MIDDLE:
        break;
    }
    fill_with_bars(shown, inset, levels, channels, (bar_style){.from_middle = style == DISPLAY_FROM_MIDDLE, .precise = true});
}
