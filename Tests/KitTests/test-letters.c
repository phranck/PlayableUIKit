/**
 * @file test-letters.c
 * @brief The table of the letters of the displays: how a letter is found, how wide it is, and what has no pattern.
 */
#include "check.h"
#include "faces.h"
#include <stddef.h>

/**
 * @brief Finds a large letter.
 * @param code its Unicode code
 * @return the letter, or NULL for a sign that has no pattern
 */
static const display_letter *name_letter(uint32_t code) { return display_form_letter(display_form_of(DISPLAY_NAME), code); }

/**
 * @brief Finds a letter that has to be there.
 * @param code its Unicode code
 * @return the letter. A missing one is a failure, and a blank stands in for it
 */
static const display_letter *letter_of(uint32_t code) {
    static const display_letter blank = {0};
    const display_letter *const letter = name_letter(code);
    CHECK(letter != NULL && letter->code == code, "no letter U+%04X", (unsigned)code);
    return letter != NULL ? letter : &blank;
}

/**
 * @brief Checks that no dot of a letter lies behind its columns.
 * @param letter the letter. A blank has no columns and no dots
 */
static void keeps_to_its_columns(const display_letter *letter) {
    unsigned all = 0U;
    for (int row = 0; row < DISPLAY_NAME_ROWS; row++) {
        all |= letter->rows[row];
    }
    CHECK(all >> letter->columns == 0U, "U+%04X is wider than it says", (unsigned)letter->code);
}

/** @brief Every letter is found under its own code and is not wider than it says. */
static void letters_keep_to_their_columns(void) {
    int found = 0;
    for (uint32_t code = 0U; code <= UINT16_MAX; code++) {
        const display_letter *const letter = name_letter(code);
        if (letter == NULL) {
            continue;
        }
        found++;
        CHECK(letter->code == code, "U+%04X was found as another letter", (unsigned)code);
        keeps_to_its_columns(letter);
    }
    CHECK(found > 400, "only %d letters", found);
}

/** @brief Other scripts and codes beyond the table have no pattern, and nothing outside of a letter is lit. */
static void what_is_not_there_is_dark(void) {
    CHECK(name_letter(0x44FU) == NULL && name_letter(0x6771U) == NULL, "another script has a pattern");
    CHECK(name_letter(0x10041U) == NULL && name_letter(UINT32_MAX) == NULL, "a code is cut to 16 bits");
    const display_letter *const letter = letter_of('H');
    CHECK(display_letter_lights(letter, 0, 2), "H begins with a dark dot");
    CHECK(!display_letter_lights(letter, -1, 2) && !display_letter_lights(letter, letter->columns, 2), "a column outside is lit");
    CHECK(!display_letter_lights(letter, 0, -1) && !display_letter_lights(letter, 0, DISPLAY_NAME_ROWS), "a row outside is lit");
}

void test_letters(void) {
    letters_keep_to_their_columns();
    what_is_not_there_is_dark();
}
