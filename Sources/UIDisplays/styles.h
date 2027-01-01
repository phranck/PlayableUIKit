/**
 * @file styles.h
 * @brief What the files of the analyzer share: reading a spectrum, the former waves and spectra, and the styles without bars.
 */
#ifndef DISPLAYS_STYLES_H
#define DISPLAYS_STYLES_H

#include <displays/levels.h>

/** @brief Share of full height lost per second by both a bar and an unsupported wave. */
#define DISPLAY_LEVEL_FALL 2.6

/**
 * @brief The nearest whole number.
 * @param value a number whose result fits into an int
 * @return the number, halves rounded upwards, also below 0
 */
int display_whole(double value);

/**
 * @brief The value at a place of a spectrum. It lies on the straight line between its two bands.
 * @param bands the values of the bands
 * @param count their number, at least 1
 * @param place 0 for the lowest band to 1 for the highest
 * @return the value
 */
double display_band_at(const float *bands, int count, double place);

/**
 * @brief Keeps the wave and the spectrum of this moment, and lets the wave sink after a pause.
 * @param levels   the levels at this moment, with a history or without
 * @param history  the history to advance, or `NULL` for bars only
 * @param seconds  the time since the last call
 * @param sounding whether the sound goes on
 * @return true while a former spectrum or wave is left to show
 */
bool display_history_advance(const display_levels *levels, display_history *history, double seconds, bool sounding);

/**
 * @brief Scales the last accepted wave for drawing or afterglow.
 * @param history the current sound, with strength from `0` to `1`
 * @param samples receives `DISPLAY_SHOWN_SAMPLES` values between `-1` and `1`
 */
void display_wave_samples(const display_history *history, float *samples);

/**
 * @brief How loud each band was at a time.
 * @param history the history
 * @param time    the time on the clock of display_history::time
 * @return the bands of the last spectrum up to then, or NULL when there is none
 */
const float *display_history_bands(const display_history *history, double time);

/**
 * @brief Draws the wave as a line over a dotted one, with the former waves behind it.
 * @param shown   the display
 * @param inset   dots that stay free at every edge
 * @param history the waves, or NULL for a flat one
 */
void display_draw_waves(display *shown, int inset, const display_history *history);

/**
 * @brief Draws the spectra one behind the other.
 * @param shown  the display
 * @param count  number of bands in each spectrum, from `1` to `DISPLAY_MOST_BANDS`
 * @param history the former spectra, or `NULL` for silence
 */
void display_draw_waterfall(display *shown, int count, const display_history *history);

#endif
