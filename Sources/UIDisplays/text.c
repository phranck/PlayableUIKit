/**
 * @file text.c
 * @brief Writes, measures and shortens texts. A text is a row of stretches: letters with a pattern, or letters of the host.
 */
#include "characters.h"
#include "faces.h"
#include "surface.h"
#include <kit/kind.h>
#include <kit/text.h>
#include <stdlib.h>
#include <string.h>

/** @brief Unicode code of #UI_ELLIPSIS. */
#define ELLIPSIS_CODE 0x2026U
/** @brief Empty columns behind letters of the host. */
#define HOST_GAP 1

/** @brief A text that is being read in one lettering. */
typedef struct {
    const char *text;          /**< @brief The text. */
    size_t length;             /**< @brief Its bytes. */
    const display_form *form;  /**< @brief The lettering. */
    const ui_letters *letters; /**< @brief Help of the host, or NULL. */
    bool whole;                /**< @brief True when all of it comes from the host. */
} reading;

/** @brief Letters that follow each other and all have a pattern, or all come from the host. */
typedef struct {
    size_t begin; /**< @brief First byte. */
    size_t end;   /**< @brief Byte behind the last one. */
    bool foreign; /**< @brief True for letters of the host. They stay in one piece, because they may join or run the other way. */
    int columns;  /**< @brief Columns from its first one to that of the next stretch. */
    int gap;      /**< @brief How many of them are empty at the end. */
} stretch;

/**
 * @brief Whether a character has to come from the host.
 * @param form the lettering
 * @param sign the character
 * @return true for one that is seen and has no pattern
 */
static bool is_foreign(const display_form *form, const display_character *sign) {
    return sign->marked || (sign->seen && display_form_letter(form, sign->code) == NULL);
}

/**
 * @brief Begins to read a text.
 *
 * Only the host knows the order of words that run in both directions. Latin letters with a mark no pattern has, as in Vietnamese,
 * would stand out between the others.
 *
 * @param text    the text
 * @param length  its bytes
 * @param face    the lettering
 * @param letters help of the host, or NULL
 * @return the reading
 */
static reading read_text(const char *text, size_t length, display_face face, const ui_letters *letters) {
    reading read = {text, length, display_form_of(face), letters, display_characters_run_both_ways(text, length)};
    for (size_t at = 0U; at < length && !read.whole;) {
        const display_character sign = display_character_at(text, length, at);
        read.whole = is_foreign(read.form, &sign) && display_character_is_marked_latin(&sign);
        at = sign.end;
    }
    return read;
}

/**
 * @brief Letters of the host as a line it can draw.
 * @param read what is read
 * @param part the letters
 * @return the line
 */
static ui_letters_line line_of(const reading *read, const stretch *part) {
    const display_form *const form = read->form;
    return (ui_letters_line){
        read->text + part->begin, part->end - part->begin, form->host_face, form->size, form->rows, form->base};
}

/**
 * @brief Measures a stretch.
 * @param read what is read
 * @param part the stretch, whose columns are filled in
 */
static void measure(const reading *read, stretch *part) {
    if (part->foreign) {
        const ui_letters_line line = line_of(read, part);
        const bool drawn = read->letters != NULL && read->letters->draw != NULL;
        const int columns = drawn ? read->letters->draw(read->letters->host, &line, 0, NULL) : 0;
        if (columns > 0) {
            // A text that is too wide to be drawn still takes room, so that it can be shortened
            part->columns = (columns <= UI_DOTS_WIDEST ? columns : UI_DOTS_WIDEST + 1) + HOST_GAP;
            part->gap = HOST_GAP;
        }
        return;
    }
    for (size_t at = part->begin; at < part->end;) {
        const display_character sign = display_character_at(read->text, part->end, at);
        const display_letter *const letter = sign.seen ? display_form_letter(read->form, sign.code) : NULL;
        if (letter != NULL) {
            part->columns += letter->advance;
            part->gap = letter->advance - letter->columns;
        }
        at = sign.end;
    }
}

/**
 * @brief Finds the stretch that begins at a byte. Blanks and signs between two letters of the host, or behind the last one of a
 * text, belong to them.
 * @param read  what is read
 * @param begin the byte, below the length of the text
 * @return the stretch with its columns
 */
static stretch stretch_at(const reading *read, size_t begin) {
    stretch part = {begin, begin, read->whole, 0, 0};
    size_t at = read->whole ? read->length : begin;
    while (at < read->length) {
        const display_character sign = display_character_at(read->text, read->length, at);
        const bool foreign = is_foreign(read->form, &sign);
        if (at == begin) {
            part.foreign = foreign;
        } else if (foreign != part.foreign && !(part.foreign && display_character_is_neutral(&sign))) {
            break;
        }
        at = sign.end;
        if (foreign == part.foreign) {
            part.end = at;
        }
    }
    if (at == read->length) {
        part.end = at;
    }
    measure(read, &part);
    return part;
}

/**
 * @brief Width of a text in any lettering but the digits.
 * @param read the text
 * @return the columns, without the empty ones at its end
 */
static int columns_of(const reading *read) {
    int columns = 0;
    int gap = 0;
    for (size_t at = 0U; at < read->length;) {
        const stretch part = stretch_at(read, at);
        columns += part.columns;
        gap = part.columns > 0 ? part.gap : gap;
        at = part.end;
    }
    return columns - gap;
}

/**
 * @brief The dots of a letter at a size.
 * @param lettering the lettering
 * @return 1 for all but the small one
 */
static int size_of(display_lettering lettering) {
    return lettering.face == DISPLAY_SMALL && lettering.size > 1 ? lettering.size : 1;
}

int display_face_rows(display_face face) { return face == DISPLAY_NUMBER ? DISPLAY_NUMBER_ROWS : display_form_of(face)->rows; }

int display_text_columns(const char *text, display_lettering lettering, const ui_letters *letters) {
    if (lettering.face == DISPLAY_NUMBER) {
        return display_number_columns(text);
    }
    const reading read = read_text(text, strlen(text), lettering.face, letters);
    return columns_of(&read) * size_of(lettering);
}

/**
 * @brief Writes letters that have a pattern.
 * @param shown  the display
 * @param read   what is read
 * @param part   the letters
 * @param column their first column
 * @param row    the upper row of their line
 * @param size   dots of the display for each dot of a letter
 * @param pixel  the pixel of the dots
 */
static void write_patterns(display *shown, const reading *read, const stretch *part, int column, int row, int size,
                           uint32_t pixel) {
    for (size_t at = part->begin; at < part->end;) {
        const display_character sign = display_character_at(read->text, part->end, at);
        const display_letter *const letter = sign.seen ? display_form_letter(read->form, sign.code) : NULL;
        at = sign.end;
        if (letter == NULL) {
            continue;
        }
        for (int down = 0; down < read->form->rows; down++) {
            for (int across = 0; across < letter->columns; across++) {
                if (display_letter_lights(letter, across, down)) {
                    display_fill(shown, (display_area){column + across * size, row + down * size, size, size}, pixel);
                }
            }
        }
        column += letter->advance * size;
    }
}

/**
 * @brief Writes letters of the host, each dot as bright as it is covered.
 * @param shown  the display
 * @param read   what is read
 * @param part   the letters
 * @param column their first column
 * @param row    the upper row of their line
 * @param size   dots of the display for each dot of a letter
 * @param tone   the brightness
 */
static void write_foreign(display *shown, const reading *read, const stretch *part, int column, int row, int size,
                          display_tone tone) {
    const ui_letters_line line = line_of(read, part);
    ui_dots dots = {0};
    if (part->columns == 0 || !ui_dots_open(&dots, read->letters, &line)) {
        return;
    }
    for (int down = 0; down < dots.rows; down++) {
        for (int across = 0; across < dots.columns; across++) {
            const uint8_t covered = dots.coverage[(size_t)down * (size_t)dots.columns + (size_t)across];
            if (covered != 0U) {
                display_light(shown, (display_area){column + across * size, row + down * size, size, size}, tone,
                              (double)covered / (double)UINT8_MAX);
            }
        }
    }
    ui_dots_close(&dots);
}

void display_write(display *shown, const char *text, int column, int row, display_lettering lettering,
                   const ui_letters *letters) {
    const uint32_t pixel = display_pixel(shown->phosphor, lettering.tone, 1.0);
    if (lettering.face == DISPLAY_NUMBER) {
        display_number_write(shown, text, column, row, pixel);
        return;
    }
    const int size = size_of(lettering);
    const reading read = read_text(text, strlen(text), lettering.face, letters);
    for (size_t at = 0U; at < read.length;) {
        const stretch part = stretch_at(&read, at);
        if (part.foreign) {
            write_foreign(shown, &read, &part, column, row, size, lettering.tone);
        } else {
            write_patterns(shown, &read, &part, column, row, size, pixel);
        }
        column += part.columns * size;
        at = part.end;
    }
}

/**
 * @brief How many bytes of letters of the host fit into a room together with an ellipsis.
 * @param read    what is read
 * @param part    the letters
 * @param columns the room
 * @return the bytes, fewer than those of the letters
 */
static size_t foreign_bytes_within(const reading *read, const stretch *part, int columns) {
    if (read->letters == NULL || read->letters->fit == NULL) {
        return 0U;
    }
    const ui_letters_line line = line_of(read, part);
    const size_t fits = read->letters->fit(read->letters->host, &line, columns);
    return fits < line.length ? fits : 0U;
}

/**
 * @brief How many bytes of a text fit into a room together with an ellipsis.
 * @param read    the text
 * @param columns the room
 * @return the bytes
 */
static size_t bytes_within(const reading *read, int columns) {
    const display_letter *const dots = display_form_letter(read->form, ELLIPSIS_CODE);
    const int ellipsis = dots != NULL ? dots->columns : 0;
    for (size_t at = 0U; at < read->length;) {
        const stretch part = stretch_at(read, at);
        if (part.columns + ellipsis <= columns) {
            columns -= part.columns;
            at = part.end;
            continue;
        }
        if (part.foreign) {
            return at + foreign_bytes_within(read, &part, columns);
        }
        while (at < part.end) {
            const display_character sign = display_character_at(read->text, part.end, at);
            const display_letter *const letter = sign.seen ? display_form_letter(read->form, sign.code) : NULL;
            columns -= letter != NULL ? letter->advance : 0;
            if (columns < ellipsis) {
                break;
            }
            at = sign.end;
        }
        return at;
    }
    return read->length;
}

/**
 * @brief Where the last letter of a text begins.
 * @param read the text, of at least one byte
 * @return the bytes before that letter
 */
static size_t bytes_before_last(const reading *read) {
    stretch last = {0};
    for (size_t at = 0U; at < read->length; at = last.end) {
        last = stretch_at(read, at);
    }
    if (last.foreign) {
        return last.begin + foreign_bytes_within(read, &last, UI_DOTS_WIDEST);
    }
    size_t start = last.begin;
    for (size_t at = last.begin; at < last.end;) {
        start = at;
        at = display_character_at(read->text, last.end, at).end;
    }
    return start;
}

bool display_text_cut(const char *text, int columns, display_lettering lettering, const ui_letters *letters, char *cut,
                      size_t room) {
    size_t kept = strlen(text);
    if (room < sizeof UI_ELLIPSIS || kept > room - sizeof UI_ELLIPSIS) {
        return false;
    }
    memcpy(cut, text, kept + 1U);
    if (lettering.face == DISPLAY_NUMBER) {
        return true;
    }
    // One measurement finds the place. Another round is only needed where the rest of a text is wider without its end
    while (kept > 0U && display_text_columns(cut, lettering, letters) > columns) {
        const reading read = read_text(text, kept, lettering.face, letters);
        const size_t fits = bytes_within(&read, columns / size_of(lettering));
        kept = fits < kept ? fits : bytes_before_last(&read);
        memcpy(cut + kept, UI_ELLIPSIS, sizeof UI_ELLIPSIS);
    }
    return true;
}

char *display_text_shortened(const char *text, int columns, display_lettering lettering, const ui_letters *letters) {
    const size_t room = strlen(text) + sizeof UI_ELLIPSIS;
    char *const cut = malloc(room);
    if (cut != NULL) {
        (void)display_text_cut(text, columns, lettering, letters, cut, room);
    }
    return cut;
}
