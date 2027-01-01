/**
 * @file letters.c
 * @brief Finds the patterns of the letters.
 */
#include "faces.h"
#include "names.h"
#include "small.h"
#include "tiny.h"
#include <kit/number.h>

/** @brief Rows of a line of small or tiny letters. */
#define SMALL_ROWS 9
/** @brief How many of them are above the line of the letters. */
#define SMALL_BASE 7
/** @brief Size of letters of the host beside the small ones, in dots. */
#define SMALL_SIZE 10.0F
/** @brief Their size beside the tiny ones. */
#define TINY_SIZE 8.5F
/** @brief Their size beside those of a name. */
#define NAME_SIZE 18.0F

/** @brief The letterings that have patterns, by ::display_face. */
static const display_form FORMS[] = {
    [DISPLAY_SMALL] = {SMALL, UI_COUNT(SMALL), SMALL_ROWS, SMALL_BASE, SMALL_SIZE, UI_LETTERS_TEXT},
    [DISPLAY_NAME] = {NAMES, UI_COUNT(NAMES), DISPLAY_NAME_ROWS, DISPLAY_NAME_BASE, NAME_SIZE, UI_LETTERS_NAME},
    [DISPLAY_TINY] = {TINY, UI_COUNT(TINY), SMALL_ROWS, SMALL_BASE, TINY_SIZE, UI_LETTERS_TEXT},
};

const display_form *display_form_of(display_face face) { return &FORMS[face == DISPLAY_NUMBER ? DISPLAY_SMALL : face]; }

const display_letter *display_form_letter(const display_form *form, uint32_t code) {
    size_t low = 0U;
    size_t high = form->count;
    while (low < high) {
        const size_t middle = low + (high - low) / 2U;
        if (form->letters[middle].code == code) {
            return &form->letters[middle];
        }
        if (form->letters[middle].code < code) {
            low = middle + 1U;
        } else {
            high = middle;
        }
    }
    return NULL;
}

bool display_letter_lights(const display_letter *letter, int column, int row) {
    if (row < 0 || row >= DISPLAY_NAME_ROWS || column < 0 || column >= letter->columns) {
        return false;
    }
    return (letter->rows[row] & 1U << (unsigned)column) != 0U;
}
