/**
 * @file test-pixels.c
 * @brief Every binding, front and title font consists of the recorded pixels.
 */
#include "../Sample/checksum.h"
#include "../Sample/sample.h"
#include "check.h"
#include "recording.h"
#include <inttypes.h>
#include <kit/number.h>
#include <stdlib.h>

/** @brief Pixels per point of the recorded pictures. */
#define SCALE 2.0F
/** @brief Room for the largest recorded picture, a front of 580 by 560 points. */
#define ROOM (1160U * 1120U * 4U)
/** @brief A binding every title font fits on, and a dark ground, because a title that stands out weakly refuses thinner fonts. */
enum { TITLE_BINDING = 8, TITLE_GROUND = 0x10222E };

/** @brief Sizes of a recorded book in points. */
typedef struct {
    float spine;  /**< @brief Width of the spine. */
    float front;  /**< @brief Width of the front. */
    float height; /**< @brief Height of both. */
} size_of_book;

/** @brief Memory for one picture. Only one thread runs these tests. */
static _Alignas(uint32_t) uint8_t pixels[ROOM];

/**
 * @brief Continues a checksum with the picture painted last.
 * @param sum    the checksum so far
 * @param width  width of the picture in points
 * @param height height of the picture in points
 * @return the checksum after it
 */
static uint64_t with_picture(uint64_t sum, float width, float height) {
    return checksum(sum, pixels, (size_t)ui_pixels_of(width, SCALE) * (size_t)ui_pixels_of(height, SCALE) * UI_PIXEL_BYTES);
}

/**
 * @brief Checksum of a spine.
 * @param book   the book
 * @param width  its width in points
 * @param height its height in points
 * @return the checksum
 */
static uint64_t spine_sum(const book_info *book, float width, float height) {
    CHECK(book_paint_spine(book, width, height, SCALE, pixels), "binding %d: no spine", book->binding);
    return with_picture(CHECKSUM_START, width, height);
}

/**
 * @brief Checksum over spine, front and description.
 * @param book the book
 * @param size its sizes
 * @return the checksum
 */
static uint64_t book_sum(const book_info *book, size_of_book size) {
    book_layout layout = {0};
    uint64_t sum = spine_sum(book, size.spine, size.height);
    CHECK(book_paint_front(book, size.front, size.height, SCALE, BOOK_BUTTON_HEIGHT, &layout, pixels), "binding %d: no front",
          book->binding);
    sum = with_picture(sum, size.front, size.height);
    if (layout.text.h > 0.0F) {
        CHECK(book_paint_text(book, layout.text.w, layout.text_height, SCALE, pixels), "binding %d: no description",
              book->binding);
        sum = with_picture(sum, layout.text.w, layout.text_height);
    }
    return sum;
}

/** @brief Compares every binding. */
static void every_binding(void) {
    int row = 0;
    for (int binding = 1; binding <= BOOK_BINDINGS; binding++) {
        if (!book_is_binding(binding)) {
            continue;
        }
        const book_info book = sample_book(binding);
        const uint64_t large = book_sum(&book, (size_of_book){58.0F, 403.0F, 560.0F});
        const uint64_t small = book_sum(&book, (size_of_book){24.0F, 180.0F, 250.0F});
        const recorded_binding expected = row < UI_COUNT(RECORDED_BINDINGS) ? RECORDED_BINDINGS[row] : (recorded_binding){0};
        row++;
        CHECK(binding == expected.binding && large == expected.large && small == expected.small,
              "{%d, 0x%016" PRIX64 ", 0x%016" PRIX64 "},", binding, large, small);
    }
    CHECK(row == UI_COUNT(RECORDED_BINDINGS), "%d bindings", row);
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
 * @brief Compares every front.
 * @param wide     true for the ones with a sheet
 * @param recorded their recording, #BOOK_FRONTS entries
 */
static void every_front(bool wide, const recorded_front *recorded) {
    const size_of_book size = {58.0F, wide ? 580.0F : 403.0F, 560.0F};
    for (int front = 0; front < BOOK_FRONTS; front++) {
        char id[BOOK_ID_BYTES] = "";
        identifier_for(front, id);
        book_info book = sample_book(0);
        book.id = id;
        book.contents = wide;
        book.paper = 0xFFFFFF;
        const uint64_t medium = book_sum(&book, size);
        book.color = 0xF3ECDA;
        book.ink = 0x1A1712;
        const uint64_t pale = book_sum(&book, size);
        CHECK(medium == recorded[front].medium && pale == recorded[front].pale,
              "wide %d, front %d: {0x%016" PRIX64 ", 0x%016" PRIX64 "},", wide, front, medium, pale);
    }
}

/** @brief Compares a spine in every title font. */
static void every_title_font(void) {
    CHECK(BOOK_TITLE_FONTS == UI_COUNT(RECORDED_TITLE_FONTS), "%d fonts", BOOK_TITLE_FONTS);
    for (int number = 1; number <= BOOK_TITLE_FONTS; number++) {
        book_info book = sample_book(TITLE_BINDING);
        book.color = TITLE_GROUND;
        book.title_font = number;
        const uint64_t sum = spine_sum(&book, 58.0F, 560.0F);
        CHECK(sum == RECORDED_TITLE_FONTS[number - 1], "%d: 0x%016" PRIX64 ",", number, sum);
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
    every_binding();
    every_front(false, RECORDED_FRONTS);
    every_front(true, RECORDED_WIDE_FRONTS);
    every_title_font();
}
