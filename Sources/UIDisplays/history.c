/**
 * @file history.c
 * @brief Keeps the waves and the spectra of the last seconds.
 */
#include "styles.h"
#include <math.h>
#include <string.h>

/** @brief Seconds from one wave that glows on to the next. */
#define WAVE_INTERVAL 0.04
/** @brief The least seconds between two spectra, so that those of the longest waterfall fit at every rate of the screen. */
#define SPECTRUM_INTERVAL 0.015
/** @brief A band must exceed this level to keep the waterfall running on its own. */
#define UNSEEN (1.0F / 64.0F)
/** @brief Seconds until the last spectrum that was seen has left the longest waterfall. */
#define RUN_OUT 3.0

/**
 * @brief Where the wave begins: at the rising zero crossing before the highest peak. So each picture shows a voice at the same
 * place of its swing, and it stands still.
 * @param samples #DISPLAY_HEARD_SAMPLES samples
 * @return the place, at most the last one with #DISPLAY_SHOWN_SAMPLES behind it, which is also the one without any crossing
 */
static int beginning_of(const float *samples) {
    const int last = DISPLAY_HEARD_SAMPLES - DISPLAY_SHOWN_SAMPLES;
    int beginning = last;
    float highest = 0.0F;
    for (int index = 1; index <= last; index++) {
        if (samples[index - 1] > 0.0F || samples[index] <= 0.0F) {
            continue;
        }
        float peak = 0.0F;
        for (int next = index; next < DISPLAY_HEARD_SAMPLES && samples[next] > 0.0F; next++) {
            peak = fmaxf(peak, samples[next]);
        }
        if (peak >= highest) {
            beginning = index;
            highest = peak;
        }
    }
    return beginning;
}

void display_history_hear(display_history *history, const float *samples, int count) {
    if (history == NULL || count < 0) {
        return;
    }
    float heard[DISPLAY_HEARD_SAMPLES] = {0.0F};
    const int taken = count < DISPLAY_HEARD_SAMPLES ? count : DISPLAY_HEARD_SAMPLES;
    for (int index = 0; index < taken; index++) {
        const float sample = samples[count - taken + index];
        // A row of dots is made of it, and only a finite number has one
        heard[DISPLAY_HEARD_SAMPLES - taken + index] = isfinite(sample) ? sample : 0.0F;
    }
    memcpy(history->pending, &heard[beginning_of(heard)], sizeof history->pending);
    history->waiting = true;
}

void display_wave_samples(const display_history *history, float *samples) {
    for (int index = 0; index < DISPLAY_SHOWN_SAMPLES; index++) {
        samples[index] = (float)((double)history->heard[index] * history->strength);
    }
}

/**
 * @brief Keeps the present wave, so that it glows on. It takes the place of the oldest one.
 * @param history the history
 */
static void keep_wave(display_history *history) {
    const int latest = (history->next_wave + DISPLAY_MOST_WAVES - 1) % DISPLAY_MOST_WAVES;
    if (history->wave_count > 0 && history->time - history->waves[latest].time < WAVE_INTERVAL) {
        return;
    }
    display_wave *const wave = &history->waves[history->next_wave];
    wave->time = history->time;
    display_wave_samples(history, wave->samples);
    history->next_wave = (history->next_wave + 1) % DISPLAY_MOST_WAVES;
    history->wave_count += history->wave_count < DISPLAY_MOST_WAVES ? 1 : 0;
}

/**
 * @brief Keeps the present spectrum. It takes the place of the oldest one.
 * @param history the history
 * @param bands   #DISPLAY_MOST_BANDS bands
 */
static void keep_spectrum(display_history *history, const float *bands) {
    const int latest = (history->next_spectrum + DISPLAY_MOST_SPECTRA - 1) % DISPLAY_MOST_SPECTRA;
    if (history->spectrum_count > 0 && history->time - history->spectra[latest].time < SPECTRUM_INTERVAL) {
        return;
    }
    display_spectrum *const spectrum = &history->spectra[history->next_spectrum];
    spectrum->time = history->time;
    memcpy(spectrum->bands, bands, sizeof spectrum->bands);
    history->next_spectrum = (history->next_spectrum + 1) % DISPLAY_MOST_SPECTRA;
    history->spectrum_count += history->spectrum_count < DISPLAY_MOST_SPECTRA ? 1 : 0;
}

/**
 * @brief Consumes each pending reading once. A quiet wave can still move even when all bands lie below `UNSEEN`.
 * @param history the history of this sound
 * @param seconds elapsed time in seconds, limited by the host clock step
 * @param sounding `false` discards pending samples and lets the last audible wave fall
 * @return `true` if fresh samples contain a signal
 */
static bool advance_wave(display_history *history, double seconds, bool sounding) {
    const bool fresh = sounding && history->waiting;
    history->waiting = false;
    if (!fresh) {
        history->strength = fmax(history->strength - DISPLAY_LEVEL_FALL * seconds, 0.0);
        return false;
    }
    memcpy(history->heard, history->pending, sizeof history->heard);
    for (int index = 0; index < DISPLAY_SHOWN_SAMPLES; index++) {
        if (history->heard[index] != 0.0F) {
            history->strength = 1.0;
            return true;
        }
    }
    history->strength = 0.0;
    return false;
}

bool display_history_advance(const display_levels *levels, display_history *history, double seconds, bool sounding) {
    if (history == NULL) {
        return false;
    }
    bool seen = advance_wave(history, seconds, sounding);
    for (int band = 0; band < levels->count; band++) {
        seen = seen || levels->bands[band] > UNSEEN;
    }
    if (!seen && history->lively <= 0.0) {
        // The clock stands, so the lines of the waterfall do as well, and no picture changes
        return false;
    }
    history->time += seconds;
    history->lively = seen ? RUN_OUT : history->lively - seconds;
    keep_wave(history);
    keep_spectrum(history, levels->bands);
    if (history->lively <= 0.0) {
        history->wave_count = 0;
    }
    return history->lively > 0.0;
}

const float *display_history_bands(const display_history *history, double time) {
    for (int back = 1; back <= history->spectrum_count; back++) {
        const display_spectrum *const spectrum =
            &history->spectra[(history->next_spectrum + DISPLAY_MOST_SPECTRA - back) % DISPLAY_MOST_SPECTRA];
        if (spectrum->time <= time) {
            return spectrum->bands;
        }
    }
    return NULL;
}
