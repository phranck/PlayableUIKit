/**
 * @file analyzer.h
 * @brief How a screen keeps and shows the analyzer in it.
 *
 * Its bars change with every picture of the screen, so they cost only a pixel for each dot. What makes dots of these pixels, the
 * lattice, lies over them and rests.
 */
#ifndef DISPLAYS_ANALYZER_H
#define DISPLAYS_ANALYZER_H

#include "panes.h"
#include <displays/screen.h>

/** @brief Parts of an analyzer. */
#define DISPLAY_ANALYZER_PARTS 3

/** @brief What a screen remembers of its analyzer. 0 throughout before the first one. */
typedef struct {
    display *light;       /**< @brief Its lit dots, or NULL while there is none. */
    display *spare;       /**< @brief Owned dots of the previous picture, reused only while the size stays the same. */
    display_area area;    /**< @brief Where it lies behind the glass. */
    uint32_t bars;        /**< @brief Number of the picture of the lit dots. */
    uint32_t field;       /**< @brief Number of the pictures of the unlit dots and of the lattice. */
    bool dimmed;          /**< @brief Whether its light is weak. */
    ui_moment passage[2]; /**< @brief The moments of `course`. */
    ui_course course;     /**< @brief How its light changes, without a moment while it has always been whole. */
} display_analyzer_memory;

/**
 * @brief Whether an analyzer can be shown.
 * @param analyzer the analyzer
 * @param pane     the glass it lies behind, which fits itself
 * @return false when its levels are missing or have no bands, or its area is too small or not wholly behind the glass
 */
bool display_analyzer_fits(const display_analyzer *analyzer, const display_pane *pane);

/**
 * @brief Draws the bars of an analyzer.
 * @param analyzer the analyzer
 * @param phosphor color of the light
 * @return a display as large as its area, which display_close() releases, or NULL when memory runs out
 */
display *display_analyzer_draw(const display_analyzer *analyzer, display_phosphor phosphor);

/**
 * @brief Draws the next bars without changing the picture on the screen. Reuses the previous buffer when it fits.
 * @param memory what the screen remembers, which gives up any spare buffer
 * @param analyzer the new state, already checked by display_analyzer_fits()
 * @param phosphor color of the light
 * @return the new picture to pass to display_analyzer_take() or release with display_close(), or NULL if memory runs out
 */
display *display_analyzer_next(display_analyzer_memory *memory, const display_analyzer *analyzer, display_phosphor phosphor);

/**
 * @brief Shows a new state of an analyzer.
 * @param memory   what the screen remembers of it
 * @param analyzer the analyzer, or NULL for a screen without one
 * @param light    its bars, which now belong to the memory, or NULL without an analyzer
 * @param time     now
 */
void display_analyzer_take(display_analyzer_memory *memory, const display_analyzer *analyzer, display *light, double time);

/**
 * @brief The parts of an analyzer.
 * @param memory what the screen remembers of it
 * @param pane   the glass it lies behind
 * @param parts  receives up to #DISPLAY_ANALYZER_PARTS of them, from back to front
 * @return their number, 0 without an analyzer
 */
int display_analyzer_parts(const display_analyzer_memory *memory, const display_pane *pane, ui_part *parts);

/**
 * @brief Paints a part of an analyzer.
 * @param memory what the screen remembers of it
 * @param part   one of display_analyzer_parts()
 * @param target its clear picture
 */
void display_analyzer_paint(const display_analyzer_memory *memory, const ui_part *part, ui_target *target);

#endif
