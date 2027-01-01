/**
 * @file displays.c
 * @brief Makes the displays callable from JavaScript, which only passes numbers and places in memory.
 *
 * Only what takes or returns a structure is wrapped here. The browser calls everything else as it is. It also draws the letters
 * the kit has no pattern for. A page has one thread, and only that one calls the kit.
 */
#include <displays/display.h>
#include <displays/levels.h>
#include <emscripten/emscripten.h>
#include <stdlib.h>
#include <string.h>

/**
 * @brief The browser draws letters. The parameters are the fields of ::ui_letters_line and those of ::ui_draw_letters.
 * @param text     UTF-8 without a closing zero
 * @param length   bytes of `text`
 * @param name     true for the letters of a large name
 * @param size     size of the font in dots
 * @param rows     height of the grid in dots
 * @param baseline rows above the line the letters stand on
 * @param columns  width of the grid, or 0 to measure
 * @param coverage receives a byte for each dot, or NULL to measure
 * @return as ::ui_draw_letters
 */
__attribute__((import_module("env"), import_name("draw_letters"))) extern int
browser_draw_letters(const char *text, size_t length, bool name, float size, int rows, int baseline, int columns,
                     uint8_t *coverage);

/**
 * @brief The browser tells where a text may end. The parameters are those of browser_draw_letters().
 * @param text    UTF-8 without a closing zero
 * @param length  bytes of `text`
 * @param size    size of the font in dots
 * @param rows    height of the grid in dots
 * @param columns the room in dots
 * @return as ::ui_fit_letters
 */
__attribute__((import_module("env"), import_name("fit_letters"))) extern size_t
browser_fit_letters(const char *text, size_t length, float size, int rows, int columns);

/**
 * @brief Hands a line of letters to the browser, see ::ui_draw_letters.
 * @param host     not read
 * @param line     what to draw
 * @param columns  width of the grid, or 0 to measure
 * @param coverage receives the letters, or NULL to measure
 * @return the columns the text needs
 */
static int draw_letters(void *host, const ui_letters_line *line, int columns, uint8_t *coverage) {
    (void)host;
    return browser_draw_letters(line->text, line->length, line->face == UI_LETTERS_NAME, line->size, line->rows, line->baseline,
                                columns, coverage);
}

/**
 * @brief Asks the browser where a line of letters may end, see ::ui_fit_letters.
 * @param host    not read
 * @param line    the text
 * @param columns the room in dots
 * @return the bytes that fit
 */
static size_t fit_letters(void *host, const ui_letters_line *line, int columns) {
    (void)host;
    return browser_fit_letters(line->text, line->length, line->size, line->rows, columns);
}

/** @brief The help of the browser with letters. */
static const ui_letters LETTERS = {draw_letters, NULL, fit_letters};
/** @brief How the picture opened last by page_open_line() moves. */
static display_run last_run;

/**
 * @brief Copies the dots of a display.
 * @param shown  the display
 * @param pixels receives BGRA, #UI_PIXEL_BYTES for each dot
 * @return true
 */
EMSCRIPTEN_KEEPALIVE bool page_copy_dots(const display *shown, uint8_t *pixels) {
    const size_t dots = (size_t)display_columns(shown) * (size_t)display_rows(shown);
    memcpy(pixels, display_dots(shown), dots * UI_PIXEL_BYTES);
    return true;
}

/**
 * @brief Lights a rectangle, see display_light().
 * @param shown    the display
 * @param column   first column
 * @param row      first row
 * @param columns  width
 * @param rows     height
 * @param tone     a ::display_tone
 * @param strength how much of the tone it has, 0 to 1
 */
EMSCRIPTEN_KEEPALIVE void page_light(display *shown, int column, int row, int columns, int rows, int tone, double strength) {
    display_light(shown, (display_area){column, row, columns, rows}, (display_tone)tone, strength);
}

/**
 * @brief Shows a part of another display, see display_show().
 * @param shown   the display
 * @param column  first column of the area
 * @param row     first row of the area
 * @param columns width of the area
 * @param rows    height of the area
 * @param source  the other display
 * @param across  where its first column lies, counted from the area
 * @param down    where its first row lies, counted from the area
 */
EMSCRIPTEN_KEEPALIVE void page_show(display *shown, int column, int row, int columns, int rows, const display *source, int across,
                                    int down) {
    display_show(shown, (display_area){column, row, columns, rows}, source, across, down);
}

/**
 * @brief Writes a text, see display_write().
 * @param shown  the display
 * @param text   the text
 * @param column first column
 * @param row    upper row of its line
 * @param face   a ::display_face
 * @param tone   a ::display_tone
 * @param size   dots of the display for each dot of a letter
 */
EMSCRIPTEN_KEEPALIVE void page_write(display *shown, const char *text, int column, int row, int face, int tone, int size) {
    display_write(shown, text, column, row, (display_lettering){(display_face)face, (display_tone)tone, size}, &LETTERS);
}

/**
 * @brief Width of a text, see display_text_columns().
 * @param text the text
 * @param face a ::display_face
 * @param size dots of the display for each dot of a letter
 * @return the columns
 */
EMSCRIPTEN_KEEPALIVE int page_text_columns(const char *text, int face, int size) {
    return display_text_columns(text, (display_lettering){.face = (display_face)face, .size = size}, &LETTERS);
}

/**
 * @brief Shortens a text, see display_text_cut().
 * @param text    the text
 * @param columns the width
 * @param face    a ::display_face
 * @param cut     receives the text with a closing zero
 * @param room    bytes of `cut`
 * @return the bytes of the shortened text without its closing zero
 */
EMSCRIPTEN_KEEPALIVE size_t page_text_cut(const char *text, int columns, int face, char *cut, size_t room) {
    return display_text_cut(text, columns, (display_lettering){.face = (display_face)face}, &LETTERS, cut, room) ? strlen(cut)
                                                                                                                 : 0U;
}

/**
 * @brief Makes the picture of a line, see display_open_line(). page_run() tells afterwards how it moves.
 * @param text      the text
 * @param length    length of the line in dots
 * @param alignment a ::display_alignment
 * @param still     true for a line whose text never runs
 * @param down      true for a line that runs down
 * @param face      a ::display_face
 * @param tone      a ::display_tone
 * @param phosphor  a ::display_phosphor
 * @return the picture, or NULL
 */
EMSCRIPTEN_KEEPALIVE display *page_open_line(const char *text, int length, int alignment, bool still, bool down, int face,
                                             int tone, int phosphor) {
    const display_line line = {length, (display_alignment)alignment, still, down};
    const display_lettering lettering = {(display_face)face, (display_tone)tone, 1};
    return display_open_line(text, &line, lettering, (display_phosphor)phosphor, &LETTERS, &last_run);
}

/**
 * @brief How the picture opened last by page_open_line() moves.
 * @return the motion. `values.c` tells the page where its numbers lie
 */
EMSCRIPTEN_KEEPALIVE const display_run *page_run(void) { return &last_run; }

/**
 * @brief Where a picture that runs is, see display_run_place().
 * @param start   display_run::start
 * @param steps   display_run::steps
 * @param forward display_run::forward
 * @param seconds the time since it began
 * @return its place in dots
 */
EMSCRIPTEN_KEEPALIVE int page_run_place(int start, int steps, int forward, double seconds) {
    return display_run_place((display_run){start, steps, forward}, seconds);
}

/**
 * @brief Makes levels without any sound.
 * @param count bands in use, 1 to #DISPLAY_MOST_BANDS
 * @return the levels, which `free` releases, or NULL for an invalid count or when memory runs out
 */
EMSCRIPTEN_KEEPALIVE display_levels *page_open_levels(int count) {
    if (count < 1 || count > DISPLAY_MOST_BANDS) {
        return NULL;
    }
    display_levels *const levels = malloc(sizeof *levels);
    if (levels != NULL) {
        *levels = (display_levels){.count = count};
    }
    return levels;
}

/**
 * @brief Makes an empty history for #DISPLAY_OSCILLOSCOPE and #DISPLAY_WATERFALL.
 * @return the history, which `free` releases, or NULL when memory runs out
 */
EMSCRIPTEN_KEEPALIVE display_history *page_open_history(void) { return calloc(1U, sizeof(display_history)); }

/**
 * @brief The heights of the bars.
 * @param levels the levels
 * @return display_levels::bands
 */
EMSCRIPTEN_KEEPALIVE const float *page_bands(const display_levels *levels) { return levels->bands; }

/**
 * @brief Draws bars from the floor, see display_draw_bars().
 * @param shown  the display
 * @param column first column of the first bar
 * @param row    upper row of a full bar
 * @param rows   rows of a full bar
 * @param levels how high the bars are
 * @param bars   their number
 */
EMSCRIPTEN_KEEPALIVE void page_draw_bars(display *shown, int column, int row, int rows, const display_levels *levels, int bars) {
    display_draw_bars(shown, (display_area){.column = column, .row = row, .rows = rows}, levels, bars, false);
}

/**
 * @brief Draws an analyzer over a whole display, see display_draw_analyzer_style().
 * @param shown   the display
 * @param inset   dots that stay free at every edge except in the waterfall
 * @param levels  the sound
 * @param style   a ::display_style
 * @param history the waves and spectra, or NULL for bars alone
 */
EMSCRIPTEN_KEEPALIVE void page_draw_analyzer(display *shown, int inset, const display_levels *levels, int style,
                                             const display_history *history) {
    display_draw_analyzer_style(shown, inset, levels, NULL, (display_style)style, history);
}
