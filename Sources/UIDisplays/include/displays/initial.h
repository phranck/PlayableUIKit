/**
 * @file initial.h
 * @brief A letter in dots that stands for a cover, for a podcast whose picture is missing.
 *
 * The kind display_initial_kind() takes a ::display_initial as its state. The surface is exactly as large as the picture. Its
 * dots are those of a display, but it has no glass and no frame.
 */
#ifndef DISPLAYS_INITIAL_H
#define DISPLAYS_INITIAL_H

#include <displays/display.h>

/** @brief The part of an initial. */
enum {
    DISPLAY_INITIAL_FACE = 1 /**< @brief The dots with the letter. */
};

/** @brief State of an initial. */
typedef struct {
    const char *text;          /**< @brief The letter as the host wants it to be seen, or an empty text for dots without light. */
    display_phosphor phosphor; /**< @brief Color of its light. #DISPLAY_BLUE by default. */
    float side;                /**< @brief Width and height in points, above 0. With an odd one the last dots are cut. */
    float corner;              /**< @brief Radius of its corners in points, 0, the default, or more. */
} display_initial;

/**
 * @brief The kind of an initial.
 * @return the kind for ui_view_open()
 */
const ui_kind *display_initial_kind(void);

#endif
