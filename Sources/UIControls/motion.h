/**
 * @file motion.h
 * @brief The passages the courses of the controls consist of.
 */
#ifndef MOTION_H
#define MOTION_H

#include <kit/kind.h>

/** @brief Moments of one passage. More of them look the same, because it is short. */
#define CONTROL_PASSAGE_MOMENTS 9

/** @brief How a passage gets from its beginning to its end. */
typedef enum {
    CONTROL_PACE_EVEN,  /**< @brief Always equally fast. The default. */
    CONTROL_PACE_QUICK, /**< @brief Fast at first, then slower. All changes of a state have it. */
    CONTROL_PACE_SOFT,  /**< @brief Slow at both ends. */
    CONTROL_PACE_GLIDE  /**< @brief Very fast at first and long to its rest. Whatever goes to another place has it. */
} control_pace;

/** @brief A passage from one moment to another. */
typedef struct {
    ui_moment from;    /**< @brief Where the part is at its beginning, and when that is. */
    ui_moment to;      /**< @brief The same for its end, not before `from`. */
    control_pace pace; /**< @brief How it gets there. #CONTROL_PACE_EVEN by default. */
} control_passage;

/**
 * @brief A moment in which a part rests at its place.
 * @param at      seconds since the start of the course
 * @param opacity its opacity, 0 to 1
 * @return the moment
 */
ui_moment control_moment(double at, float opacity);

/**
 * @brief Writes the moments of a passage.
 * @param passage the passage
 * @param moments receives #CONTROL_PASSAGE_MOMENTS of them, the first one at the beginning and the last one at the end
 */
void control_passage_moments(const control_passage *passage, ui_moment *moments);

#endif
