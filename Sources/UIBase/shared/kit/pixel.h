/**
 * @file pixel.h
 * @brief Reads, writes and blends single pixels. Every pixel of every picture passes here, so all of it is compiled in place.
 */
#ifndef KIT_PIXEL_H
#define KIT_PIXEL_H

#include <kit/color.h>
#include <string.h>

/** @brief Opacity, 0 to 255, below which a color leaves no trace. */
#define UI_PIXEL_CLEAR 0.25F
/** @brief Strongest value of a component. */
#define UI_PIXEL_FULL 255.0F

/** @brief The four components of a premultiplied color, 0 to 255 in the order of memory: blue, green, red, opacity. */
typedef float ui_pixel __attribute__((ext_vector_type(4)));
/** @brief The same as bytes. */
typedef uint8_t ui_pixel_bytes __attribute__((ext_vector_type(4)));

/**
 * @brief Reads a pixel.
 * @param from its four bytes
 * @return the pixel
 */
static inline ui_pixel ui_pixel_load(const void *from) {
    ui_pixel_bytes bytes;
    memcpy(&bytes, from, sizeof bytes);
    return __builtin_convertvector(bytes, ui_pixel);
}

/**
 * @brief Writes a pixel, rounded.
 * @param to    receives its four bytes
 * @param pixel the pixel, every component 0 to 255
 */
static inline void ui_pixel_store(void *to, ui_pixel pixel) {
    const ui_pixel_bytes bytes = __builtin_convertvector(pixel + 0.5F, ui_pixel_bytes);
    memcpy(to, &bytes, sizeof bytes);
}

/**
 * @brief Puts a pixel over another one.
 * @param onto  the pixel below, which is replaced
 * @param pixel the pixel above
 */
static inline void ui_pixel_blend(void *onto, ui_pixel pixel) {
    if (pixel.w >= UI_PIXEL_CLEAR) {
        ui_pixel_store(onto, pixel + ui_pixel_load(onto) * (1.0F - pixel.w / UI_PIXEL_FULL));
    }
}

/**
 * @brief A color as a pixel.
 * @param color the color
 * @return the pixel, multiplied with the opacity of the color
 */
static inline ui_pixel ui_pixel_of(ui_color color) {
    return (ui_pixel){color.b, color.g, color.r, 1.0F} * (color.a * UI_PIXEL_FULL);
}

#endif
