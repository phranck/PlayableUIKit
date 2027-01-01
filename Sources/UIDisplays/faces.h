/**
 * @file faces.h
 * @brief The letterings made of patterns, and how letters of the host stand between them.
 */
#ifndef DISPLAYS_FACES_H
#define DISPLAYS_FACES_H

#include "letters.h"
#include <displays/display.h>

/** @brief A lettering with its patterns. */
typedef struct {
    const display_letter *letters; /**< @brief Its patterns in the order of their codes. */
    size_t count;                  /**< @brief Number of patterns. */
    int rows;                      /**< @brief Rows of a line. */
    int base;                      /**< @brief How many of them are above the line of the letters. */
    float size;                    /**< @brief Size at which the capitals of a system font are as tall as its own, in dots. */
    ui_letters_face host_face;     /**< @brief Which letters of the host go with it. */
} display_form;

/**
 * @brief The patterns of a lettering.
 * @param face the lettering. #DISPLAY_NUMBER is drawn from segments and has none, so it gets those of #DISPLAY_SMALL
 * @return the lettering, which stays valid forever
 */
const display_form *display_form_of(display_face face);

/**
 * @brief Finds the pattern of a letter.
 * @param form the lettering
 * @param code Unicode code of the letter
 * @return the pattern, which stays valid forever, or NULL when there is none
 */
const display_letter *display_form_letter(const display_form *form, uint32_t code);

/**
 * @brief Width of a number of seven segments.
 * @param text the number
 * @return the columns, without the empty ones behind its last digit
 */
int display_number_columns(const char *text);

/**
 * @brief Writes a number of seven segments. A sign it does not know stays dark and takes the room of a digit.
 * @param shown  the display
 * @param text   the number
 * @param column its first column
 * @param row    its first row
 * @param pixel  the pixel of its dots
 */
void display_number_write(display *shown, const char *text, int column, int row, uint32_t pixel);

/** @brief Rows of a number. */
#define DISPLAY_NUMBER_ROWS 14

#endif
