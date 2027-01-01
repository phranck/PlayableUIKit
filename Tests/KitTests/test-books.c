/**
 * @file test-books.c
 * @brief The room buttons get on a front, and the way of a book out of the shelf.
 */
#include "../../Sources/UIBooks/buttons.h"
#include "../Sample/checksum.h"
#include "../Sample/sample.h"
#include "check.h"
#include "recording.h"
#include <inttypes.h>
#include <kit/number.h>

/** @brief Most buttons of a test. */
#define MOST 6

/** @brief Words for as many buttons, before and after pressing. */
static const char *const LABELS[2 * MOST] = {"Subscribe", "Subscribed", "Listen live", "Pause", "Put in Shelf", "In Shelf",
                                             "Share",     "Share",      "Download",    "Done",  "Website",      "Website"};

/** @brief A row has the height of a button. Where the room is too narrow, the front gives the buttons more. */
static void buttons_get_the_height_they_need(void) {
    book_button buttons[MOST];
    float height = 0.0F;
    const book_info book = sample_book(8);
    CHECK(book_fit_buttons(&book, 580.0F, 892.0F, LABELS, 1, &height, buttons) == BOOK_ROW_FITS, "one button does not fit");
    CHECK(height == BOOK_BUTTON_HEIGHT, "%g points for one row", (double)height);
    CHECK(book_fit_buttons(&book, 403.0F, 560.0F, LABELS, MOST, &height, buttons) == BOOK_ROW_FITS, "six buttons do not fit");
    CHECK(height > 2.0F * BOOK_BUTTON_HEIGHT, "%g points for several rows", (double)height);
}

/** @brief The buttons stand where the painted front keeps the room for them. */
static void buttons_stand_where_the_front_has_room(void) {
    const book_info book = sample_book(8);
    book_button buttons[MOST];
    float height = 0.0F;
    CHECK(book_fit_buttons(&book, 403.0F, 560.0F, LABELS, MOST, &height, buttons) == BOOK_ROW_FITS, "six buttons do not fit");
    static _Alignas(uint32_t) uint8_t pixels[403 * 560 * UI_PIXEL_BYTES];
    book_layout layout = {0};
    book_button again[MOST];
    CHECK(book_paint_front(&book, 403.0F, 560.0F, 1.0F, height, &layout, pixels), "the front was refused");
    CHECK(book_place_buttons(&layout, false, LABELS, MOST, again) == BOOK_ROW_FITS, "the front has less room");
    for (int index = 0; index < MOST; index++) {
        CHECK(again[index].box.x == buttons[index].box.x && again[index].box.y == buttons[index].box.y, "button %d moved", index);
    }
}

/** @brief The row of a compact front is as low as its buttons. */
static void a_compact_front_has_a_low_row(void) {
    book_button buttons[MOST];
    float height = 0.0F;
    book_info book = sample_book(8);
    book.contents = true;
    book.compact = true;
    CHECK(book_fit_buttons(&book, 458.0F, 428.0F, LABELS, 1, &height, buttons) == BOOK_ROW_FITS, "a compact front has no room");
    CHECK(height == BOOK_SMALL_BUTTON_HEIGHT, "%g points on a compact front", (double)height);
}

/** @brief What low buttons change on a front. */
typedef struct {
    bool compact;   /**< @brief Whether the front is compact. */
    float usual;    /**< @brief Height of its usual buttons. */
    float low;      /**< @brief Height of its low buttons. */
    float narrower; /**< @brief How much narrower a low button with words is. */
} lowered;

/**
 * @brief Places a button with words and a round one for a sign, and checks their height.
 * @param book     the book
 * @param expected the height they should have
 * @param buttons  receives both
 */
static void place_two(const book_info *book, float expected, book_button buttons[2]) {
    static const char *const labels[] = {"Listen", "Pause", "", ""};
    float height = 0.0F;
    CHECK(book_fit_buttons(book, 580.0F, 700.0F, labels, 2, &height, buttons) == BOOK_ROW_FITS, "two buttons do not fit");
    CHECK(height == expected && buttons[1].box.w == expected, "%g points instead of %g", (double)height, (double)expected);
}

/** @brief A host with a pointer gets lower buttons with less room beside their words, and every other host the usual ones. */
static void a_host_may_ask_for_low_buttons(void) {
    static const lowered fronts[] = {{false, BOOK_BUTTON_HEIGHT, BOOK_LOW_BUTTON_HEIGHT, 8.0F},
                                     {true, BOOK_SMALL_BUTTON_HEIGHT, BOOK_LOW_SMALL_BUTTON_HEIGHT, 4.0F}};
    for (int index = 0; index < UI_COUNT(fronts); index++) {
        book_info book = sample_book(8);
        book.contents = true;
        book.compact = fronts[index].compact;
        book_button usual[2];
        book_button low[2];
        place_two(&book, fronts[index].usual, usual);
        book.low_buttons = true;
        place_two(&book, fronts[index].low, low);
        const ui_rect before = usual[0].box;
        const ui_rect after = low[0].box;
        CHECK(before.w - after.w == fronts[index].narrower, "%g and %g points wide", (double)before.w, (double)after.w);
        CHECK(before.y + before.h == after.y + after.h, "front %d: the lower edge moved", index);
    }
}

/** @brief Buttons without enough room are placed all the same, and a front without buttons keeps a row. */
static void buttons_without_room_are_reported(void) {
    book_button buttons[MOST];
    float height = 0.0F;
    const book_info book = sample_book(8);
    CHECK(book_fit_buttons(&book, 110.0F, 250.0F, LABELS, 2, &height, buttons) == BOOK_ROW_TOO_LARGE, "too narrow a front");
    CHECK(height >= BOOK_BUTTON_HEIGHT && height <= 250.0F, "%g points", (double)height);
    CHECK(book_fit_buttons(&book, 110.0F, 250.0F, LABELS, MOST, &height, buttons) == BOOK_ROW_TOO_LARGE && height <= 250.0F,
          "%g points for too many rows", (double)height);
    CHECK(book_fit_buttons(&book, 403.0F, 560.0F, NULL, 0, &height, NULL) == BOOK_ROW_FITS && height == BOOK_BUTTON_HEIGHT,
          "%g points without buttons", (double)height);
    CHECK(book_fit_buttons(&book, 403.0F, 20.0F, NULL, 0, &height, NULL) == BOOK_ROW_TOO_LARGE, "a front lower than a row");
    CHECK(book_fit_buttons(&book, 403.0F, 20.0F, LABELS, 1, &height, buttons) == BOOK_ROW_TOO_LARGE,
          "a button higher than its front");
}

/** @brief A size nobody can paint and a book without a title are refused. */
static void buttons_on_no_front_are_refused(void) {
    book_button buttons[MOST];
    float height = 1.0F;
    book_info book = sample_book(8);
    CHECK(book_fit_buttons(&book, NAN, 560.0F, LABELS, 1, &height, buttons) == BOOK_ROW_FAILED && height == 0.0F, "no width");
    book.title = NULL;
    CHECK(book_fit_buttons(&book, 403.0F, 560.0F, LABELS, 1, &height, buttons) == BOOK_ROW_FAILED, "a book without a title");
}

/** @brief The way starts in the shelf, ends at the front, and is the same on every system. */
static void a_book_moves_as_recorded(void) {
    const ui_rect shelf = {40.0F, 20.0F, 58.0F, 560.0F};
    const ui_rect open = {300.0F, 60.0F, 403.0F, 560.0F};
    book_frame frames[BOOK_FRAMES];
    CHECK(book_motion(&shelf, &open, 1.02F, frames), "a valid motion was refused");
    const book_frame *const first = &frames[0];
    const book_frame *const last = &frames[BOOK_FRAMES - 1];
    CHECK(first->x == 0.0F && first->y == -40.0F && first->angle == 0.0F, "starts at %g, %g", (double)first->x, (double)first->y);
    CHECK(fabsf(first->scale_y - 1.02F) < 1e-6F, "starts with the size %g", (double)first->scale_y);
    CHECK(last->x == 202.0F && last->y == 0.0F && last->z == 0.0F && last->angle == -90.0F && last->scale_y == 1.0F,
          "ends at %g, %g, %g", (double)last->x, (double)last->y, (double)last->z);
    const uint64_t sum = checksum(CHECKSUM_START, frames, sizeof frames);
    CHECK(sum == RECORDED_MOTION, "0x%016" PRIX64, sum);
}

void test_books(void) {
    buttons_get_the_height_they_need();
    buttons_stand_where_the_front_has_room();
    a_compact_front_has_a_low_row();
    a_host_may_ask_for_low_buttons();
    buttons_without_room_are_reported();
    buttons_on_no_front_are_refused();
    a_book_moves_as_recorded();
}
