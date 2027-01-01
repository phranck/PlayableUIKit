/**
 * @file plate.h
 * @brief The metal everything else lies in: a plate with its grain, a raised edge around it and the shadow below it.
 *
 * The kind control_plate_kind() takes a ::control_plate as its state. The surface is as large as the plate with
 * #CONTROL_PLATE_ROOM on every side for its shadow. A host shows what lies in the metal in front of #CONTROL_PLATE_METAL, and
 * #CONTROL_PLATE_EDGE in front of that where something reaches to the edge. Nobody can operate a plate.
 */
#ifndef CONTROLS_PLATE_H
#define CONTROLS_PLATE_H

#include <controls/metal.h>
#include <ui/view.h>

/** @brief Points around a plate for its shadow. */
#define CONTROL_PLATE_ROOM 56.0F
/**
 * @brief Blur of the shadow of a #CONTROL_PLATE_NEAR in points, twice the standard deviation. A host that lets its system throw
 * this shadow takes both numbers from here.
 */
#define CONTROL_PLATE_NEAR_BLUR 9.0F
/** @brief Opacity of that shadow. */
#define CONTROL_PLATE_NEAR_SHADE 0.4F

/** @brief The parts of a plate. */
enum {
    CONTROL_PLATE_SHADOW = 1, /**< @brief The shadow it throws, unless it lies flat. */
    CONTROL_PLATE_METAL,      /**< @brief The metal with its grain. */
    CONTROL_PLATE_EDGE        /**< @brief The raised edge around it, clear in the middle, only when it has one. */
};

/** @brief How far a plate is above what lies behind it. */
typedef enum {
    CONTROL_PLATE_FLAT, /**< @brief It throws no shadow. The default. */
    CONTROL_PLATE_NEAR, /**< @brief A narrow shadow on all sides, for a plate at the edge of a screen. */
    CONTROL_PLATE_HIGH  /**< @brief A wide shadow that falls downwards, for a plate that floats. */
} control_plate_lift;

/** @brief State of a plate. */
typedef struct {
    control_metal metal;     /**< @brief How bright it is. #CONTROL_LIGHT by default. */
    control_plate_lift lift; /**< @brief How far it is above the ground. #CONTROL_PLATE_FLAT by default. */
    float width;             /**< @brief Width in points, above 0. */
    float height;            /**< @brief Height in points, above 0. */
    float corner;            /**< @brief Radius of its corners in points, 0, the default, or more. */
    bool edged;              /**< @brief True for a raised edge around it. False by default. */
} control_plate;

/**
 * @brief The kind of a plate.
 * @return the kind for ui_view_open()
 */
const ui_kind *control_plate_kind(void);

#endif
