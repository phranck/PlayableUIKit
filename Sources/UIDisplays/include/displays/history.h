/**
 * @file history.h
 * @brief What the oscilloscope and the waterfall need of a sound besides its bars: its wave, and how it was a moment ago.
 */
#ifndef DISPLAYS_HISTORY_H
#define DISPLAYS_HISTORY_H

#include <stdbool.h>

/** @brief The most bands of a sound. */
#define DISPLAY_MOST_BANDS 48
/** @brief Samples read by `display_history_hear()`. The extra samples let the wave start at a rising zero crossing. */
#define DISPLAY_HEARD_SAMPLES 2048
/** @brief The samples an oscilloscope shows. */
#define DISPLAY_SHOWN_SAMPLES 1024
/** @brief The most former waves that glow on behind the present one. */
#define DISPLAY_MOST_WAVES 5
/** @brief The most former spectra, enough for the longest waterfall. */
#define DISPLAY_MOST_SPECTRA 160

/** @brief A wave of the sound. */
typedef struct {
    double time;                          /**< @brief When it was shown, on the clock of display_history::time. */
    float samples[DISPLAY_SHOWN_SAMPLES]; /**< @brief Its samples, -1 to 1. */
} display_wave;

/** @brief How loud each band was at a moment. */
typedef struct {
    double time;                     /**< @brief The moment, on the clock of display_history::time. */
    float bands[DISPLAY_MOST_BANDS]; /**< @brief The bands, 0 to 1, from low to high. */
} display_spectrum;

/**
 * @brief Waves and spectra for one set of levels. The host provides zeroed storage and only the kit changes it.
 * Keep it in a host object off the stack because it holds several seconds of readings.
 */
typedef struct {
    double time;     /**< @brief Seconds of sound so far. It stands still while nothing is left to show. */
    double lively;   /**< @brief Seconds until everything that was seen has run out, 0 for a picture at rest. */
    double strength; /**< @brief What is left of the wave, 0 to 1. After a pause it sinks. */
    float heard[DISPLAY_SHOWN_SAMPLES];   /**< @brief Last audible wave, with samples from `-1` to `1`. */
    float pending[DISPLAY_SHOWN_SAMPLES]; /**< @brief Latest triggered samples, from `-1` to `1`, awaiting playback. */
    bool waiting; /**< @brief True after a measurement, including silence. False by default and after each advance. */
    display_wave waves[DISPLAY_MOST_WAVES];         /**< @brief The former waves. */
    int wave_count;                                 /**< @brief How many of them are in use, 0 to #DISPLAY_MOST_WAVES. */
    int next_wave;                                  /**< @brief Place of the next one, which is that of the oldest. */
    display_spectrum spectra[DISPLAY_MOST_SPECTRA]; /**< @brief The former spectra. */
    int spectrum_count;                             /**< @brief How many of them are in use, 0 to #DISPLAY_MOST_SPECTRA. */
    int next_spectrum;                              /**< @brief Place of the next one, which is that of the oldest. */
} display_history;

#endif
