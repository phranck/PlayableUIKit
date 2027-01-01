/**
 * @file progress.h
 * @brief Playback times in seconds of the whole episode, even when only a sample can be heard.
 */
#ifndef ASSEMBLIES_PROGRESS_H
#define ASSEMBLIES_PROGRESS_H

/** @brief A chapter in the order it is heard. */
typedef struct {
    double start;      /**< @brief Finite seconds from the start of the episode, at least zero. Zero by default. */
    const char *title; /**< @brief Its UTF-8 title. The default `NULL` suffices for time calculations. */
} assembly_chapter;

/**
 * @brief The chapters and duration of an episode. Zero throughout for a broadcast.
 *
 * The host owns the array and its titles. They need to stay valid only during the call.
 */
typedef struct {
    const assembly_chapter *chapters; /**< @brief In ascending order of start time, ties allowed. `NULL` by default. */
    int count;                        /**< @brief Entries in the array, at least zero. Zero by default. */
    double length;                    /**< @brief Finite seconds in the whole episode. Zero while unknown, the default. */
} assembly_timeline;

/** @brief An episode or a stretch of it, such as a chapter or a sample. Both times are in seconds. */
typedef struct {
    double start;  /**< @brief Finite time from the start of the episode, at least zero. Zero by default. */
    double length; /**< @brief Finite duration up to a finite end. Zero by default for an empty or unknown span. */
} assembly_span;

/** @brief Progress in one span, such as a chapter or the part of an episode available to play. */
typedef struct {
    double share; /**< @brief Fraction heard, from zero to one. Zero by default or without a duration. */
    int step;     /**< @brief Nearest step from zero to the requested number, rounding halves up. Zero by default. */
    double wait;  /**< @brief Seconds of playback to the next half step. Infinity without steps or duration. */
} assembly_progress;

/** @brief Bytes for up to sixteen hour digits, two colons, minutes and seconds, and a closing zero. */
#define ASSEMBLY_CLOCK_BYTES 23

/** @brief A clock reading that belongs to the caller. */
typedef struct {
    char text[ASSEMBLY_CLOCK_BYTES]; /**< @brief Digits separated by colons, with a closing zero. Empty by default. */
} assembly_clock;

/**
 * @brief Writes a duration in whole seconds as `m:ss` or, from one hour, `h:mm:ss`.
 * @param seconds finite seconds from zero up to but excluding two to the power of 64. Fractions are dropped
 * @return the reading by value, `0:00` outside that range. No memory needs releasing
 */
assembly_clock assembly_clock_text(double seconds);

/**
 * @brief Finds the chapter for the display and for aids. A jump to its start may land up to half a second early.
 * @param timeline the episode, or `NULL` without one. Only the start times are read
 * @param position finite seconds from the start of the episode, at least zero
 * @return the last matching number from one, as in `display_list::present`. Zero before the first chapter, without
 *         chapters or for an invalid position
 */
int assembly_chapter_at(const assembly_timeline *timeline, double position);

/**
 * @brief Finds the span of a chapter. It ends where the next one starts, or with the episode for the last one.
 * @param timeline borrowed episode, or `NULL` without one
 * @param number chapter number from one, as returned by assembly_chapter_at()
 * @return the span by value. Its length is zero without a later end. Both fields are zero without that chapter
 */
assembly_span assembly_chapter_span(const assembly_timeline *timeline, int number);

/**
 * @brief Converts a place within a span to seconds of the whole episode.
 * @param span the span by value
 * @param share fraction from zero to one. Values outside stop at the nearer end. NaN means the start
 * @return seconds from the start of the episode, or `span.start` if there is no duration
 */
double assembly_position_in_span(assembly_span span, double share);

/**
 * @brief Measures the way through a span once for both the current step and the next update.
 * @param span the span by value
 * @param position finite seconds from the start of the episode. Positions outside the span stop at the nearer end
 * @param steps number of steps over the whole span, positive for a moving edge or handle, zero for the fraction alone
 * @return progress by value. A nonfinite position or duration gives the same result as an unknown duration
 */
assembly_progress assembly_progress_at(assembly_span span, double position, int steps);

/**
 * @brief When the next second or a visible step first calls for an update. The host runs the clock.
 * @param position finite playback time in seconds, at least zero
 * @param speed positive finite rate of playback, one for a broadcast. Zero while stopped
 * @param chapter progress in the present chapter, zero throughout if it is out of sight
 * @param seek progress on the seek bar, zero throughout if it is out of sight
 * @return seconds to wait at this speed, including a 0.02 second margin, at least 0.05 seconds.
 *         Infinity when time or speed is invalid or playback is stopped
 */
double assembly_next_beat(double position, double speed, assembly_progress chapter, assembly_progress seek);

/**
 * @brief Maps chapter starts strictly inside a span to distinct whole steps in ascending order.
 * @param timeline borrowed episode, or `NULL` without one. Only the start times are read
 * @param span the episode or the sample in seconds, by value
 * @param steps number of steps over the span. Zero or less gives no marks
 * @param marks caller's array of steps from zero to `steps`, or `NULL` to count only. Never retained
 * @param capacity room in `marks` in entries. At most this many are written. Zero or less counts only
 * @return the number needed even if the array is shorter. At most one per chapter and one per step, including both ends.
 *         Zero without chapters or a finite positive duration
 */
int assembly_chapter_marks(const assembly_timeline *timeline, assembly_span span, int steps, int *marks, int capacity);

#endif
