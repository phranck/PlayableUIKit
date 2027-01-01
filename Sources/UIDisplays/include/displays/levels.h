/**
 * @file levels.h
 * @brief The analyzer: how loud the bands of a sound are, how its bars fall, and how it looks on a display in each style.
 */
#ifndef DISPLAYS_LEVELS_H
#define DISPLAYS_LEVELS_H

#include <displays/display.h>
#include <displays/history.h>

/** @brief Bars of each channel where left and right stand side by side. */
#define DISPLAY_CHANNEL_BARS 23
/** @brief Bands of each channel then, two for a bar. */
#define DISPLAY_CHANNEL_BANDS (2 * DISPLAY_CHANNEL_BARS)

/** @brief How an analyzer shows the sound. */
typedef enum {
    DISPLAY_FROM_FLOOR,   /**< @brief Bars that stand on the floor, each with a mark over it. The default. */
    DISPLAY_FROM_MIDDLE,  /**< @brief Bars that grow from the middle both ways, without marks. */
    DISPLAY_OSCILLOSCOPE, /**< @brief The wave as a line. The waves before it glow on behind it and fade. */
    DISPLAY_WATERFALL     /**< @brief Spectra one behind the other on a slant. They travel from the back at the upper right to
                               the front, and each hides what is behind it. */
} display_style;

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
 * @brief Holds the latest wave until `display_levels_advance_with_history()` accepts it or drops it during a pause.
 * Call this alongside `display_levels_take()`.
 * @param history the history of the sound, or `NULL` to skip this measurement
 * @param samples the samples of one channel or the mean of all, -1 to 1, the latest last. Samples of 44.1 or 48 kHz fit.
 *                One that is no finite number counts as silence
 * @param count   their number, at least 0. Of more than #DISPLAY_HEARD_SAMPLES the latest ones count. With fewer, silence lies
 *                before them
 */
void display_history_hear(display_history *history, const float *samples, int count);

/**
 * @brief Moves on to a time. Bars and marks fall where nothing holds them up.
 * @param levels   the levels
 * @param time     seconds on a clock that never goes back
 * @param sounding false drops the waiting readings and lets everything fall to nothing
 * @return true while something is left to show
 */
bool display_levels_advance(display_levels *levels, double time, bool sounding);

/**
 * @brief Advances the levels and records the spectrum and wave. Without new samples the last wave falls like the bars.
 * @param levels the levels of the sound
 * @param history the same history on every call, or `NULL` for bars only
 * @param time seconds on a clock that never goes back
 * @param sounding `false` discards both pending readings and samples
 * @return `true` until the bars, waves and spectra have come to rest
 */
bool display_levels_advance_with_history(display_levels *levels, display_history *history, double time, bool sounding);

/**
 * @brief Lets everything fall at once.
 * @param levels the levels
 */
void display_levels_clear(display_levels *levels);

/**
 * @brief Clears the levels, previous waves, spectra and pending samples without moving the host clock.
 * @param levels the levels of the sound
 * @param history its history, or `NULL` for bars only
 */
void display_levels_clear_with_history(display_levels *levels, display_history *history);

/**
 * @brief Draws bars, each three dots wide with a gap of one.
 * @param shown  the display
 * @param area   from the first bar on, as high as the bars may be. Its width is not read
 * @param levels how high the bars are
 * @param bars   their number, at least 1. With fewer bars than bands the loudest band counts, more of them stand between the
 *               bands
 * @param from_middle `true` for bars that grow both ways from the middle without marks, `false` for bars from the floor
 */
void display_draw_bars(display *shown, display_area area, const display_levels *levels, int bars, bool from_middle);

/**
 * @brief Draws as many bars as fit across a display.
 * @param shown the display
 * @param inset dots that stay free at every edge
 * @param levels how high the bars are
 * @param channels separate left and right levels, or `NULL` for a single set of bars
 * @param from_middle as for `display_draw_bars()`
 */
void display_draw_analyzer(display *shown, int inset, const display_levels *levels, const display_levels channels[2],
                           bool from_middle);

/**
 * @brief Draws an analyzer over a whole display.
 * @param shown    the display
 * @param inset    dots that stay free at every edge. #DISPLAY_WATERFALL does not read it, because its spectra come and go at
 *                 the edges
 * @param levels   the sound
 * @param channels the levels of left and right, whose bars then stand side by side, or NULL. Only the two styles with bars read
 * it
 * @param style    how it looks
 * @param history  the history for the wave and waterfall, or `NULL` for silence in those styles
 */
void display_draw_analyzer_style(display *shown, int inset, const display_levels *levels, const display_levels channels[2],
                                 display_style style, const display_history *history);

#endif
