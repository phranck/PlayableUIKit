/**
 * @file levels.h
 * @brief The bars of an analyzer: how high they are, how they fall, and how they look on a display.
 */
#ifndef DISPLAYS_LEVELS_H
#define DISPLAYS_LEVELS_H

#include <displays/display.h>

/** @brief The most bands of a sound. */
#define DISPLAY_MOST_BANDS 48
/** @brief Bars of each channel where left and right stand side by side. */
#define DISPLAY_CHANNEL_BARS 23
/** @brief Bands of each channel then, two for a bar. */
#define DISPLAY_CHANNEL_BANDS (2 * DISPLAY_CHANNEL_BARS)

/** @brief How loud each band of a sound is. It belongs to the host, which sets `count` and leaves everything else at 0. */
typedef struct {
    int count;                         /**< @brief Bands in use, from the lowest on, 1 to #DISPLAY_MOST_BANDS. */
    float bands[DISPLAY_MOST_BANDS];   /**< @brief Height of each bar, 0 to 1. */
    float peaks[DISPLAY_MOST_BANDS];   /**< @brief Height of the mark over each bar, 0 to 1. It falls slower. */
    float waiting[DISPLAY_MOST_BANDS]; /**< @brief The loudest reading of each band since display_levels_advance(). */
    double time;                       /**< @brief Time of the last display_levels_advance(). */
} display_levels;

/**
 * @brief Takes up a reading. It comes when its sound is heard, and display_levels_advance() shows it.
 * @param levels  the levels
 * @param reading how loud each band is, from low to high, 0 to 1. More bands than display_levels::count are put together, and the
 *                loudest one counts
 * @param count   number of bands in the reading
 */
void display_levels_take(display_levels *levels, const float *reading, int count);

/**
 * @brief Moves on to a time. Bars and marks fall where nothing holds them up.
 * @param levels   the levels
 * @param time     seconds on a clock that never goes back
 * @param sounding false drops the waiting readings and lets everything fall to nothing
 * @return true while something is left to show
 */
bool display_levels_advance(display_levels *levels, double time, bool sounding);

/**
 * @brief Lets everything fall at once.
 * @param levels the levels
 */
void display_levels_clear(display_levels *levels);

/**
 * @brief Draws bars, each three dots wide with a gap of one.
 * @param shown      the display
 * @param area       from the first bar on, as high as the bars may be. Its width is not read
 * @param levels     how high the bars are
 * @param bars       their number, at least 1. With fewer bars than bands the loudest band counts, more of them stand between the
 * bands
 * @param from_middle true for bars that grow from the middle both ways, without marks, false for bars from the floor
 */
void display_draw_bars(display *shown, display_area area, const display_levels *levels, int bars, bool from_middle);

/**
 * @brief Draws bars over a whole display, as many as fit.
 * @param shown       the display
 * @param inset       dots that stay free at every edge
 * @param levels      how high the bars are
 * @param channels    the levels of left and right, which then stand side by side, or NULL
 * @param from_middle as for display_draw_bars()
 */
void display_draw_analyzer(display *shown, int inset, const display_levels *levels, const display_levels channels[2],
                           bool from_middle);

#endif
