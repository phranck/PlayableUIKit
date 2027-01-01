/**
 * @file surface.h
 * @brief What the files of this module share about the dots of a display.
 */
#ifndef DISPLAYS_SURFACE_H
#define DISPLAYS_SURFACE_H

#include <displays/display.h>

/** @brief A display with its dots. */
struct display {
    uint32_t *dots;            /**< @brief A pixel for each dot, opaque or 0. */
    int columns;               /**< @brief Width in dots. */
    int rows;                  /**< @brief Height in dots. */
    display_phosphor phosphor; /**< @brief Color of the light. */
};

/**
 * @brief The pixel of a dot.
 * @param phosphor color of the light
 * @param tone     its brightness
 * @param strength how much of the tone it has over that of an unlit dot, 0 to 1
 * @return the opaque pixel
 */
uint32_t display_pixel(display_phosphor phosphor, display_tone tone, double strength);

/**
 * @brief The dots of an area that a display has.
 * @param area    the area, which may stick out of the display
 * @param columns width of the display
 * @param rows    height of the display
 * @return what of it lies within the display, with 0 or fewer columns or rows when nothing does
 */
display_area display_area_within(display_area area, int columns, int rows);

/**
 * @brief Gives all dots of a rectangle a pixel.
 * @param shown the display
 * @param area  the rectangle, which may stick out of the display
 * @param pixel the pixel
 */
void display_fill(display *shown, display_area area, uint32_t pixel);

/**
 * @brief Turns a display by a quarter to the right.
 * @param shown the display
 * @return false when memory runs out, and the display is then as it was
 */
bool display_turn(display *shown);

/**
 * @brief Shortens a text to a width like display_text_cut(), into memory of its own.
 * @param text      the text
 * @param columns   the width
 * @param lettering how it looks
 * @param letters   help of the host with letters, or NULL
 * @return the text, which free() releases, or NULL when memory runs out
 */
char *display_text_shortened(const char *text, int columns, display_lettering lettering, const ui_letters *letters);

/**
 * @brief The fewest columns display_draw_analyzer() needs without an inset.
 * @param parted true when left and right stand side by side
 * @return the columns, with at least one bar for each side
 */
int display_analyzer_columns(bool parted);

/**
 * @brief When a picture that runs moves on.
 * @param run     how it moves
 * @param seconds the time since it began, at least 0
 * @return seconds since the beginning, just behind the next step, or infinity for a picture that rests
 */
double display_run_next(display_run run, double seconds);

#endif
