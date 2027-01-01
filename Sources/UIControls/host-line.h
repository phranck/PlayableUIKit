/**
 * @file host-line.h
 * @brief One line of words that the host draws in dots, because the font lacks a character of it.
 */
#ifndef HOST_LINE_H
#define HOST_LINE_H

#include <controls/label.h>
#include <kit/kind.h>

/** @brief Dots of the host in a point. Three are as fine as the pixels of the finest screens. */
#define CONTROL_DOTS_PER_POINT 3

/**
 * @brief How the host is asked for a line, so that it stands on the same height as one in the font.
 * @param type   how the line is set
 * @param text   its words
 * @param length bytes of them, at least 1
 * @return the line for ui_dots_open()
 */
ui_letters_line control_host_line(const control_type *type, const char *text, size_t length);

/**
 * @brief Paints a line the host drew.
 * @param target the target
 * @param dots   the line
 * @param start  its left end in points, which may lie outside of the target
 * @param ink    its color
 */
void control_draw_dots(ui_target *target, const ui_dots *dots, float start, ui_color ink);

#endif
