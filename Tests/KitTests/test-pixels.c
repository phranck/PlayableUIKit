/**
 * @file test-pixels.c
 * @brief Every binding, front and title font can be painted, and no picture needs more memory than it says.
 */
#include "../Sample/sample.h"
#include "check.h"
#include <stdlib.h>

/** @brief Pixels per point in these tests. */
#define SCALE 2.0F
/** @brief A binding every title font fits on, and a dark ground, because a title that stands out weakly refuses thinner fonts. */
enum { TITLE_BINDING = 8, TITLE_GROUND = 0x10222E };

/** @brief Sizes of a book in points. */
typedef struct {
    float spine;  /**< @brief Width of the spine. */
    float front;  /**< @brief Width of the front. */
    float height; /**< @brief Height of both. */
} size_of_book;

/**
 * @brief Memory with exactly the bytes of a picture, so that the sanitizers notice each byte beside it.
 * @param width  width of the picture in points
 * @param height height of the picture in points
 * @return the memory, which free() releases. Missing memory ends the tests
 */
static uint8_t *room_for(float width, float height) {
    const size_t bytes = (size_t)ui_pixels_of(width, SCALE) * (size_t)ui_pixels_of(height, SCALE) * UI_PIXEL_BYTES;
    uint8_t *const pixels = bytes > 0U ? malloc(bytes) : NULL;
    if (pixels == NULL) {
        (void)fprintf(stderr, "error: There is no memory for %g x %g points.\n", (double)width, (double)height);
        exit(EXIT_FAILURE);
    }
    return pixels;
}

/**
 * @brief Paints a spine.
 * @param book   the book
 * @param width  its width in points
 * @param height its height in points
 */
static void paint_spine(const book_info *book, float width, float height) {
    uint8_t *const pixels = room_for(width, height);
    CHECK(book_paint_spine(book, width, height, SCALE, pixels), "spine %d, font %d", book->binding, book->title_font);
    free(pixels);
}

/**
 * @brief Paints spine, front and description.
 * @param book the book
 * @param size its sizes
 */
static void paint_book(const book_info *book, size_of_book size) {
    paint_spine(book, size.spine, size.height);
    book_layout layout = {0};
    uint8_t *const front = room_for(size.front, size.height);
    CHECK(book_paint_front(book, size.front, size.height, SCALE, BOOK_BUTTON_HEIGHT, &layout, front), "front %s", book->id);
    free(front);
    if (layout.text.h > 0.0F) {
        uint8_t *const text = room_for(layout.text.w, layout.text_height);
        CHECK(book_paint_text(book, layout.text.w, layout.text_height, SCALE, text), "description of %s", book->id);
        free(text);
    }
}

/**
 * @brief Finds an identifier whose book has a front.
 * @param front one of #book_front
 * @param id    receives the identifier
 */
static void identifier_for(int front, char id[BOOK_ID_BYTES]) {
    int number = 0;
    do {
        char address[64];
        const int length = snprintf(address, sizeof address, "podcast.example/%d/feed", number++);
        CHECK(length > 0 && book_permanent_id(address, id), "no identifier");
    } while ((int)book_front_of(id) != front);
}

/**
 * @brief Paints every front, in a medium color and in a pale one.
 * @param wide true for the ones with a sheet
 */
static void paint_fronts(bool wide) {
    const size_of_book size = {58.0F, wide ? 580.0F : 403.0F, 560.0F};
    for (int front = 0; front < BOOK_FRONTS; front++) {
        char id[BOOK_ID_BYTES] = "";
        identifier_for(front, id);
        book_info book = sample_book(0);
        book.id = id;
        book.contents = wide;
        book.paper = 0xFFFFFF;
        paint_book(&book, size);
        book.color = 0xF3ECDA;
        book.ink = 0x1A1712;
        paint_book(&book, size);
    }
}

/** @brief Every binding in two sizes, every front with and without a sheet, and every title font can be painted. */
static void every_book_can_be_painted(void) {
    for (int binding = 1; binding <= BOOK_BINDINGS; binding++) {
        if (book_is_binding(binding)) {
            const book_info book = sample_book(binding);
            paint_book(&book, (size_of_book){58.0F, 403.0F, 560.0F});
            paint_book(&book, (size_of_book){24.0F, 180.0F, 250.0F});
        }
    }
    paint_fronts(false);
    paint_fronts(true);
    for (int number = 1; number <= BOOK_TITLE_FONTS; number++) {
        book_info book = sample_book(TITLE_BINDING);
        book.color = TITLE_GROUND;
        book.title_font = number;
        paint_spine(&book, 58.0F, 560.0F);
    }
}

void test_pixels(const char *assets) {
    for (int index = 0; index < BOOK_ASSET_COUNT; index++) {
        size_t size = 0U;
        const char *name = book_asset_file((book_asset)index);
        unsigned char *bytes = read_file(assets, name, &size);
        CHECK(book_load((book_asset)index, bytes, size), "%s was refused", name);
        free(bytes);
    }
    CHECK(sample_use_cover(SAMPLE_COVER, SAMPLE_COVER), "the cover was refused");
    every_book_can_be_painted();
}
