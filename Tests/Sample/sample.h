/**
 * @file sample.h
 * @brief The invented book all tests of the renderer paint, in C and in Objective-C. `Web/Tests/renderer.test.js` describes the
 * same.
 */
#ifndef SAMPLE_H
#define SAMPLE_H

#include <books/book.h>
#include <stdlib.h>

/** @brief Side of the squares in the cover, in pixels. */
#define SAMPLE_SQUARE 20
/** @brief Side of the cover of the recorded pictures, in pixels. */
#define SAMPLE_COVER 300

/**
 * @brief The book.
 * @param binding number of its binding, or 0 when its identifier decides
 * @return the book, whose strings are constant
 */
static inline book_info sample_book(int binding) {
    return (book_info){
        .id = "917393e3-1b1e-5cef-ace4-edaa54e1f810",
        .title = "Kunst der Unvernunft",
        .text = "Hier steht, worum es in diesem Podcast geht. Jede Woche erscheint eine neue Folge.",
        .color = 0x7B8D53,
        .ink = 0xFFFFFF,
        .binding = binding,
        .wear = 37.0F,
    };
}

/**
 * @brief Gives the following books a cover with a different color at every place.
 * @param width  width in pixels, at least 1
 * @param height height in pixels, at least 1
 * @return as book_use_cover(), or false when memory runs out
 */
static inline bool sample_use_cover(int width, int height) {
    uint8_t *pixels = malloc((size_t)width * (size_t)height * UI_PIXEL_BYTES);
    if (pixels == NULL) {
        return false;
    }
    uint8_t *pixel = pixels;
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++, pixel += UI_PIXEL_BYTES) {
            pixel[0] = (uint8_t)(x * UINT8_MAX / width);
            pixel[1] = (uint8_t)(y * UINT8_MAX / height);
            pixel[2] = (uint8_t)((x / SAMPLE_SQUARE + y / SAMPLE_SQUARE) % 2 * 200);
            pixel[3] = UINT8_MAX;
        }
    }
    const bool used = book_use_cover(pixels, width, height);
    free(pixels);
    return used;
}

#endif
