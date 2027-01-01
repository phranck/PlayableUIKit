/**
 * @file shortened.h
 * @brief Short lines that fit on a display.
 */
#ifndef DISPLAYS_SHORTENED_H
#define DISPLAYS_SHORTENED_H

#include <displays/display.h>

/**
 * @brief Shortens a small line only for the duration of writing it.
 * @param shown display
 * @param text UTF-8 words
 * @param area first dot and columns of the line
 * @param tone light of the text
 * @param center true to center the text within the area
 * @param letters help of the host, or NULL
 * @return false when memory runs out
 */
bool display_write_shortened(display *shown, const char *text, display_area area, display_tone tone, bool center,
                             const ui_letters *letters);

#endif
