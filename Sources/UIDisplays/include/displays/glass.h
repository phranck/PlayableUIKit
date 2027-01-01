/**
 * @file glass.h
 * @brief What a display is made of besides its lit dots: the lines between them, the glass, its dark frame and the shade on it.
 *
 * A host lays the parts over each other in this order: the frame, the unlit dots as one area in the color of #DISPLAY_GHOST, the
 * picture of display_dots() enlarged without smoothing, the lattice, and the shade. The lattice covers the gaps between the dots,
 * so a new picture costs a pixel for each dot and no drawing.
 *
 * Pictures are premultiplied BGRA without padding, #UI_PIXEL_BYTES per pixel and aligned to them. ui_pixels_of() tells how many
 * pixels a side has.
 */
#ifndef DISPLAYS_GLASS_H
#define DISPLAYS_GLASS_H

#include <displays/display.h>

/** @brief Points from one dot to the next. */
#define DISPLAY_DOT_PITCH 2.0F
/** @brief Side of a dot in points. */
#define DISPLAY_DOT_SIDE 1.5F
/** @brief Points of glass between the edge of a display and its first dot. */
#define DISPLAY_PAD 5.0F
/** @brief Radius of the corners of a display in points. */
#define DISPLAY_CORNER 6.0F
/** @brief Seconds the light of a display takes to pass into another color or brightness. */
#define DISPLAY_GLOW_SECONDS 0.25

/**
 * @brief Length of a field of dots, from the edge of its first dot to that of its last one.
 * @param dots columns or rows
 * @return the length in points
 */
float display_field_length(int dots);

/**
 * @brief Length of a display with its glass.
 * @param dots columns or rows
 * @return the length in points
 */
float display_glass_length(int dots);

/**
 * @brief The mean color of unlit dots with the gaps between them, for a display too small or too much in motion to show its dots.
 * @param phosphor the color of the light
 * @return the color as 0xRRGGBB
 */
uint32_t display_rest_color(display_phosphor phosphor);

/**
 * @brief Paints the lines between the dots of a field. The dots stay clear.
 * @param columns width of the field in dots, at least 1
 * @param rows    height of the field in dots, at least 1
 * @param scale   pixels per point, #UI_COARSEST to #UI_FINEST
 * @param pixels  receives a picture of display_field_length() both ways
 * @return false when `pixels` is NULL, a size is out of range or memory runs out
 */
bool display_paint_lattice(int columns, int rows, float scale, uint8_t *pixels);

/**
 * @brief Paints the dark frame of a display with its glass.
 * @param width  width in points, 1 to #UI_LONGEST
 * @param height height in points, 1 to #UI_LONGEST
 * @param corner radius of its corners in points
 * @param scale  pixels per point, #UI_COARSEST to #UI_FINEST
 * @param pixels receives the picture
 * @return false when `pixels` is NULL, a size is out of range or memory runs out
 */
bool display_paint_frame(float width, float height, float corner, float scale, uint8_t *pixels);

/**
 * @brief Paints the shade that the edge of a recess throws onto the display in it.
 * @param width  width in points, 1 to #UI_LONGEST
 * @param height height in points, 1 to #UI_LONGEST
 * @param corner radius of its corners in points
 * @param scale  pixels per point, #UI_COARSEST to #UI_FINEST
 * @param pixels receives the picture, which is clear where no shade falls
 * @return false when `pixels` is NULL, a size is out of range or memory runs out
 */
bool display_paint_shade(float width, float height, float corner, float scale, uint8_t *pixels);

#endif
