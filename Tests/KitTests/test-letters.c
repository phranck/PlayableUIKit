/**
 * @file test-letters.c
 * @brief The letters of the displays: their dots, their marks and what has no pattern.
 */
#include "check.h"
#include "faces.h"
#include <stddef.h>
#include <string.h>

/** @brief Rows a capital with a mark leaves to the mark: two for its dots and one between them and the letter. */
#define MARK_ROWS 3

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
 * @brief Compares a letter with a drawing.
 * @param code its Unicode code
 * @param top  the row its drawing begins in
 * @param rows its rows from there, with `#` for a lit dot
 * @param count their number. All other rows are dark
 */
static void looks_like(uint32_t code, int top, const char *const rows[], int count) {
    const display_letter *const letter = letter_of(code);
    const bool fits = strlen(rows[0]) == letter->columns;
    CHECK(fits, "U+%04X has %d columns", (unsigned)code, letter->columns);
    for (int row = 0; fits && row < DISPLAY_NAME_ROWS; row++) {
        const bool drawn = row >= top && row < top + count;
        for (int column = 0; column < letter->columns; column++) {
            const bool lit = drawn && rows[row - top][column] == '#';
            CHECK(display_letter_lights(letter, column, row) == lit, "U+%04X differs in column %d of row %d", (unsigned)code,
                  column, row);
        }
    }
}

/** @brief Letters with and without marks, and a sign that reaches below the line, look as they were drawn. */
static void letters_look_as_they_were_drawn(void) {
    static const char *const capital[] = {"...##...", "...##...", "..####..", "..####..", "..####..", "..####..", ".##..##.",
                                          ".##..##.", ".##..##.", ".######.", ".######.", "##....##", "##....##"};
    static const char *const small[] = {"##...##", "##...##", ".......", ".#####.", "#######", "##...##", "##...##",
                                        "##...##", "##...##", "##...##", "##...##", "#######", ".#####."};
    static const char *const comma[] = {"##", "##", ".#", "#."};
    static const char *const acute[] = {"....##.", "...##..", ".......", "#######", "#######", "##.....", "##.....", "#####..",
                                        "#####..", "##.....", "##.....", "##.....", "##.....", "#######", "#######"};
    static const char *const grave[] = {".##....", "..##...", ".......", ".#####.", "#######", "##...##", "##...##",
                                        "#######", "#######", "##.....", "##...##", "#######", ".#####."};
    static const char *const dot[] = {"##...##.", "##...##.", "##...##.", ".##.##..", ".##.##..", ".##.##..", ".##.##..",
                                      "..###...", "..###...", "..###...", "..##....", "###..###", "###..###"};
    looks_like(0xC9U, 0, acute, (int)(sizeof acute / sizeof *acute));
    looks_like(0xE8U, 2, grave, (int)(sizeof grave / sizeof *grave));
    looks_like(0x1EF5U, 5, dot, (int)(sizeof dot / sizeof *dot));
    looks_like('A', 2, capital, (int)(sizeof capital / sizeof *capital));
    looks_like(0xF6U, 2, small, (int)(sizeof small / sizeof *small));
    looks_like(',', DISPLAY_NAME_BASE - 2, comma, (int)(sizeof comma / sizeof *comma));
    CHECK(letter_of('A')->columns == 8 && letter_of('A')->advance == 10, "A takes %d of %d columns", letter_of('A')->columns,
          letter_of('A')->advance);
}

/** @brief A letter with two equal halves has them in its dots as well. */
static void symmetric_letters_are_symmetric(void) {
    static const uint16_t codes[] = {'A',   'H',   'I',   'M',   'O',   'T',   'U',    'V',    'W',   'X',   'Y',
                                     'i',   'l',   'o',   'v',   'w',   'x',   '0',    '8',    '-',   '+',   '=',
                                     0xC4U, 0xD6U, 0xDCU, 0xC2U, 0xD4U, 0xDBU, 0xCEU,  0xCFU,  0xC5U, 0xF6U, 0xF4U,
                                     0xEEU, 0xEFU, 0xD7U, 0xF7U, 0xB7U, 0xB0U, 0x102U, 0x16EU, 0x174U};
    for (size_t index = 0U; index < sizeof codes / sizeof *codes; index++) {
        const display_letter *const letter = letter_of(codes[index]);
        for (int row = 0; row < DISPLAY_NAME_ROWS; row++) {
            for (int column = 0; column < letter->columns; column++) {
                CHECK(display_letter_lights(letter, column, row) ==
                          display_letter_lights(letter, letter->columns - 1 - column, row),
                      "U+%04X is lopsided in row %d", codes[index], row);
            }
        }
    }
}

/** @brief The mark of a capital has all its rows, and a dark one parts it from the letter. Only a ring stands directly on it. */
static void marks_are_whole(void) {
    static const uint16_t codes[] = {0xC0U, 0xC1U, 0xC2U, 0xC3U, 0xC4U, 0xC8U,  0xC9U,
                                     0xCAU, 0xCBU, 0xD1U, 0xD6U, 0xDCU, 0x160U, 0x17DU};
    for (size_t index = 0U; index < sizeof codes / sizeof *codes; index++) {
        const display_letter *const letter = letter_of(codes[index]);
        CHECK(letter->rows[0] != 0U && letter->rows[1] != 0U, "the mark of U+%04X is cut off", codes[index]);
        CHECK(letter->rows[2] == 0U && letter->rows[MARK_ROWS] != 0U, "the mark of U+%04X touches it", codes[index]);
    }
}

/**
 * @brief Checks that a letter fills its columns and leaves one or two free behind them.
 * @param letter the letter. A blank has no columns and passes
 */
static void keeps_to_its_columns(const display_letter *letter) {
    const unsigned code = letter->code;
    unsigned all = 0U;
    for (int row = 0; row < DISPLAY_NAME_ROWS; row++) {
        all |= letter->rows[row];
    }
    CHECK(all >> letter->columns == 0U, "U+%04X is wider than it says", code);
    if (letter->columns == 0) {
        return;
    }
    const int gap = letter->advance - letter->columns;
    CHECK(gap == 1 || gap == 2, "U+%04X has a gap of %d columns", code, gap);
    CHECK((all & 1U) != 0U, "U+%04X does not begin in its first column", code);
    CHECK(all >> ((unsigned)letter->columns - 1U) != 0U, "U+%04X is narrower than it says", code);
}

/** @brief Every letter is found under its own code, fits into its columns and leaves room for the next one. */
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
    CHECK(letter_of(' ')->columns == 0 && letter_of(' ')->advance > 0, "a blank is no blank");
}

/** @brief A mark changes nothing about the distance to the next letter, unless it closes the open side. */
static void marks_keep_the_distance(void) {
    static const uint16_t pairs[][2] = {{'E', 0xC9U}, {'E', 0x118U}, {'L', 0x13BU}, {'A', 0xC4U}, {'e', 0xE8U}};
    for (size_t index = 0U; index < sizeof pairs / sizeof *pairs; index++) {
        CHECK(letter_of(pairs[index][0])->advance == letter_of(pairs[index][1])->advance, "U+%04X stands in another distance",
              pairs[index][1]);
    }
    CHECK(letter_of(0x13DU)->advance - letter_of(0x13DU)->columns == 2, "the apostrophe of U+013D touches the next letter");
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
    letters_look_as_they_were_drawn();
    symmetric_letters_are_symmetric();
    marks_are_whole();
    letters_keep_to_their_columns();
    marks_keep_the_distance();
    what_is_not_there_is_dark();
}
