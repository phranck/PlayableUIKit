/**
 * @file lines.h
 * @brief How one line of a list looks, and what of it a pointer is over. `list.c` says which lines are in sight and what they do.
 */
#ifndef DISPLAYS_LINES_H
#define DISPLAYS_LINES_H

#include <displays/list.h>

/** @brief What of a line somebody presses. */
typedef enum {
    LINE_ITSELF, /**< @brief Everything beside its tools. The default. */
    LINE_GRIP,   /**< @brief The grip a finger carries it by. */
    LINE_END     /**< @brief The cross that removes it, or the word that brings it back. */
} line_tool;

/** @brief How a line is shown. */
typedef struct {
    int index;    /**< @brief Which one of the list. */
    int row;      /**< @brief The upper row of its ground. */
    bool pointed; /**< @brief True under a pointer. */
    bool carried; /**< @brief True while a hand carries it. */
    int number;   /**< @brief Columns for the numbers of all lines. */
    int quarters; /**< @brief Quarters heard on a separate chapter line, zero elsewhere. */
} line_look;

/**
 * @brief From one line to the next.
 * @param form how the lines are made
 * @return the rows of dots. The ground of a line has one less
 */
int display_line_pitch(display_list_form form);

/**
 * @brief Fraction of the present chapter at a place on the list.
 * @param columns columns of dots in the list, with room for a ground
 * @param x horizontal position in points from the left edge of the glass
 * @return the fraction from zero to one
 */
float display_line_share(int columns, float x);

/**
 * @brief Room for the numbers of all lines, so that their texts begin at the same column.
 * @param list    the list
 * @param letters help of the host with letters, or NULL
 * @return the columns, 0 where no line has a number
 */
int display_line_numbers(const display_list *list, const ui_letters *letters);

/**
 * @brief Draws a line with its ground, its tools and its frame.
 * @param shown   the dots of the list
 * @param list    the list
 * @param look    how the line is shown
 * @param letters help of the host with letters, or NULL
 * @return false when memory runs out
 */
bool display_line_draw(display *shown, const display_list *list, const line_look *look, const ui_letters *letters);

/**
 * @brief Width of what stands at the end of a line, for display_line_tool().
 * @param line    the line
 * @param letters help of the host with letters, or NULL
 * @return the columns of the word of a removed line, and 0 for every other line
 */
int display_line_word(const display_list_line *line, const ui_letters *letters);

/**
 * @brief What of a line lies at a column.
 * @param list    the list, which may be changed
 * @param columns columns of its dots
 * @param word    the result of display_line_word()
 * @param column  the column
 * @return the tool, or #LINE_ITSELF
 */
line_tool display_line_tool(const display_list *list, int columns, int word, int column);

#endif
