/**
 * @file progress.c
 * @brief Where playback stands in the episode and in its chapters.
 */
#include "digits.h"
#include <assemblies/progress.h>
#include <math.h>
#include <stddef.h>

/** @brief Seconds a jump to a chapter may fall short of its start. */
#define JUMP_TOLERANCE 0.5

/** @brief Where the nearest step changes. */
#define HALF_STEP 0.5

/** @brief Seconds past a boundary before the host asks for the new position. */
#define BEAT_MARGIN 0.02
/** @brief Least time in seconds between two updates of the second hand. */
#define SHORTEST_BEAT 0.05

/** @brief Seconds per minute and minutes per hour. */
#define PER_UNIT 60U
/** @brief First second outside the range of an unsigned 64-bit number. */
#define CLOCK_LIMIT 0x1p64

assembly_clock assembly_clock_text(double seconds) {
    const uint64_t whole = seconds >= 0.0 && seconds < CLOCK_LIMIT ? (uint64_t)seconds : 0U;
    const uint64_t minutes = whole / PER_UNIT;
    const uint64_t hours = minutes / PER_UNIT;
    assembly_clock reading = {0};
    char *next = reading.text;
    if (hours > 0U) {
        next = assembly_digits(next, hours, 1);
        *next++ = ':';
    }
    next = assembly_digits(next, minutes % PER_UNIT, hours > 0U ? 2 : 1);
    *next++ = ':';
    (void)assembly_digits(next, whole % PER_UNIT, 2);
    return reading;
}

/**
 * @brief Keeps a fraction inside the span without losing the precision of the playback time.
 * @param share the fraction, possibly beyond either end
 * @return the fraction between zero and one, zero for NaN
 */
static double within(double share) { return fmin(fmax(share, 0.0), 1.0); }

/**
 * @brief Looks up a boundary in the ordered chapters.
 * @param timeline episode with its chapters
 * @param limit time in seconds from the beginning
 * @return the index of the first later chapter, or the count if none starts later
 */
static int first_after(const assembly_timeline *timeline, double limit) {
    int first = 0;
    int end = timeline->count;
    while (first < end) {
        const int middle = first + (end - first) / 2;
        if (timeline->chapters[middle].start <= limit) {
            first = middle + 1;
        } else {
            end = middle;
        }
    }
    return first;
}

int assembly_chapter_at(const assembly_timeline *timeline, double position) {
    if (timeline == NULL || timeline->chapters == NULL || !isfinite(position) || position < 0.0) {
        return 0;
    }
    // The index of the first later chapter is the number of the one that is heard, even when several start together.
    return first_after(timeline, position + JUMP_TOLERANCE);
}

assembly_span assembly_chapter_span(const assembly_timeline *timeline, int number) {
    if (timeline == NULL || timeline->chapters == NULL || number < 1 || number > timeline->count) {
        return (assembly_span){0};
    }
    const double start = timeline->chapters[number - 1].start;
    const double end = number < timeline->count ? timeline->chapters[number].start : timeline->length;
    return (assembly_span){start, fmax(0.0, end - start)};
}

double assembly_position_in_span(assembly_span span, double share) { return span.start + within(share) * span.length; }

/**
 * @brief The fraction of a span that has passed.
 * @param span a span with a positive duration
 * @param position time in seconds from the beginning of the episode
 * @return the fraction from zero to one
 */
static double share_at(assembly_span span, double position) { return within((position - span.start) / span.length); }

assembly_progress assembly_progress_at(assembly_span span, double position, int steps) {
    assembly_progress progress = {.wait = INFINITY};
    if (!isfinite(position) || !isfinite(span.length) || span.length <= 0.0) {
        return progress;
    }
    progress.share = share_at(span, position);
    if (steps > 0) {
        const double way = progress.share * steps;
        progress.step = (int)round(way);
        progress.wait = (floor(way + HALF_STEP) + HALF_STEP - way) * span.length / steps;
    }
    return progress;
}

double assembly_next_beat(double position, double speed, assembly_progress chapter, assembly_progress seek) {
    if (!isfinite(position) || position < 0.0 || !isfinite(speed) || speed <= 0.0) {
        return INFINITY;
    }
    double wait = 1.0 - fmod(position, 1.0);
    if (chapter.wait > 0.0) {
        wait = fmin(wait, chapter.wait);
    }
    if (seek.wait > 0.0) {
        wait = fmin(wait, seek.wait);
    }
    return fmax(wait / speed + BEAT_MARGIN, SHORTEST_BEAT);
}

int assembly_chapter_marks(const assembly_timeline *timeline, assembly_span span, int steps, int *marks, int capacity) {
    if (timeline == NULL || timeline->chapters == NULL || !isfinite(span.length) || span.length <= 0.0 || steps <= 0) {
        return 0;
    }
    const double end = span.start + span.length;
    int count = 0;
    int previous = -1;
    for (int index = first_after(timeline, span.start); index < timeline->count; index++) {
        const double start = timeline->chapters[index].start;
        if (start >= end) {
            break;
        }
        const int step = (int)round(share_at(span, start) * steps);
        if (step == previous) {
            continue;
        }
        if (marks != NULL && count < capacity) {
            marks[count] = step;
        }
        previous = step;
        count++;
    }
    return count;
}
