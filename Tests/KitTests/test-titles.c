/**
 * @file test-titles.c
 * @brief The parts of a title on a spine that no font or no count allows.
 */
#include "../Sample/sample.h"
#include "check.h"
#include <kit/number.h>
#include <string.h>

/** @brief Size of the spines in points and pixels. */
enum { WIDE = 58, HIGH = 560 };
/** @brief A binding whose title stands on the plain color of the book. */
enum { PLAIN = 8 };
/** @brief Colors as 0xRRGGBB. */
enum { NIGHT = 0x10222E, WHITE = 0xFFFFFF };

/** @brief Two spines to compare. Only one thread runs these tests. */
static uint32_t spines[2][HIGH * WIDE];

/**
 * @brief Whether two books have the same spine, painted with one pixel per point.
 * @param one   a book
 * @param other another one
 * @return true when no pixel differs
 */
static bool look_alike(const book_info *one, const book_info *other) {
    const book_info *const books[2] = {one, other};
    for (int index = 0; index < 2; index++) {
        CHECK(book_paint_spine(books[index], (float)WIDE, (float)HIGH, 1.0F, (uint8_t *)spines[index]), "spine %d was refused",
              index);
    }
    return memcmp(spines[0], spines[1], sizeof spines[0]) == 0;
}

/** @brief A number no font has and a count nobody can have leave the title as the binding sets it. */
static void impossible_parts_are_passed_over(void) {
    const book_part part = {"Kunst", BOOK_TITLE_FONTS + 1, WHITE};
    book_info usual = sample_book(PLAIN);
    usual.title = "Kunst";
    usual.color = NIGHT;
    usual.ink = WHITE;
    book_info book = usual;
    book.parts = &part;
    book.part_count = 1;
    CHECK(look_alike(&book, &usual), "a number without a font");
    const int counts[] = {-1, 0, BOOK_PARTS + 1};
    for (int index = 0; index < UI_COUNT(counts); index++) {
        book.part_count = counts[index];
        CHECK(look_alike(&book, &usual), "%d parts", counts[index]);
    }
}

void test_titles(void) { impossible_parts_are_passed_over(); }
