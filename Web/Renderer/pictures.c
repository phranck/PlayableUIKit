/**
 * @file pictures.c
 * @brief What every page needs besides the kit itself, whichever part of it the page shows.
 */
#include <emscripten/emscripten.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <ui/geometry.h>

/**
 * @brief Divides a color by its opacity. A premultiplied color is never stronger than that, so the quotient fits a byte.
 * @param color premultiplied strength of a channel, not above `alpha`
 * @param alpha the opacity, 1 to 255
 * @return the strength of the channel itself
 */
static uint8_t divided(uint32_t color, uint32_t alpha) { return (uint8_t)((color * UINT8_MAX + alpha / 2U) / alpha); }

/**
 * @brief Turns painted pixels into those of a canvas: RGBA whose colors are not multiplied with their opacity.
 * @param pixels premultiplied BGRA, changed in place
 * @param count  number of pixels
 */
EMSCRIPTEN_KEEPALIVE void page_convert(uint8_t *pixels, size_t count) {
    for (size_t index = 0U; index < count; index++) {
        uint8_t *const pixel = &pixels[index * UI_PIXEL_BYTES];
        const uint8_t blue = pixel[0];
        const uint8_t red = pixel[2];
        const uint8_t alpha = pixel[3];
        const bool plain = alpha == UINT8_MAX || alpha == 0U;
        pixel[0] = plain ? red : divided(red, alpha);
        pixel[1] = plain ? pixel[1] : divided(pixel[1], alpha);
        pixel[2] = plain ? blue : divided(blue, alpha);
    }
}
