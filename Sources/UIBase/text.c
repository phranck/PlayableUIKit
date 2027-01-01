/**
 * @file text.c
 * @brief Measures, breaks and outlines text with the bundled fonts, without help from the system.
 */
#include "stb.h"
#include <kit/text.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

struct ui_font {
    stbtt_fontinfo info; /**< @brief The font as stb_truetype sees it. */
    uint8_t *data;       /**< @brief Copy of its file. */
    const ui_font *next; /**< @brief Stands in for missing characters. */
    float ascent;        /**< @brief Height above the baseline in font units. */
    float descent;       /**< @brief Depth below the baseline in font units. */
};

/** @brief A character as one font draws it. */
typedef struct {
    const ui_font *face; /**< @brief The font, or NULL behind the end of a text. */
    int index;           /**< @brief Number of the glyph in it, 0 for a missing one. */
} placed_glyph;

/** @brief Bytes of #UI_ELLIPSIS. */
#define ELLIPSIS_BYTES (sizeof UI_ELLIPSIS - 1U)

/** @brief Bytes before the list of tables in a TrueType file. */
#define FILE_HEAD 12U
/** @brief Place of the number of tables in it. */
#define TABLE_COUNT 4U
/** @brief Bytes of an entry of the list. */
#define TABLE_ENTRY 16U
/** @brief Place of a table's offset in its entry. */
#define TABLE_OFFSET 8U
/** @brief Place of its length. */
#define TABLE_LENGTH 12U

/**
 * @brief Reads a number whose highest byte comes first.
 * @param bytes the first byte
 * @param count number of bytes, at most 4
 * @return the number
 */
static size_t number_at(const uint8_t *bytes, size_t count) {
    size_t number = 0U;
    for (size_t index = 0U; index < count; index++) {
        number = number << 8U | bytes[index];
    }
    return number;
}

/**
 * @brief Whether all tables of a font lie within its file, because stb_truetype relies on that.
 * @param data the file
 * @param size its length
 * @return false for a file that was cut off or is no font
 */
static bool has_whole_tables(const uint8_t *data, size_t size) {
    if (size < FILE_HEAD) {
        return false;
    }
    const size_t count = number_at(&data[TABLE_COUNT], 2U);
    bool whole = size >= FILE_HEAD + count * TABLE_ENTRY;
    for (size_t index = 0U; whole && index < count; index++) {
        const uint8_t *entry = &data[FILE_HEAD + index * TABLE_ENTRY];
        const size_t offset = number_at(&entry[TABLE_OFFSET], 4U);
        whole = offset <= size && number_at(&entry[TABLE_LENGTH], 4U) <= size - offset;
    }
    return whole;
}

ui_font *ui_font_open(const uint8_t *data, size_t size) {
    if (data == NULL || !has_whole_tables(data, size)) {
        return NULL;
    }
    ui_font *font = calloc(1U, sizeof *font);
    if (font == NULL) {
        return NULL;
    }
    font->data = malloc(size);
    if (font->data == NULL) {
        free(font);
        return NULL;
    }
    memcpy(font->data, data, size);
    if (stbtt_InitFont(&font->info, font->data, 0) == 0) {
        ui_font_close(font);
        return NULL;
    }
    int ascent = 0;
    int descent = 0;
    stbtt_GetFontVMetrics(&font->info, &ascent, &descent, NULL);
    font->ascent = (float)ascent;
    font->descent = (float)-descent;
    return font;
}

void ui_font_close(ui_font *font) {
    if (font != NULL) {
        free(font->data);
        free(font);
    }
}

void ui_font_link(ui_font *font, const ui_font *next) { font->next = next; }

bool ui_font_glyph(const ui_font *font, int character, float size, ui_glyph *glyph) {
    memset(glyph, 0, sizeof *glyph);
    const int index = stbtt_FindGlyphIndex(&font->info, character);
    if (index == 0) {
        return false;
    }
    const float factor = stbtt_ScaleForMappingEmToPixels(&font->info, size);
    int advance = 0;
    stbtt_GetGlyphHMetrics(&font->info, index, &advance, NULL);
    glyph->advance = (float)advance * factor;
    int right = 0;
    int bottom = 0;
    stbtt_GetGlyphBitmapBox(&font->info, index, factor, factor, &glyph->left, &glyph->top, &right, &bottom);
    const int width = right - glyph->left;
    const int height = bottom - glyph->top;
    if (width <= 0 || height <= 0) {
        return true;
    }
    glyph->ink = calloc((size_t)width * (size_t)height, 1U);
    if (glyph->ink == NULL) {
        return false;
    }
    glyph->width = width;
    glyph->height = height;
    stbtt_MakeGlyphBitmap(&font->info, glyph->ink, width, height, width, factor, factor, index);
    return true;
}

void ui_glyph_close(ui_glyph *glyph) {
    free(glyph->ink);
    memset(glyph, 0, sizeof *glyph);
}

/** @brief What stands in for bytes that are no character, U+FFFD. */
#define NO_CHARACTER 0xFFFD

/**
 * @brief Number of bytes that follow the first one of a character in UTF-8.
 * @param first the first byte
 * @return 0 to 3. Also 0 for a byte no character begins with
 */
static uint32_t bytes_behind(uint8_t first) {
    if (first >= 0xF0U) {
        return 3U;
    }
    if (first >= 0xE0U) {
        return 2U;
    }
    return first >= 0xC0U ? 1U : 0U;
}

int ui_text_next(const char *text, size_t length, size_t *at) {
    const uint8_t *bytes = (const uint8_t *)text;
    const uint8_t first = bytes[*at];
    (*at)++;
    const uint32_t more = bytes_behind(first);
    if (more == 0U) {
        return first < 0x80U ? (int)first : NO_CHARACTER;
    }
    uint32_t character = first & (0x3FU >> more);
    for (uint32_t index = 0U; index < more; index++) {
        if (*at >= length || (bytes[*at] & 0xC0U) != 0x80U) {
            return NO_CHARACTER;
        }
        character = character << 6U | (bytes[*at] & 0x3FU);
        (*at)++;
    }
    return (int)character;
}

/**
 * @brief Looks for a character in a chain of fonts.
 * @param font      the first font
 * @param character the character
 * @return the first font that has it. The index is 0 when none has it
 */
static placed_glyph find(const ui_font *font, int character) {
    for (const ui_font *candidate = font; candidate != NULL; candidate = candidate->next) {
        const int index = stbtt_FindGlyphIndex(&candidate->info, character);
        if (index != 0) {
            return (placed_glyph){candidate, index};
        }
    }
    return (placed_glyph){font, 0};
}

/**
 * @brief Looks for a character of a lettering, whose font may stand in for a usual one.
 * @param lettering the lettering
 * @param character the character
 * @return the font that has it. The index is 0 when none has it
 */
static placed_glyph find_in(const ui_lettering *lettering, int character) {
    if (lettering->usual == NULL) {
        return find(lettering->face, character);
    }
    const int index = stbtt_FindGlyphIndex(&lettering->face->info, character);
    if (index != 0) {
        return (placed_glyph){lettering->face, index};
    }
    const placed_glyph other = find(lettering->usual, character);
    return other.index != 0 ? other : (placed_glyph){lettering->face, 0};
}

/**
 * @brief Reads the glyph at a position.
 * @param lettering the lettering
 * @param text      the text
 * @param length    bytes of the text
 * @param at        position in bytes, which moves on behind the character
 * @return the glyph, without a font at the end of the text
 */
static placed_glyph glyph_at(const ui_lettering *lettering, const char *text, size_t length, size_t *at) {
    return *at < length ? find_in(lettering, ui_text_next(text, length, at)) : (placed_glyph){NULL, 0};
}

/**
 * @brief Points per font unit.
 * @param font the font
 * @param size size of the font in points
 * @return the factor
 */
static float unit(const ui_font *font, float size) { return stbtt_ScaleForMappingEmToPixels(&font->info, size); }

/**
 * @brief Distance from the start of one glyph to that of the next one.
 * @param lettering the lettering
 * @param glyph     the glyph
 * @param next      the one behind it, without a font at the end of a run
 * @return the distance in points
 */
static float advance(const ui_lettering *lettering, placed_glyph glyph, placed_glyph next) {
    int w = 0;
    stbtt_GetGlyphHMetrics(&glyph.face->info, glyph.index, &w, NULL);
    if (next.face == glyph.face) {
        w += stbtt_GetGlyphKernAdvance(&glyph.face->info, glyph.index, next.index);
    }
    return (float)w * unit(glyph.face, lettering->size) + lettering->spacing;
}

/**
 * @brief Whether a character separates words.
 * @param character the character
 * @return true for all kinds of spaces and line breaks
 */
static bool is_space(int character) {
    return (character >= 9 && character <= 13) || character == ' ' || (character >= 0x2000 && character <= 0x200A) ||
           character == 0x3000;
}

/** @brief The first and the last of the signs without a width that join letters, part them or turn their direction. */
enum { FIRST_JOINER = 0x200B, LAST_JOINER = 0x200F };

/**
 * @brief Whether a character only controls others, although a font may show something for it.
 * @param character the character
 * @return true for one that is left out
 */
static bool is_control(int character) {
    return character < 0x20 || (character >= 0x7F && character < 0xA0) || character == 0xAD ||
           (character >= FIRST_JOINER && character <= LAST_JOINER);
}

/**
 * @brief Whether a clean text keeps a character that is no space.
 * @param font      the font it will be set in, or NULL for one the host draws
 * @param character the character
 * @return true for one that is printed. The host also gets the signs that only join its letters or part them
 */
static bool is_kept(const ui_font *font, int character) {
    if (font == NULL) {
        return !is_control(character) || character >= FIRST_JOINER;
    }
    return !is_control(character) && find(font, character).index != 0;
}

void ui_text_clean(const ui_font *font, const char *text, char *out, size_t room) {
    const size_t length = strlen(text);
    size_t used = 0U;
    bool gap = false;
    for (size_t at = 0U; at < length;) {
        const size_t from = at;
        const int character = ui_text_next(text, length, &at);
        if (is_space(character)) {
            gap = used > 0U;
        } else if (is_kept(font, character)) {
            if (used + (at - from) + 2U > room) {
                break;
            }
            if (gap) {
                out[used++] = ' ';
                gap = false;
            }
            memcpy(&out[used], &text[from], at - from);
            used += at - from;
        }
    }
    out[used] = '\0';
}

bool ui_text_lacks(const ui_font *font, const char *text) {
    const size_t length = strlen(text);
    for (size_t at = 0U; at < length;) {
        const int character = ui_text_next(text, length, &at);
        if (!is_space(character) && !is_control(character) && find(font, character).index == 0) {
            return true;
        }
    }
    return false;
}

bool ui_text_same(const char *held, const char *text) {
    const size_t size = strlen(text);
    return held != NULL && strlen(held) == size && memcmp(held, text, size) == 0;
}

bool ui_text_keep(char **held, const char *text, bool *changed) {
    if (ui_text_same(*held, text)) {
        return true;
    }
    const size_t size = strlen(text) + 1U;
    char *const copy = malloc(size);
    if (copy == NULL) {
        return false;
    }
    memcpy(copy, text, size);
    free(*held);
    *held = copy;
    *changed = true;
    return true;
}

float ui_text_width(const ui_lettering *lettering, const char *text, size_t length) {
    float x = 0.0F;
    size_t at = 0U;
    for (placed_glyph glyph = glyph_at(lettering, text, length, &at); glyph.face != NULL;) {
        const placed_glyph next = glyph_at(lettering, text, length, &at);
        x += advance(lettering, glyph, next);
        glyph = next;
    }
    return x;
}

float ui_text_capital(const ui_lettering *lettering) {
    int top = 0;
    (void)stbtt_GetCodepointBox(&lettering->face->info, 'H', NULL, NULL, NULL, &top);
    return (float)top * unit(lettering->face, lettering->size);
}

ui_lettering ui_lettering_of(const ui_font *face, float size, float spacing) {
    return (ui_lettering){face, size, spacing, NULL, face != NULL ? face->ascent : 0.0F, face != NULL ? face->descent : 0.0F};
}

ui_lettering ui_lettering_instead(const ui_font *face, const ui_lettering *usual) {
    ui_lettering lettering = ui_lettering_of(face, usual->size, usual->spacing);
    lettering.usual = usual->face;
    lettering.size *= ui_text_capital(usual) / ui_text_capital(&lettering);
    const float factor = unit(usual->face, usual->size) / unit(face, lettering.size);
    lettering.ascent = usual->ascent * factor;
    lettering.descent = usual->descent * factor;
    return lettering;
}

/**
 * @brief Adds the outline of a glyph to the current path.
 * @param canvas receives the outline
 * @param glyph  the glyph
 * @param factor points per font unit
 * @param x      its origin
 * @param y      the same downwards, on the baseline
 */
static void outline(plutovg_canvas_t *canvas, placed_glyph glyph, float factor, float x, float y) {
    stbtt_vertex *points = NULL;
    const int count = stbtt_GetGlyphShape(&glyph.face->info, glyph.index, &points);
    for (int index = 0; index < count; index++) {
        const float px = x + (float)points[index].x * factor;
        const float py = y - (float)points[index].y * factor;
        if (points[index].type == STBTT_vmove) {
            if (index > 0) {
                plutovg_canvas_close_path(canvas);
            }
            plutovg_canvas_move_to(canvas, px, py);
        } else if (points[index].type == STBTT_vline) {
            plutovg_canvas_line_to(canvas, px, py);
        } else {
            plutovg_canvas_quad_to(canvas, x + (float)points[index].cx * factor, y - (float)points[index].cy * factor, px, py);
        }
    }
    if (count > 0) {
        plutovg_canvas_close_path(canvas);
    }
    stbtt_FreeShape(&glyph.face->info, points);
}

float ui_text_base(const ui_lettering *lettering, float line, float y) {
    const float up = roundf(lettering->ascent * unit(lettering->face, lettering->size));
    const float down = roundf(lettering->descent * unit(lettering->face, lettering->size));
    return y + (line - up - down) / 2.0F + up;
}

void ui_text_path(ui_target *target, const ui_lettering *lettering, float line, const char *text, size_t length, float x,
                  float y) {
    ui_text_path_on(target, lettering, text, length, x, ui_text_base(lettering, line, y));
}

void ui_text_path_on(ui_target *target, const ui_lettering *lettering, const char *text, size_t length, float x, float base) {
    size_t at = 0U;
    for (placed_glyph glyph = glyph_at(lettering, text, length, &at); glyph.face != NULL;) {
        const placed_glyph next = glyph_at(lettering, text, length, &at);
        outline(target->canvas, glyph, unit(glyph.face, lettering->size), x, base);
        x += advance(lettering, glyph, next);
        glyph = next;
    }
}

/**
 * @brief Finds the longest beginning of a text that fits a width.
 * @param lettering the lettering
 * @param text      the text
 * @param width     the width in points
 * @return its length in bytes
 */
static size_t fitting(const ui_lettering *lettering, const char *text, float width) {
    const size_t length = strlen(text);
    size_t fits = 0U;
    float x = 0.0F;
    for (size_t at = 0U; at < length; fits = at) {
        const size_t from = at;
        (void)ui_text_next(text, length, &at);
        x += ui_text_width(lettering, &text[from], at - from);
        if (x > width) {
            break;
        }
    }
    return fits;
}

float ui_text_line_width(const ui_lettering *lettering, const char *text, float room) {
    const float w = ui_text_width(lettering, text, strlen(text));
    if (w <= room) {
        return w;
    }
    const float tail = ui_text_width(lettering, UI_ELLIPSIS, ELLIPSIS_BYTES);
    return ui_text_width(lettering, text, fitting(lettering, text, room - tail)) + tail;
}

void ui_text_line(ui_target *target, const ui_lettering *lettering, float line, const char *text, float room, float x, float y) {
    size_t length = strlen(text);
    if (ui_text_width(lettering, text, length) > room) {
        length = fitting(lettering, text, room - ui_text_width(lettering, UI_ELLIPSIS, ELLIPSIS_BYTES));
        ui_text_path(target, lettering, line, UI_ELLIPSIS, ELLIPSIS_BYTES, x + ui_text_width(lettering, text, length), y);
    }
    ui_text_path(target, lettering, line, text, length, x, y);
}

/**
 * @brief Whether a line may break anywhere beside a character.
 * @param character the character
 * @return true for the East Asian ones
 */
static bool is_wide(int character) { return character >= 0x2E80 && character <= 0xFFEF; }

/**
 * @brief Whether an East Asian character never starts a line.
 * @param character the character
 * @return true for closing marks
 */
static bool is_closing(int character) {
    static const int closing[] = {0x3001, 0x3002, 0x300D, 0x300F, 0x3011, 0x30FC, 0xFF01, 0xFF09, 0xFF0C, 0xFF1A, 0xFF1F};
    for (int index = 0; index < UI_COUNT(closing); index++) {
        if (closing[index] == character) {
            return true;
        }
    }
    return false;
}

/**
 * @brief Whether a byte stands between two words and is not printed itself.
 * @param character the byte
 * @return true for a space and a line feed
 */
static bool is_break(char character) { return character == ' ' || character == '\n'; }

/**
 * @brief Finds the end of a word. A hyphen ends its word.
 * @param text   the text
 * @param length bytes of the text
 * @param from   start of the word in bytes
 * @return the position behind it in bytes
 */
static size_t word_end(const char *text, size_t length, size_t from) {
    size_t at = from;
    bool wide = false;
    while (at < length) {
        size_t next = at;
        const int character = ui_text_next(text, length, &next);
        if (character == ' ' || character == '\n' || (at > from && (wide || is_wide(character)) && !is_closing(character))) {
            return at;
        }
        if (character == '-') {
            return next;
        }
        wide = is_wide(character);
        at = next;
    }
    return at;
}

float ui_text_widest_word(const ui_lettering *lettering, const char *text) {
    const size_t length = strlen(text);
    float widest = 0.0F;
    for (size_t at = 0U; at < length;) {
        const size_t end = word_end(text, length, at);
        widest = fmaxf(widest, ui_text_width(lettering, &text[at], end - at));
        at = is_break(text[end]) ? end + 1U : end;
    }
    return widest;
}

/**
 * @brief Finds the end of a line. A word wider than the line breaks wherever it has to, after one character at least.
 * @param lettering the lettering
 * @param text      the text
 * @param length    bytes of the text
 * @param from      start of the line in bytes
 * @param room      width of the line in points
 * @return the position behind it in bytes
 */
static size_t line_end(const ui_lettering *lettering, const char *text, size_t length, size_t from, float room) {
    size_t end = word_end(text, length, from);
    float width = ui_text_width(lettering, &text[from], end - from);
    if (width > room) {
        size_t one = from;
        (void)ui_text_next(text, length, &one);
        const size_t fits = fitting(lettering, &text[from], room);
        return fits > 0U ? from + fits : one;
    }
    while (end < length && text[end] != '\n') {
        const size_t next = word_end(text, length, text[end] == ' ' ? end + 1U : end);
        width += ui_text_width(lettering, &text[end], next - end);
        if (width > room) {
            break;
        }
        end = next;
    }
    return end;
}

size_t ui_text_break(const ui_lettering *lettering, const char *text, size_t length, size_t from, float room, size_t *next) {
    const size_t end = line_end(lettering, text, length, from, room);
    *next = end < length && is_break(text[end]) ? end + 1U : end;
    return end;
}

int ui_text_block(ui_target *target, const ui_lettering *lettering, float line, const char *text, ui_rect rect, bool centered,
                  int max_lines) {
    const size_t length = strlen(text);
    int lines = 0;
    for (size_t at = 0U; at < length && lines < max_lines; lines++) {
        size_t next = at;
        const size_t end = ui_text_break(lettering, text, length, at, rect.w, &next);
        if (target != NULL) {
            const float y = rect.y + (float)lines * line;
            const bool cut = lines + 1 == max_lines && end < length && text[end] != '\n';
            const float w =
                cut ? ui_text_line_width(lettering, &text[at], rect.w) : ui_text_width(lettering, &text[at], end - at);
            const float x = centered ? rect.x + (rect.w - w) / 2.0F : rect.x;
            if (cut) {
                ui_text_line(target, lettering, line, &text[at], rect.w, x, y);
            } else {
                ui_text_path(target, lettering, line, &text[at], end - at, x, y);
            }
        }
        at = next;
    }
    return lines;
}
