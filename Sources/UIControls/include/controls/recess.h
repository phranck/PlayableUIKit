/**
 * @file recess.h
 * @brief A recess in the metal: the dark slot keys or a picture lie in, the bright wall around a display, the seam around tiles,
 * or the hollow a text stands in.
 *
 * The kind control_recess_kind() takes a ::control_recess as its state. The surface is as large as what lies in the recess with
 * #CONTROL_RECESS_ROOM on every side for the wall, so a host puts the middle of the surface where the middle of that is. A recess
 * lies behind it, and nobody can operate it.
 */
#ifndef CONTROLS_RECESS_H
#define CONTROLS_RECESS_H

#include <controls/metal.h>
#include <ui/view.h>

/** @brief Points around what lies in a recess, for its wall and the light on its lower edge. */
#define CONTROL_RECESS_ROOM 3.0F
/** @brief Points between two keys that lie in one slot side by side. The dark wall around them is as wide. */
#define CONTROL_RECESS_GAP 2.0F
/** @brief Width of the seam around what is let into the metal, and between two tiles or flat keys, in points. */
#define CONTROL_SEAM 1.5F

/** @brief The part of a recess. */
enum {
    CONTROL_RECESS_WALL = 1 /**< @brief The recess with its wall. What lies in it covers its middle. */
};

/** @brief How a recess is made. */
typedef enum {
    CONTROL_SLOT,           /**< @brief Deep and dark on every metal, for keys and pictures. The default. */
    CONTROL_DISPLAY_RECESS, /**< @brief A narrow wall that catches light at the bottom, for the glass of a display. */
    CONTROL_SEAMED_RECESS,  /**< @brief A seam as wide as #CONTROL_SEAM, for tiles, flat keys and a glass beside them. Its color
                                 shows between them. */
    CONTROL_WRITING_RECESS, /**< @brief A shade darker than the metal, for a text somebody writes. */
    CONTROL_READING_RECESS  /**< @brief Hardly darker than the metal, for a longer text to read. */
} control_recess_form;

/** @brief State of a recess. */
typedef struct {
    control_metal metal;      /**< @brief The metal it lies in. #CONTROL_LIGHT by default. */
    control_recess_form form; /**< @brief How it is made. #CONTROL_SLOT by default. */
    float width;              /**< @brief Width of what lies in it in points, above 0. */
    float height;             /**< @brief Its height in points, above 0. */
    float corner;             /**< @brief Radius of its corners in points, 0, the default, or more. */
    bool active; /**< @brief True while somebody writes in a #CONTROL_WRITING_RECESS, which a red seam shows. Not read
                      for the others. False by default. */
} control_recess;

/**
 * @brief The kind of a recess.
 * @return the kind for ui_view_open()
 */
const ui_kind *control_recess_kind(void);

#endif
