/**
 * @file geometry.h
 * @brief Places and sizes, as hosts and all modules of the kit exchange them.
 *
 * Lengths are points, apart from those of a ::ui_pixel_area, which are whole pixels. They count from the upper left corner of the
 * surface or the picture they belong to, to the right and downwards.
 */
#ifndef UI_GEOMETRY_H
#define UI_GEOMETRY_H

/** @brief Longest side of anything the kit paints, in points. The shortest one is a single point. */
#define UI_LONGEST 4096.0F
/** @brief Least pixels per point. */
#define UI_COARSEST 0.5F
/** @brief Most pixels per point. */
#define UI_FINEST 4.0F

/** @brief Bytes of a pixel in every picture: blue, green, red and opacity. */
#define UI_PIXEL_BYTES 4U

/** @brief A place in points. */
typedef struct {
    float x; /**< @brief Distance from the left edge of the surface. Any finite number, 0 by default. */
    float y; /**< @brief Distance from the upper edge of the surface. Any finite number, 0 by default. */
} ui_point;

/** @brief A rectangle in points. */
typedef struct {
    float x; /**< @brief Distance of the left edge from the left edge of the surface. Any finite number, 0 by default. */
    float y; /**< @brief Distance of the upper edge from the upper edge of the surface. Any finite number, 0 by default. */
    float w; /**< @brief Width, 0 by default. A rectangle without a width is empty. */
    float h; /**< @brief Height, 0 by default. A rectangle without a height is empty. */
} ui_rect;

/** @brief An area of a picture in pixels. */
typedef struct {
    int x; /**< @brief Its left column, 0 by default. */
    int y; /**< @brief Its upper row, 0 by default. */
    int w; /**< @brief Its width, 0 by default. An area without a width is empty. */
    int h; /**< @brief Its height, 0 by default. An area without a height is empty. */
} ui_pixel_area;

/**
 * @brief How many pixels a side of a picture has. Whoever provides memory for a picture asks this function, so nobody rounds in
 * another way than the kit.
 * @param points length of the side, 1 to #UI_LONGEST
 * @param scale  pixels per point, #UI_COARSEST to #UI_FINEST
 * @return the number of whole pixels, halves rounded upwards, or 0 when a value is out of range or no number
 */
int ui_pixels_of(float points, float scale);

#endif
