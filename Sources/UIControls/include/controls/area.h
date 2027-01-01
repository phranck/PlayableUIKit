/**
 * @file area.h
 * @brief A place that takes a press but shows nothing itself, such as a cover, a line of a display or the bar of an episode.
 *
 * The kind control_area_kind() takes a ::control_area as its state. The surface is as large as the area with #CONTROL_RING_ROOM
 * on every side for its ring. The area lies over what it operates.
 *
 * An area that is slid along only tells where a finger wants to go. The host goes there, and the new place comes back in the next
 * state.
 */
#ifndef CONTROLS_AREA_H
#define CONTROLS_AREA_H

#include <controls/metal.h>
#include <controls/ring.h>
#include <ui/view.h>

/** @brief The parts of an area. */
enum {
    CONTROL_AREA_PLACE = 1, /**< @brief The area. It has no picture. */
    CONTROL_AREA_RING       /**< @brief The ring around it, only while it is focused. */
};

/** @brief The actions of an area. */
enum {
    CONTROL_AREA_PRESSED = 1, /**< @brief The host does what the area is for. Only of a #CONTROL_AREA_ACTS, without a value. */
    CONTROL_AREA_SLID,   /**< @brief A finger that is still down wants the place in ui_action::value, 0 at the left end to 1 at
                              the right one. This and what follows only of a #CONTROL_AREA_SLIDES. */
    CONTROL_AREA_SET,    /**< @brief The finger left it at the place in ui_action::value. */
    CONTROL_AREA_LEFT,   /**< @brief The press was taken away, so everything stays where it was. It has no value. The host
                              learns it only when the system canceled the press. */
    CONTROL_AREA_RAISED, /**< @brief A key or an aid wants the next place to the right. It has no value. */
    CONTROL_AREA_LOWERED /**< @brief The same to the left. */
};

/** @brief What an area is for. */
typedef enum {
    CONTROL_AREA_ACTS,  /**< @brief It does something when it is let go within its place. The default. */
    CONTROL_AREA_SLIDES /**< @brief It chooses a place along its width. */
} control_area_use;

/** @brief State of an area. */
typedef struct {
    control_metal metal;  /**< @brief The metal around it, whose print has the color of its ring. #CONTROL_LIGHT by default. */
    control_area_use use; /**< @brief What it is for. #CONTROL_AREA_ACTS by default. */
    float width;          /**< @brief Width in points, above 0. */
    float height;         /**< @brief Height in points, above 0. */
    float corner;         /**< @brief Radius of its corners in points, which its ring follows. 0, the default, or more. */
    float value;          /**< @brief Where a #CONTROL_AREA_SLIDES is, 0, the default, to 1. Only aids read it. */
    bool locked;          /**< @brief True while it cannot be operated. False by default. */
    bool focused;         /**< @brief True while the keyboard operates it, which a ring shows. False by default. */
} control_area;

/**
 * @brief The kind of an area.
 * @return the kind for ui_view_open()
 */
const ui_kind *control_area_kind(void);

#endif
