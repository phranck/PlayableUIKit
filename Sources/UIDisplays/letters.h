/**
 * @file letters.h
 * @brief A letter of a display as a pattern of dots, the same for every lettering.
 *
 * A letter with a mark has one Unicode code, so a host puts a text into the composed form (NFC) first. Signs without a pattern
 * belong to another script, which only the host can draw.
 */
#ifndef DISPLAYS_LETTERS_H
#define DISPLAYS_LETTERS_H

#include <stdbool.h>
#include <stdint.h>

/** @brief Rows of a line of large letters, which are the most any pattern has. The other letterings leave the last ones dark. */
#define DISPLAY_NAME_ROWS 20
/** @brief How many of these rows stand above the line of the letters. Commas and descenders use the others. */
#define DISPLAY_NAME_BASE 15

/** @brief The pattern of one letter. It never changes. */
typedef struct {
    uint16_t code;   /**< @brief Its Unicode code. */
    uint8_t columns; /**< @brief Columns it takes, at most 16. A small letter always takes 5, any other its lit ones. */
    uint8_t advance; /**< @brief Columns from its first dot to that of the next letter, more than `columns`. */
    uint16_t rows[DISPLAY_NAME_ROWS]; /**< @brief Its rows from the top. Bit 0 is the first column. display_letter_lights() reads
                                         them. */
} display_letter;

/**
 * @brief Tells whether a letter lights a dot.
 * @param letter the letter
 * @param column the column from its first one
 * @param row    the row from the top of its line
 * @return true for a lit dot, false for a dark one and for every place outside of the letter
 */
bool display_letter_lights(const display_letter *letter, int column, int row);

#endif
