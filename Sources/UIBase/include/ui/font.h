/**
 * @file font.h
 * @brief Fonts a host brings, because the kit opens no file.
 */
#ifndef UI_FONT_H
#define UI_FONT_H

#include <stddef.h>
#include <stdint.h>

/** @brief A loaded font. */
typedef struct ui_font ui_font;

/**
 * @brief Opens a font on a private copy of its file.
 * @param data bytes of a TrueType file, or NULL when the host could not read it
 * @param size number of bytes, 0 for an empty file
 * @return the font, which ui_font_close() releases, or NULL when it cannot be read or memory runs out
 */
ui_font *ui_font_open(const uint8_t *data, size_t size);

/**
 * @brief Releases a font.
 * @param font the font, or NULL, which does nothing
 */
void ui_font_close(ui_font *font);

/**
 * @brief Names the font that has the characters missing in another one.
 * @param font the font
 * @param next the font asked after it, or NULL for none. It has to stay open as long as `font` is used
 */
void ui_font_link(ui_font *font, const ui_font *next);

#endif
