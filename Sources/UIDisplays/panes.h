/**
 * @file panes.h
 * @brief What the finished displays of this module share: the glass with its parts, and the dots behind it.
 */
#ifndef DISPLAYS_PANES_H
#define DISPLAYS_PANES_H

#include <displays/pane.h>
#include <kit/kind.h>

/** @brief What a finished display remembers of its glass. 0 throughout before the first state. */
typedef struct {
    display_pane shown; /**< @brief The last glass. */
    display *drawn;     /**< @brief The dots behind it, or NULL before the first state. */
    uint32_t frame;     /**< @brief Number of the pictures of its frame and its shade. */
    uint32_t dots;      /**< @brief Number of the picture of its dots. */
} display_pane_memory;

/**
 * @brief Draws the lines between the dots of a field.
 * @param target  the target, as large as the field
 * @param columns width of the field in dots
 * @param rows    height of the field in dots
 */
void display_draw_lattice(ui_target *target, int columns, int rows);

/**
 * @brief Draws the dark frame of a display with its glass.
 * @param target the target, as large as the display
 * @param corner radius of its corners in points
 */
void display_draw_frame(ui_target *target, float corner);

/**
 * @brief Draws the shade on a display.
 * @param target the target, as large as the display
 * @param corner radius of its corners in points
 */
void display_draw_shade(ui_target *target, float corner);

/**
 * @brief Whether a light has a name.
 * @param phosphor what a host gives
 * @return false for a number that is none of ::display_phosphor
 */
bool display_is_phosphor(display_phosphor phosphor);

/**
 * @brief Whether a pane can be shown.
 * @param pane the pane
 * @return false when its light has no name, a side is out of range or no dot fits
 */
bool display_pane_fits(const display_pane *pane);

/**
 * @brief Where dots lie on the surface of a pane.
 * @param pane the pane
 * @param area the dots, at least one
 * @return their place in points, from the edge of the first one to that of the last one
 */
ui_rect display_pane_place(const display_pane *pane, display_area area);

/**
 * @brief Whether the frame and shade need a new size.
 * @param previous the previous glass, initially zero
 * @param pane   the glass for the next update
 * @return true on the first update or if either side changes
 */
bool display_pane_resized(const display_pane *previous, const display_pane *pane);

/**
 * @brief Shows a new state of a pane.
 * @param memory what it remembers
 * @param pane   the pane
 * @param drawn  its dots, which now belong to the memory
 * @return true when the dots look different
 */
bool display_pane_take(display_pane_memory *memory, const display_pane *pane, display *drawn);

/**
 * @brief A part of a pane.
 * @param memory what the pane remembers
 * @param name   #DISPLAY_PANE_FRAME, #DISPLAY_PANE_DOTS or #DISPLAY_PANE_SHADE
 * @return the part, which presses pass and aids do not notice
 */
ui_part display_pane_part(const display_pane_memory *memory, uint32_t name);

/**
 * @brief Paints a part of a pane.
 * @param memory what the pane remembers
 * @param part   one of display_pane_part()
 * @param target its clear picture
 */
void display_pane_paint(const display_pane_memory *memory, const ui_part *part, ui_target *target);

/**
 * @brief Whether two displays show the same.
 * @param one   a display
 * @param other another one
 * @return true when they have the same size and light, and every dot is the same
 */
bool display_same_dots(const display *one, const display *other);

/**
 * @brief Draws dots without the lines between them. Each reaches to the next one.
 * @param target the target, as large as the dots
 * @param shown  the display they belong to
 * @param area   the dots, all of them within the display
 * @param rest   the pixel of a dot without light, or 0 to leave it clear
 */
void display_pane_draw_light(ui_target *target, const display *shown, display_area area, uint32_t rest);

/**
 * @brief Draws dots with the lines between them.
 * @param target the target, as large as the dots
 * @param shown  the display they belong to
 * @param area   the dots, all of them within the display
 */
void display_pane_draw_dots(ui_target *target, const display *shown, display_area area);

#endif
