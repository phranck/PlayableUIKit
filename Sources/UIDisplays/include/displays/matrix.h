/**
 * @file matrix.h
 * @brief A square color picture on a display of 45 by 45 dots.
 */
#ifndef DISPLAYS_MATRIX_H
#define DISPLAYS_MATRIX_H

#include <stdbool.h>
#include <ui/geometry.h>
#include <ui/picture.h>

/** @brief Width and height of the painted picture in pixels, including a one-pixel margin. */
#define DISPLAY_MATRIX_SIDE 136
/** @brief Bytes the host provides for the painted picture. */
#define DISPLAY_MATRIX_BYTES ((size_t)DISPLAY_MATRIX_SIDE * DISPLAY_MATRIX_SIDE * UI_PIXEL_BYTES)

/**
 * @brief Paints the inside of a color display. Call once per image and keep the result while the image stays the same.
 *
 * Each dot takes the mean of its part of the source, including fractions of pixels. Dots measure two pixels on each side.
 * The one-pixel gaps pick up 56% of the neighboring light. The picture includes the reflection and edge shadow.
 * Clip it to the existing frame at a corner radius of 10 pixels. At two pixels per point it fills a 68-point square.
 * For other scales resize the finished picture. Keep the source for full resolution.
 *
 * @param source       square image in premultiplied sRGB BGRA, top row first, without padding. Transparency shows black.
 * @param source_bytes available bytes, at least `side * side * UI_PIXEL_BYTES`
 * @param side         width and height in pixels, from 1 to #UI_PICTURE_LONGEST
 * @param pixels       receives an opaque square of #DISPLAY_MATRIX_SIDE pixels per side in the same format
 * @param room         available output bytes, at least #DISPLAY_MATRIX_BYTES
 * @return true on success. A null pointer, invalid side or short buffer returns false and leaves the output untouched.
 *         The caller owns both buffers. The function retains neither.
 */
bool display_paint_color_matrix(const uint8_t *source, size_t source_bytes, int side, uint8_t *pixels, size_t room);

#endif
