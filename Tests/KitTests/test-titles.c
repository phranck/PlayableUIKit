/**
 * @file test-titles.c
 * @brief The title on a spine in the look of its cover: its fonts, its colors, its size and what happens when it is too long.
 */
#include "../../Sources/UIBooks/assets.h"
#include "../../Sources/UIBooks/buttons.h"
#include "../Sample/sample.h"
#include "check.h"
#include <float.h>
#include <kit/color.h>
#include <kit/number.h>
#include <math.h>
#include <string.h>

/** @brief Size of the spines in points and pixels, and the height of those in the smallest window of the Mac. */
enum { WIDE = 58, HIGH = 560, LOWEST = 423 };
/** @brief A binding whose title stands on the plain color of the book, one with a plate, and one with paper below the title. */
enum { PLAIN = 8, PLATE = 4, PAPER = 36 };
/** @brief A binding whose back is darker than the book, and one with broad fields in the color of the lettering. */
enum { BACK = 2, FIELDS = 5 };
/** @brief Least contrast of WCAG for large text. The light on a spine takes a little from the one a color has on the plain
 * ground. */
#define READABLE 3.0F
/** @brief Numbers of title fonts: a very narrow one, a wide one, a thin one, one with heavy letters, and a slanted serif. */
enum { NARROW = 27, WIDEST = 29, THIN = 24, HEAVY = 22, SLANTED_SERIF = 67 };
/** @brief Colors as 0xRRGGBB. */
enum { NIGHT = 0x10222E, WHITE = 0xFFFFFF, YELLOW = 0xFFCC00, CYAN = 0x40D0FF, GRAY = 0x707070, SILVER = 0x8A9299 };

/** @brief Two spines to compare. Only one thread runs these tests. */
static uint32_t spines[2][HIGH * WIDE];

/**
 * @brief The book of these tests.
 * @param title its title
 * @return a book with white lettering on a dark ground
 */
static book_info dark_book(const char *title) {
    book_info book = sample_book(PLAIN);
    book.title = title;
    book.color = NIGHT;
    book.ink = WHITE;
    return book;
}

/**
 * @brief Paints a spine with one pixel per point.
 * @param book   the book
 * @param height its height, at most #HIGH
 * @param place  0 or 1, where it is kept
 * @return its pixels
 */
static const uint32_t *painted_at(const book_info *book, int height, int place) {
    CHECK(book_paint_spine(book, (float)WIDE, (float)height, 1.0F, (uint8_t *)spines[place]), "binding %d", book->binding);
    return spines[place];
}

/**
 * @brief Paints a spine of the usual height.
 * @param book  the book
 * @param place as in painted_at()
 * @return its pixels
 */
static const uint32_t *painted(const book_info *book, int place) { return painted_at(book, HIGH, place); }

/**
 * @brief Whether two books have the same spine.
 * @param one    a book
 * @param other  another one
 * @param height height of both
 * @return true when no pixel differs
 */
static bool look_alike_at(const book_info *one, const book_info *other, int height) {
    const size_t bytes = (size_t)WIDE * (size_t)height * sizeof spines[0][0];
    return memcmp(painted_at(one, height, 0), painted_at(other, height, 1), bytes) == 0;
}

/**
 * @brief Whether two books of the usual height have the same spine.
 * @param one   a book
 * @param other another one
 * @return true when no pixel differs
 */
static bool look_alike(const book_info *one, const book_info *other) { return look_alike_at(one, other, HIGH); }

/**
 * @brief How many points of the width a title takes, which is its height, because it stands along the spine.
 * @param book the book
 * @return the number of columns with lettering
 */
static int title_height(const book_info *book) {
    book_info empty = *book;
    empty.title = "";
    empty.parts = NULL;
    empty.part_count = 0;
    const uint32_t *with = painted(book, 0);
    const uint32_t *without = painted(&empty, 1);
    int columns = 0;
    for (int x = 0; x < WIDE; x++) {
        bool found = false;
        for (int y = 0; y < HIGH; y++) {
            found = found || with[y * WIDE + x] != without[y * WIDE + x];
        }
        columns += found ? 1 : 0;
    }
    return columns;
}

/**
 * @brief Counts pixels of a strong color.
 * @param book  the book
 * @param color YELLOW or CYAN
 * @return the number of pixels that are clearly more of it than of its opposite
 */
static int pixels_of_color(const book_info *book, uint32_t color) {
    const uint32_t *pixel = painted(book, 0);
    int count = 0;
    for (int index = 0; index < WIDE * HIGH; index++) {
        const int red = (int)(pixel[index] >> 16U & 255U);
        const int blue = (int)(pixel[index] & 255U);
        count += (color == YELLOW ? red - blue : blue - red) > 100 ? 1 : 0;
    }
    return count;
}

/** @brief Every part has its own font and its own color, and together they are the title. */
static void a_title_has_the_parts_of_its_cover(void) {
    const book_part parts[] = {{"apfel", HEAVY, YELLOW}, {"funk", THIN, CYAN}};
    book_info book = dark_book("Apfelfunk");
    // The binding and the cover have such colors as well
    const int yellow = pixels_of_color(&book, YELLOW);
    const int blue = pixels_of_color(&book, CYAN);
    book.parts = parts;
    book.part_count = UI_COUNT(parts);
    CHECK(pixels_of_color(&book, YELLOW) > yellow + 100, "%d yellow pixels after %d", pixels_of_color(&book, YELLOW), yellow);
    CHECK(pixels_of_color(&book, CYAN) > blue + 60, "%d blue pixels after %d", pixels_of_color(&book, CYAN), blue);

    // A font alone is a title of one part
    const book_part whole = {"Apfelfunk", HEAVY, WHITE};
    book.parts = &whole;
    book.part_count = 1;
    book_info simple = dark_book("Apfelfunk");
    simple.title_font = HEAVY;
    CHECK(look_alike(&book, &simple), "one part is not the font alone");
}

/** @brief The space between two words stays, on whichever side of the seam it is. */
static void words_keep_their_distance(void) {
    const book_part before[] = {{"Der", HEAVY, WHITE}, {" Talk", HEAVY, WHITE}};
    const book_part behind[] = {{"Der ", HEAVY, WHITE}, {"Talk", HEAVY, WHITE}};
    const book_part none[] = {{"Der", HEAVY, WHITE}, {"Talk", HEAVY, WHITE}};
    book_info book = dark_book("Der Talk");
    book.part_count = 2;
    book.parts = before;
    const float length = book_spine_title_end(&book, (float)WIDE, (float)HIGH);
    book.parts = behind;
    const float other = book_spine_title_end(&book, (float)WIDE, (float)HIGH);
    book.parts = none;
    CHECK(fabsf(length - other) < 0.5F, "%g and %g", (double)length, (double)other);
    CHECK(book_spine_title_end(&book, (float)WIDE, (float)HIGH) < length - 3.0F, "the space takes no room");
}

/** @brief A color never costs a title its font, however thin that is and however weakly the color stands out. */
static void a_faint_title_keeps_its_font(void) {
    book_info usual = dark_book("Kunst der Unvernunft");
    usual.color = 0x2E86C1;
    usual.ink = NIGHT;
    book_info book = usual;
    book.title_font = THIN;
    CHECK(!look_alike(&book, &usual), "the font is gone");
}

/** @brief A color that cannot be read on the spine or on its label gives way, or becomes lighter or darker. */
static void a_part_is_always_readable(void) {
    const int bindings[] = {PLAIN, PLATE, PAPER};
    for (int index = 0; index < UI_COUNT(bindings); index++) {
        const book_part part = {"Kunst", HEAVY, NIGHT};
        book_info book = dark_book("Kunst");
        book.binding = bindings[index];
        const int usual = title_height(&book);
        book.parts = &part;
        book.part_count = 1;
        CHECK(title_height(&book) > usual / 2, "binding %d: %d instead of %d", bindings[index], title_height(&book), usual);
    }
}

/**
 * @brief How well a title stands out from what its spine has below it, at the place where it does so least.
 * @param book the book
 * @return the least of the contrasts that the pieces of the title have, each with its clearest pixel
 */
static float weakest_contrast(const book_info *book) {
    // As long as the widest letters, so that each piece has solid ones
    enum { PIECE = 40 };
    book_info empty = *book;
    empty.title = "";
    empty.part_count = 0;
    const int end = (int)book_spine_title_end(book, (float)WIDE, (float)HIGH);
    const uint32_t *with = painted(book, 0);
    const uint32_t *without = painted(&empty, 1);
    float weakest = FLT_MAX;
    for (int top = end - PIECE; top > HIGH / 4; top -= PIECE) {
        float clearest = 1.0F;
        for (int index = top * WIDE; index < (top + PIECE) * WIDE; index++) {
            clearest = fmaxf(clearest, ui_color_contrast(ui_color_rgb(with[index], 1.0F), ui_color_rgb(without[index], 1.0F)));
        }
        weakest = fminf(weakest, clearest);
    }
    return weakest;
}

/** @brief A part is also readable where its binding is darker than the book or has fields in the color of its lettering. */
static void a_part_is_readable_on_its_binding(void) {
    // Each of these stands out just enough from the plain color of its book
    static const struct {
        int binding;
        uint32_t color;
        uint32_t ink;
        uint32_t part;
        float enough; // Without one the part has to come near the ink of the book, which it takes over on fields
    } cases[] = {{BACK, WHITE, NIGHT, GRAY, READABLE}, {FIELDS, NIGHT, WHITE, SILVER, FLT_MAX}};
    static const char *const ids[] = {"1", "2", "3", "4", "5", "6", "7", "8"};
    for (int index = 0; index < UI_COUNT(cases) * UI_COUNT(ids); index++) {
        const int number = index / UI_COUNT(ids);
        book_info book = dark_book("Geschichten aus der Geschichte");
        book.id = ids[index % UI_COUNT(ids)];
        book.binding = cases[number].binding;
        book.color = cases[number].color;
        book.ink = cases[number].ink;
        const float usual = weakest_contrast(&book);
        const book_part part = {book.title, HEAVY, cases[number].part};
        book.parts = &part;
        book.part_count = 1;
        const float own = weakest_contrast(&book);
        CHECK(own >= fminf(cases[number].enough, 0.6F * usual), "binding %d of %s: %g, and usually %g", book.binding, book.id,
              (double)own, (double)usual);
    }
}

/** @brief A narrow font becomes larger, or it would look small beside the others. On a label it stays within it. */
static void a_narrow_title_becomes_larger(void) {
    book_info book = dark_book("HUNTER");
    const int usual = title_height(&book);
    book.title_font = NARROW;
    CHECK(10 * title_height(&book) >= 13 * usual, "%d instead of %d", title_height(&book), usual);
    CHECK(title_height(&book) <= WIDE / 2, "%d of %d", title_height(&book), WIDE);
    // The label counts as well there, so lettering beyond it would make the title higher
    book.binding = PLATE;
    book_info plain = book;
    plain.title_font = 0;
    CHECK(title_height(&book) == title_height(&plain), "%d on a plate of %d", title_height(&book), title_height(&plain));
}

/** @brief A title that is too long ends in an ellipsis within its room and keeps the look of its first part. */
static void a_long_title_ends_in_its_room(void) {
    const book_part parts[] = {
        {"HOAXILLA", HEAVY, YELLOW}, {" Der skeptische Podcast", THIN, CYAN}, {" aus Hamburg, Berlin und Wien", THIN, WHITE}};
    book_info book = dark_book("Hoaxilla Der skeptische Podcast aus Hamburg, Berlin und Wien");
    book.parts = parts;
    book.part_count = UI_COUNT(parts);
    const float end = book_spine_title_end(&book, (float)WIDE, (float)HIGH);
    CHECK(end > 400.0F && end <= (float)HIGH - 15.0F, "it ends at %g", (double)end);
    book_info plain = book;
    plain.part_count = 0;
    const int yellow = pixels_of_color(&plain, YELLOW);
    CHECK(pixels_of_color(&book, YELLOW) > yellow + 100, "%d yellow pixels after %d", pixels_of_color(&book, YELLOW), yellow);
    for (int height = 60; height < HIGH; height += 7) {
        const float last = book_spine_title_end(&book, (float)WIDE, (float)height);
        CHECK(last <= (float)height - 15.0F, "it ends at %g of %d", (double)last, height);
    }
}

/** @brief A long title keeps the slanted serif of its cover on every binding, also in the smallest window. */
static void a_long_title_keeps_its_font_everywhere(void) {
    static const int heights[] = {HIGH, LOWEST};
    static const book_part slanted = {"Geschichten aus der Geschichte", SLANTED_SERIF, YELLOW};
    static const book_part usual = {"Geschichten aus der Geschichte", 0, YELLOW};
    for (int binding = 1; binding <= BOOK_BINDINGS; binding++) {
        for (int index = 0; book_is_binding(binding) && index < UI_COUNT(heights); index++) {
            book_info book = dark_book(slanted.text);
            book.binding = binding;
            book.part_count = 1;
            book.parts = &slanted;
            book_info other = book;
            other.parts = &usual;
            CHECK(!look_alike_at(&book, &other, heights[index]), "binding %d of %d has its own font", binding, heights[index]);
        }
    }
}

/** @brief A number no font has and a count nobody can have leave the title as the binding sets it. */
static void impossible_parts_are_passed_over(void) {
    const book_part part = {"Kunst", BOOK_TITLE_FONTS + 1, WHITE};
    const book_info usual = dark_book("Kunst");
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

/** @brief The letters on a button are readable, whatever the pointer does, for each pair of colors that is itself readable. */
static void buttons_are_always_readable(void) {
    const uint32_t steps[] = {0x00U, 0x40U, 0x80U, 0xC0U, 0xFFU};
    enum { STEPS = 5, COLORS = STEPS * STEPS * STEPS };
    for (int pair = 0; pair < COLORS * COLORS; pair++) {
        const int ink = pair / COLORS;
        const int ground = pair % COLORS;
        const book_info book = {
            .ink = steps[ink / (STEPS * STEPS)] << 16U | steps[ink / STEPS % STEPS] << 8U | steps[ink % STEPS],
            .color = steps[ground / (STEPS * STEPS)] << 16U | steps[ground / STEPS % STEPS] << 8U | steps[ground % STEPS]};
        if (!book_reads_well(book.ink, book.color)) {
            continue;
        }
        for (int state = 0; state < 3; state++) {
            const uint32_t filled = book_button_color(&book, true, (book_button_state)state);
            const uint32_t plain = book_button_color(&book, false, (book_button_state)state);
            CHECK(book_reads_well(book.color, filled), "%06X on %06X, filled with %06X", book.ink, book.color, filled);
            CHECK(book_reads_well(book.ink, plain), "%06X on %06X, on %06X", book.ink, book.color, plain);
        }
    }
}

void test_titles(void) {
    a_title_has_the_parts_of_its_cover();
    words_keep_their_distance();
    a_faint_title_keeps_its_font();
    a_part_is_always_readable();
    a_part_is_readable_on_its_binding();
    a_narrow_title_becomes_larger();
    a_long_title_ends_in_its_room();
    a_long_title_keeps_its_font_everywhere();
    impossible_parts_are_passed_over();
    buttons_are_always_readable();
}
