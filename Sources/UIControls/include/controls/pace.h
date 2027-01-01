/**
 * @file pace.h
 * @brief Timing curves shared by the controls and a host that moves whole groups of them.
 */
#ifndef CONTROLS_PACE_H
#define CONTROLS_PACE_H

/** @brief How a passage gets from its beginning to its end. */
typedef enum {
    CONTROL_PACE_EVEN,  /**< @brief Always equally fast. The default. */
    CONTROL_PACE_QUICK, /**< @brief Fast at first, then slower. All changes of a state have it. */
    CONTROL_PACE_SOFT,  /**< @brief Slow at both ends. */
    CONTROL_PACE_GLIDE  /**< @brief Very fast at first and long to its rest. Whatever goes to another place has it. */
} control_pace;

/** @brief Middle control points of a cubic Bézier curve from (0, 0) to (1, 1). Coordinates are fractions from zero to one. */
typedef struct {
    float x1; /**< @brief Share of the time at the first point. */
    float y1; /**< @brief Share of the way at the first point. */
    float x2; /**< @brief Share of the time at the second point. */
    float y2; /**< @brief Share of the way at the second point. */
} control_curve;

/**
 * @brief Gives a host the control points of a passage for native or CSS animation.
 * @param pace one of the four timing curves
 * @return the points by value, #CONTROL_PACE_EVEN for an unknown pace. No resources to release
 */
control_curve control_curve_for(control_pace pace);

#endif
