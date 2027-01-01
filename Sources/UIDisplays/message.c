/**
 * @file message.c
 * @brief A message in an empty list or in place of the analyzer.
 */
#include "panes.h"
#include "shortened.h"
#include "surface.h"
#include <displays/message.h>
#include <kit/text.h>
#include <stdlib.h>

/** @brief Bytes at hand for a short label, including an ellipsis and the closing zero. */
#define SHORT_BYTES 128
/** @brief Rows from the middle to the message, alone or above a word to try again. */
enum { ALONE_RISE = 4, RETRY_RISE = 10 };
/** @brief Lit columns beside that word, rows above it and the height of its ground. */
enum { RETRY_SIDE = 6, RETRY_TOP = 2, RETRY_ROWS = 11 };

bool display_write_shortened(display *shown, const char *text, display_area area, display_tone tone, bool center,
                             const ui_letters *letters) {
    const display_lettering lettering = {.tone = tone};
    char local[SHORT_BYTES];
    char *longer = NULL;
    if (!display_text_cut(text, area.columns, lettering, letters, local, sizeof local)) {
        longer = display_text_shortened(text, area.columns, lettering, letters);
        if (longer == NULL) {
            return false;
        }
    }
    const char *const cut = longer != NULL ? longer : local;
    const int left = center ? (area.columns - display_text_columns(cut, lettering, letters)) / 2 : 0;
    display_write(shown, cut, area.column + left, area.row, lettering, letters);
    free(longer);
    return true;
}

/**
 * @brief Whether the message has words and room for them.
 * @param message the message, or NULL
 * @param columns width of the field, at least one
 * @return true for words with a valid tone and inset
 */
static bool fits_message(const display_message *message, int columns) {
    return message != NULL && message->text != NULL && (int)message->tone >= DISPLAY_GHOST &&
           (int)message->tone <= DISPLAY_PEAK && message->inset >= 0 && message->inset <= (columns - 1) / 2;
}

bool display_write_message(display *shown, const display_message *message, const ui_letters *letters) {
    if (shown == NULL || !fits_message(message, display_columns(shown))) {
        return false;
    }
    const int columns = display_columns(shown);
    const int middle = display_rows(shown) / 2;
    const int row = middle - (message->retry == NULL ? ALONE_RISE : RETRY_RISE);
    if (message->inset > 0) {
        const display_area line = {message->inset, row, columns - 2 * message->inset, 1};
        if (!display_write_shortened(shown, message->text, line, message->tone, true, letters)) {
            return false;
        }
    } else {
        const display_lettering lettering = {.tone = message->tone};
        const int left = (columns - display_text_columns(message->text, lettering, letters)) / 2;
        display_write(shown, message->text, left, row, lettering, letters);
    }
    if (message->retry != NULL) {
        const display_lettering word = {.tone = DISPLAY_GHOST};
        const int width = display_text_columns(message->retry, word, letters);
        const int left = (columns - width) / 2;
        display_light(shown, (display_area){left - RETRY_SIDE, middle, width + 2 * RETRY_SIDE, RETRY_ROWS}, DISPLAY_BRIGHT, 1.0);
        display_write(shown, message->retry, left, middle + RETRY_TOP, word, letters);
    }
    return true;
}

/** @brief A notice keeps a picture of the words, independent of the bars behind them. */
typedef struct {
    display *dots;     /**< @brief The rows needed for the words. */
    char *text;        /**< @brief Copy of the message. */
    char *retry;       /**< @brief Copy of the word below it, or NULL without one. */
    display_tone tone; /**< @brief Brightness of the message. */
    int inset;         /**< @brief Columns beside it. */
    uint32_t picture;  /**< @brief Number of the picture. */
} remembered;

/**
 * @brief Whether the words and field are valid.
 * @param given a ::display_notice
 * @return false for an unknown color, an impossible size or an invalid message
 */
static bool fits(const void *given) {
    const display_notice *const state = given;
    return display_is_phosphor(state->phosphor) && ui_side_fits(display_field_length(state->columns), 0.0F) &&
           ui_side_fits(display_field_length(state->rows), 0.0F) && fits_message(&state->message, state->columns);
}

/**
 * @brief Whether the last picture can stay over the changing bars.
 * @param notice the words so far
 * @param state new state
 * @param rows rows of the picture
 * @return true if only the place of the picture or the bars below it may have changed
 */
static bool same_notice(const remembered *notice, const display_notice *state, int rows) {
    const display_message *const message = &state->message;
    const display *const dots = notice->dots;
    if (dots == NULL || state->phosphor != dots->phosphor || state->columns != dots->columns || rows != dots->rows ||
        message->tone != notice->tone || message->inset != notice->inset) {
        return false;
    }
    const bool same_retry = (message->retry == NULL && notice->retry == NULL) ||
                            (message->retry != NULL && ui_text_same(notice->retry, message->retry));
    return same_retry && ui_text_same(notice->text, message->text);
}

/**
 * @brief Releases the words and their picture.
 * @param memory what the notice remembers
 */
static void close(void *memory) {
    remembered *const notice = memory;
    display_close(notice->dots);
    free(notice->text);
    free(notice->retry);
}

/**
 * @brief Replaces the picture and both words together.
 * @param notice what the notice remembers
 * @param state new state
 * @param rows rows of the picture
 * @param letters help with letters
 * @return false when memory runs out. The last picture then stays
 */
static bool renew(remembered *notice, const display_notice *state, int rows, const ui_letters *letters) {
    const display_message *const message = &state->message;
    remembered next = {
        .dots = display_open(state->columns, rows, state->phosphor), .tone = message->tone, .inset = message->inset};
    bool changed = false;
    if (next.dots == NULL || !ui_text_keep(&next.text, message->text, &changed) ||
        (message->retry != NULL && !ui_text_keep(&next.retry, message->retry, &changed)) ||
        !display_write_message(next.dots, message, letters)) {
        close(&next);
        return false;
    }
    next.picture = ui_picture_number(notice->picture, true);
    close(notice);
    *notice = next;
    return true;
}

/**
 * @brief Centers the words on the same row as display_write_message().
 * @param memory what the notice remembers
 * @param given a ::display_notice
 * @param time unused because the words stand still
 * @param letters help with letters
 * @param parts receives the rows with words
 * @return the part and no next change, or #UI_ARRANGED_NOT when memory runs out
 */
static ui_arranged arrange(void *memory, const void *given, double time, const ui_letters *letters, ui_part *parts) {
    (void)time;
    remembered *const notice = memory;
    const display_notice *const state = given;
    const int needed = state->message.retry == NULL ? display_face_rows(DISPLAY_SMALL) : RETRY_RISE + RETRY_ROWS;
    const int rows = state->rows < needed ? state->rows : needed;
    if (!same_notice(notice, state, rows) && !renew(notice, state, rows, letters)) {
        return (ui_arranged){UI_ARRANGED_NOT, INFINITY};
    }
    const int first = state->rows / 2 - rows / 2;
    const float top = (float)first * DISPLAY_DOT_PITCH;
    const ui_rect place = {0.0F, top, display_field_length(state->columns), display_field_length(rows)};
    parts[0] = (ui_part){.name = DISPLAY_NOTICE_WORDS, .picture = notice->picture, .place = place};
    return (ui_arranged){1, INFINITY};
}

/**
 * @brief Paints the words over the panel, leaving every dot without a letter transparent.
 * @param memory what the notice remembers
 * @param part unused because the notice has only one part
 * @param target its clear picture
 */
static void paint(const void *memory, const ui_part *part, ui_target *target) {
    (void)part;
    const display *const dots = ((const remembered *)memory)->dots;
    display_pane_draw_light(target, dots, (display_area){0, 0, dots->columns, dots->rows}, 0U);
    display_draw_lattice(target, dots->columns, dots->rows);
}

const ui_kind *display_notice_kind(void) {
    static const ui_kind kind = {
        .memory = sizeof(remembered), .most_parts = 1, .fits = fits, .arrange = arrange, .paint = paint, .close = close};
    return &kind;
}
