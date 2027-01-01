/**
 * @file transition.h
 * @brief How a player changes form, exchanges the banks of episode and broadcast keys and reveals its speakers.
 *
 * A host animates its layers or elements and keeps the outgoing pictures until they have faded.
 * The motion of a group is in addition to the courses of its parts, such as a blinking lamp.
 * All times are in seconds, measured from the beginning of a change.
 */
#ifndef ASSEMBLIES_TRANSITION_H
#define ASSEMBLIES_TRANSITION_H

#include <assemblies/player.h>
#include <controls/pace.h>

/** @brief Which motion a part follows during a change. */
typedef enum {
    ASSEMBLY_AT_ONCE, /**< @brief Take the new place at once. */
    ASSEMBLY_GLIDE,   /**< @brief Travel between the two places along the curve of the transition. */
    ASSEMBLY_FADE,    /**< @brief Stay in place. Fade the old picture out or the new one in. */
    ASSEMBLY_HOP      /**< @brief Fade out, change places while hidden, then fade in. */
} assembly_motion;

/** @brief Times of a change. When seconds is zero there is no animation. */
typedef struct {
    double seconds;      /**< @brief Total duration, also the time to keep the old layers alive. */
    control_curve curve; /**< @brief Curve for parts that glide. Opacity changes linearly. */
    double gone;         /**< @brief Time at which a departing picture disappears. */
    double appear;       /**< @brief Begin fading in the new picture here. */
    double shown;        /**< @brief Time at which the new picture is fully visible. */
    double hop;          /**< @brief Change places here during a hop. */
    double return_at;    /**< @brief Begin fading in a hopping part here. It is fully visible at shown. */
} assembly_transition;

/**
 * @brief Gives a change within the plate its duration, its curve and the times of the fades. On a Mac the plate itself
 * changes form. Touch players exchange complete plates outside this motion.
 * @param before previous player state, borrowed only during this call
 * @param after new player state including the current motion preference, borrowed only during this call
 * @param seconds finite duration of a coordinated plate change, zero for the usual duration. Mode changes have their own
 * @return the timing by value. Zero throughout for NULL, an invalid duration or a change without animation
 */
assembly_transition assembly_player_transition(const assembly_player *before, const assembly_player *after, double seconds);

/**
 * @brief Chooses the motion of a player part by its stable name. Invisible outgoing parts keep their old name.
 * @param before previous state, borrowed only for this call
 * @param after new state, borrowed only for this call
 * @param name the name from ui_view_parts() of the whole player
 * @return the motion, #ASSEMBLY_AT_ONCE for NULL, an unknown member or a change without a motion
 */
assembly_motion assembly_player_motion(const assembly_player *before, const assembly_player *after, uint32_t name);

/** @brief The hint that shows there are more modules. Both offsets go from zero to the peak and back to zero. */
typedef struct {
    double delay;        /**< @brief Time to wait after opening. */
    double seconds;      /**< @brief Duration after the delay. Zero means no hint. */
    double peak;         /**< @brief Fraction of the duration at which both offsets reach their full value. */
    float modules;       /**< @brief Downward offset of the moving modules in points, negative upwards. */
    float slider;        /**< @brief Corresponding offset of the slider in points. */
    control_curve curve; /**< @brief Timing curve for the motion. */
    bool whole;          /**< @brief Apply the curve to the whole motion on a sample page, separately to both legs in the apps. */
} assembly_hint;

/**
 * @brief Gives a column and its slider a short motion on opening. A hand on either cancels both.
 * @param player the borrowed state of the player
 * @param column the borrowed column given by assembly_player_column()
 * @return the offsets and timing by value. Zero throughout for NULL, a column without a track or reduced motion
 */
assembly_hint assembly_speaker_hint(const assembly_player *player, const assembly_column *column);

#endif
