/**
 * @file text.h
 * @brief Measures, breaks and outlines text with fonts a host brings, without help from the system.
 *
 * All texts are UTF-8. Broken bytes count as one replacement character each.
 */
#ifndef KIT_TEXT_H
#define KIT_TEXT_H

#include <kit/draw.h>
#include <ui/font.h>

/** @brief What a text ends in that was shortened, U+2026 in UTF-8. */
#define UI_ELLIPSIS "\xE2\x80\xA6"

/** @brief A font in a size. ui_lettering_of() and ui_lettering_instead() fill it. */
typedef struct {
    const ui_font *face; /**< @brief The font. */
    float size;          /**< @brief Size in points. */
    float spacing;       /**< @brief Additional room between two characters in points. A negative one sets them tighter. */
    const ui_font
        *usual;    /**< @brief The font `face` stands in for, which also has the characters `face` lacks. NULL by default. */
    float ascent;  /**< @brief Height above the baseline in units of `face`. */
    float descent; /**< @brief Depth below the baseline in units of `face`. */
} ui_lettering;

/** @brief Picture of a single character. ui_font_glyph() fills it and ui_glyph_close() releases it. */
typedef struct {
    uint8_t *ink;  /**< @brief How much of each pixel it covers, row by row, or NULL for a character without a picture. */
    int width;     /**< @brief Pixels in a row. */
    int height;    /**< @brief Number of rows. */
    int left;      /**< @brief Distance of the picture from the origin of the character. */
    int top;       /**< @brief Upper edge of the picture below the baseline, so it is negative for most characters. */
    float advance; /**< @brief Distance to the origin of the next character. */
} ui_glyph;

/**
 * @brief Draws a single character of a font, without help from other fonts.
 * @param font      the font
 * @param character the character
 * @param size      size of the font in pixels
 * @param glyph     receives the picture
 * @return false when the font lacks the character or memory runs out. The picture is empty then
 */
bool ui_font_glyph(const ui_font *font, int character, float size, ui_glyph *glyph);

/**
 * @brief Releases the picture of a character.
 * @param glyph the picture, which is empty afterwards
 */
void ui_glyph_close(ui_glyph *glyph);

/**
 * @brief A font in a size.
 * @param face    the font
 * @param size    size in points
 * @param spacing additional room between two characters in points
 * @return the lettering
 */
ui_lettering ui_lettering_of(const ui_font *face, float size, float spacing);

/**
 * @brief Another font in the place of a usual one: its capitals are as high and stand on the same line.
 * @param face  the other font. Characters it lacks come from the usual one
 * @param usual the lettering it replaces
 * @return the new lettering, with the spacing of the usual one
 */
ui_lettering ui_lettering_instead(const ui_font *face, const ui_lettering *usual);

/**
 * @brief Reads the next character of a text.
 * @param text   the text
 * @param length bytes of the text
 * @param at     position in bytes, below `length`. It moves on behind the character
 * @return the character, U+FFFD for broken bytes
 */
int ui_text_next(const char *text, size_t length, size_t *at);

/**
 * @brief Copies a text without characters that no font has, with single spaces between its words.
 * @param font the font it will be set in, or NULL for a text the host draws, which keeps every character that is printed
 * @param text the text
 * @param out  receives the copy with a closing zero
 * @param room bytes of `out`, at least 1. A text that is longer ends after the last whole character
 */
void ui_text_clean(const ui_font *font, const char *text, char *out, size_t room);

/**
 * @brief Whether a font lacks a character of a text, so that a host has to draw it.
 * @param font the font. The ones it is linked to count as well
 * @param text the text
 * @return true when at least one character that is printed is missing
 */
bool ui_text_lacks(const ui_font *font, const char *text);

/**
 * @brief Whether a text is the one that is kept.
 * @param held what ui_text_keep() keeps, or NULL for none
 * @param text the text
 * @return true when both have the same bytes
 */
bool ui_text_same(const char *held, const char *text);

/**
 * @brief Keeps a text of the host beyond the call it came with.
 * @param held    the copy so far, or NULL for none. It is replaced only by another text, and free() releases it
 * @param text    the new text
 * @param changed becomes true when it is another text, and otherwise stays as it is
 * @return false when memory runs out. The copy then stays as it was
 */
bool ui_text_keep(char **held, const char *text, bool *changed);

/**
 * @brief Width of a run of text including kerning and spacing.
 * @param lettering its lettering
 * @param text      the text
 * @param length    bytes of the text
 * @return the width in points
 */
float ui_text_width(const ui_lettering *lettering, const char *text, size_t length);

/**
 * @brief Height of capital letters.
 * @param lettering the lettering
 * @return the height in points
 */
float ui_text_capital(const ui_lettering *lettering);

/**
 * @brief Thickness of the upright strokes, taken from the middle of the letter l.
 * @param lettering the lettering
 * @return the thickness in points
 */
float ui_text_stem(const ui_lettering *lettering);

/**
 * @brief Where the letters stand in a line, which has the same room above and below them.
 * @param lettering its lettering
 * @param line      height of the line in points
 * @param y         upper edge of the line
 * @return the height the letters stand on
 */
float ui_text_base(const ui_lettering *lettering, float line, float y);

/**
 * @brief Adds a run of text to the current path of the canvas.
 * @param target    the target
 * @param lettering its lettering
 * @param line      height of the line in points
 * @param text      the text
 * @param length    bytes of the text
 * @param x         left end of the line
 * @param y         upper edge of the line
 */
void ui_text_path(ui_target *target, const ui_lettering *lettering, float line, const char *text, size_t length, float x,
                  float y);

/**
 * @brief The same for a run whose letters stand on a given line.
 * @param target    the target
 * @param lettering its lettering
 * @param text      the text
 * @param length    bytes of the text
 * @param x         left end of the line
 * @param base      the line the letters stand on
 */
void ui_text_path_on(ui_target *target, const ui_lettering *lettering, const char *text, size_t length, float x, float base);

/**
 * @brief Adds one line to the current path. One wider than its room ends in an ellipsis.
 * @param target    the target
 * @param lettering its lettering
 * @param line      height of the line in points
 * @param text      the text
 * @param room      greatest width in points
 * @param x         left end of the line
 * @param y         upper edge of the line
 */
void ui_text_line(ui_target *target, const ui_lettering *lettering, float line, const char *text, float room, float x, float y);

/**
 * @brief Width of the line that ui_text_line() draws.
 * @param lettering its lettering
 * @param text      the text
 * @param room      greatest width in points
 * @return the width in points
 */
float ui_text_line_width(const ui_lettering *lettering, const char *text, float room);

/**
 * @brief Finds where a line of a text ends.
 * @param lettering its lettering
 * @param text      the text. A line feed always breaks
 * @param length    bytes of the text
 * @param from      start of the line in bytes, below `length`
 * @param room      width of the line in points. A word that is wider breaks after one character at least
 * @param next      receives the start of the next line in bytes, behind the space or line feed between both
 * @return the position behind the line in bytes
 */
size_t ui_text_break(const ui_lettering *lettering, const char *text, size_t length, size_t from, float room, size_t *next);

/**
 * @brief Breaks a text into lines.
 * @param target    receives the lines in its current path, or NULL to only count them
 * @param lettering the lettering
 * @param line      height of a line in points
 * @param text      the text. A line feed always breaks
 * @param rect      left and upper edge of the first line, and the width of all. Its height is not read
 * @param centered  true for lines in the middle, false for lines at the left edge
 * @param max_lines the most lines. The last one ends in an ellipsis when text is left over
 * @return the number of lines
 */
int ui_text_block(ui_target *target, const ui_lettering *lettering, float line, const char *text, ui_rect rect, bool centered,
                  int max_lines);

/**
 * @brief Width of the widest single word of a text.
 * @param lettering the lettering
 * @param text      the text
 * @return the width in points
 */
float ui_text_widest_word(const ui_lettering *lettering, const char *text);

#endif
