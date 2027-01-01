/**
 * @file pane.h
 * @brief The glass every finished display has: its size, the color of its light, and how many dots lie behind it.
 *
 * `displays/screen.h` shows texts behind it, and `displays/list.h` a list. Its recess in the metal is a ::control_recess, which
 * the host or a compound puts behind it.
 */
#ifndef DISPLAYS_PANE_H
#define DISPLAYS_PANE_H

#include <displays/display.h>
#include <displays/glass.h>

/** @brief The parts every finished display has. Those of its content have higher numbers. */
enum {
    DISPLAY_PANE_FRAME = 1, /**< @brief The dark frame with the glass, as large as the whole. It has the place for aids. */
    DISPLAY_PANE_DOTS,      /**< @brief The dots. */
    DISPLAY_PANE_SHADE      /**< @brief The shade the edge of the recess throws onto everything. */
};

/** @brief The glass of a display. As many whole dots as fit lie in its middle. */
typedef struct {
    display_phosphor phosphor; /**< @brief Color of the light. #DISPLAY_BLUE by default. */
    float width;               /**< @brief Width in points, room for a dot with #DISPLAY_PAD beside it or more. */
    float height;              /**< @brief Height in points, likewise. */
} display_pane;

/**
 * @brief How many columns of dots a pane has.
 * @param pane the pane
 * @return the columns, below 1 for a pane that is too narrow
 */
int display_pane_columns(const display_pane *pane);

/**
 * @brief How many rows of dots a pane has.
 * @param pane the pane
 * @return the rows, below 1 for a pane that is too low
 */
int display_pane_rows(const display_pane *pane);

#endif
