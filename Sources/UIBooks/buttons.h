/**
 * @file buttons.h
 * @brief Where buttons stand once the room for them is known.
 */
#ifndef BOOK_BUTTONS_H
#define BOOK_BUTTONS_H

#include <books/book.h>

/**
 * @brief Height of the buttons on a front.
 * @param low   true for low buttons, as in ::book_info
 * @param small true for a compact front
 * @return the height in points
 */
float book_button_height(bool low, bool small);

/**
 * @brief Places buttons in the room a front has for them, in the way book_fit_buttons() describes.
 * @param layout  the places on the front
 * @param low     true for low buttons, as in ::book_info
 * @param labels  as in book_fit_buttons()
 * @param count   number of buttons, at least 1
 * @param buttons receives the places
 * @return #BOOK_ROW_TOO_LARGE when a button is wider or all rows are higher than `layout->actions`
 */
book_row book_place_buttons(const book_layout *layout, bool low, const char *const *labels, int count, book_button *buttons);

#endif
