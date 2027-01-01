/**
 * @file label.c
 * @brief Words in a font of the host, or in dots that the host drew where the font lacks a character.
 */
#include "host-line.h"
#include "lettering.h"
#include "shades.h"
#include <kit/kind.h>
#include <stdlib.h>

/** @brief What a label remembers. */
typedef struct {
    control_label shown; /**< @brief The last state, without its text. */
    char *given;         /**< @brief The text of that state, or NULL before the first one. */
    char *words;         /**< @brief What is printed of it in the font: no characters the font lacks and single spaces. */
    ui_dots dots;        /**< @brief The words from the host, empty when the font has all of them. */
    uint32_t picture;    /**< @brief Number of the picture, #UI_PICTURE_NONE before the first state. */
} remembered;

/**
 * @brief The words of a label as they are printed.
 * @param state its state
 * @return the words, which free() releases, or NULL when memory runs out. A label with more lines keeps the breaks of its text
 */
static char *words_of(const control_label *state) {
    const size_t length = strlen(state->text);
    // The copy of a text needs two bytes more than its characters
    char *const words = malloc(length + 2U);
    char *const lines = malloc(length + 1U);
    if (words == NULL || lines == NULL) {
        free(words);
        free(lines);
        return NULL;
    }
    memcpy(lines, state->text, length + 1U);
    size_t used = 0U;
    for (size_t from = 0U; from <= length;) {
        const size_t line = state->wraps ? strcspn(&lines[from], "\n") : length - from;
        const bool last = from + line == length;
        lines[from + line] = '\0';
        ui_text_clean(state->type.font, &lines[from], &words[used], length + 2U - used);
        used += strlen(&words[used]);
        if (!last) {
            words[used++] = '\n';
        }
        from += line + 1U;
    }
    words[used] = '\0';
    free(lines);
    return words;
}

/**
 * @brief The most lines a label may have, so that its picture can still be painted. The last one then ends in an ellipsis.
 * @param state its state
 * @return the number, at least 1
 */
static int most_lines(const control_label *state) { return state->wraps ? (int)(UI_LONGEST / state->type.line) : 1; }

/**
 * @brief How high words are.
 * @param state the state of their label
 * @param words the words as they are printed, or NULL for one line
 * @return the height in points, at least that of a line
 */
static float height_of(const control_label *state, const char *words) {
    int lines = 1;
    if (state->wraps && words != NULL) {
        const ui_lettering lettering = control_lettering(&state->type);
        const ui_rect room = {0.0F, 0.0F, state->width, 0.0F};
        lines = ui_text_block(NULL, &lettering, state->type.line, words, room, false, most_lines(state));
    }
    return state->type.line * (lines > 1 ? (float)lines : 1.0F);
}

/**
 * @brief Whether a state can be shown, as ui_kind::fits says.
 * @param given the state, a ::control_label
 * @return false when a number of it is out of range or there are no words
 */
static bool fits(const void *given) {
    const control_label *const state = given;
    const bool sided =
        state->side == CONTROL_LEFT || state->side == CONTROL_CENTER || (state->side == CONTROL_RIGHT && !state->wraps);
    return control_is_metal(state->metal) && control_is_ink(state->ink) && control_is_cap_color(state->cap) && sided &&
           control_is_type(&state->type) && ui_side_fits(state->width, 0.0F) && state->text != NULL && state->text[0] != '\0';
}

/**
 * @brief The color of the words.
 * @param state the state of their label
 * @return the color
 */
static ui_color ink_of(const control_label *state) {
    return control_ink_color(state->ink, state->cap, state->metal, state->dimmed);
}

/**
 * @brief Whether two states look different, apart from their texts.
 * @param one   a state
 * @param other another one
 * @return true when they do
 */
static bool differ(const control_label *one, const control_label *other) {
    const bool inked = control_same_color(ink_of(one), ink_of(other));
    const bool set = control_same_type(&one->type, &other->type);
    const bool placed = one->side == other->side && one->wraps == other->wraps && !(fabsf(one->width - other->width) > 0.0F);
    return !inked || !set || !placed;
}

/**
 * @brief Asks the host for a line of words, shortened to the width of the label.
 * @param state   its state
 * @param letters help of the host
 * @param dots    receives the line. It stays empty when the host cannot draw it or does not know where it may end
 */
static void ask_host(const control_label *state, const ui_letters *letters, ui_dots *dots) {
    const int columns = (int)(state->width * (float)CONTROL_DOTS_PER_POINT);
    const size_t length = strlen(state->text);
    char *const words = malloc(length + sizeof UI_ELLIPSIS);
    if (words == NULL) {
        return;
    }
    ui_text_clean(NULL, state->text, words, length + sizeof UI_ELLIPSIS);
    ui_letters_line line = control_host_line(&state->type, words, strlen(words));
    bool whole = letters->draw == NULL || letters->draw(letters->host, &line, 0, NULL) <= columns;
    if (!whole) {
        const size_t kept = letters->fit != NULL ? letters->fit(letters->host, &line, columns) : 0U;
        if (kept > 0U && kept < line.length) {
            memcpy(&words[kept], UI_ELLIPSIS, sizeof UI_ELLIPSIS);
            line.length = kept + sizeof UI_ELLIPSIS - 1U;
            whole = true;
        }
    }
    if (whole) {
        (void)ui_dots_open(dots, letters, &line);
    }
    free(words);
}

/**
 * @brief Arranges a label, as ui_kind::arrange says.
 * @param memory  the label
 * @param given   its new state, a ::control_label
 * @param time    not needed, because a label changes at once
 * @param letters help of the host with characters the font lacks
 * @param parts   receives the words
 * @return its one part, or #UI_ARRANGED_NOT when memory runs out
 */
static ui_arranged arrange(void *memory, const void *given, double time, const ui_letters *letters, ui_part *parts) {
    (void)time;
    remembered *const label = memory;
    const control_label *const state = given;
    if (!ui_text_same(label->given, state->text) || differ(state, &label->shown)) {
        char *const words = words_of(state);
        bool changed = false;
        if (words == NULL || !ui_text_keep(&label->given, state->text, &changed)) {
            free(words);
            return (ui_arranged){UI_ARRANGED_NOT, INFINITY};
        }
        free(label->words);
        label->words = words;
        ui_dots_close(&label->dots);
        if (!state->wraps && ui_text_lacks(state->type.font, state->text)) {
            ask_host(state, letters, &label->dots);
        }
        label->picture = ui_picture_number(label->picture, true);
        label->shown = *state;
        label->shown.text = NULL;
    }
    parts[0] = (ui_part){.name = CONTROL_LABEL_WORDS,
                         .picture = label->picture,
                         .place = {0.0F, 0.0F, state->width, height_of(state, label->words)},
                         .aid = {.role = state->spoken ? UI_AID_TEXT : UI_AID_NONE}};
    return (ui_arranged){1, INFINITY};
}

/**
 * @brief Where a line begins.
 * @param side  where it stands
 * @param room  width of the label in points
 * @param width width of the line
 * @return its left end in points
 */
static float line_start(control_side side, float room, float width) {
    if (side == CONTROL_LEFT) {
        return 0.0F;
    }
    return side == CONTROL_RIGHT ? room - width : (room - width) / 2.0F;
}

/**
 * @brief Paints a label, as ui_kind::paint says.
 * @param memory the label
 * @param part   its only part
 * @param target its clear picture
 */
static void paint(const void *memory, const ui_part *part, ui_target *target) {
    (void)part;
    const remembered *const label = memory;
    const control_label *const state = &label->shown;
    const ui_color ink = ink_of(state);
    if (label->dots.coverage != NULL) {
        const float drawn = (float)label->dots.columns / (float)CONTROL_DOTS_PER_POINT;
        control_draw_dots(target, &label->dots, line_start(state->side, target->w, drawn), ink);
        return;
    }
    const ui_lettering lettering = control_lettering(&state->type);
    const float line = state->type.line;
    if (state->wraps) {
        (void)ui_text_block(target, &lettering, line, label->words, ui_target_area(target), state->side == CONTROL_CENTER,
                            most_lines(state));
    } else {
        const float start = line_start(state->side, target->w, ui_text_line_width(&lettering, label->words, target->w));
        ui_text_line(target, &lettering, line, label->words, target->w, start, 0.0F);
    }
    ui_draw_path(target, ink);
}

/**
 * @brief Releases what a label holds, as ui_kind::close says.
 * @param memory the label
 */
static void close(void *memory) {
    remembered *const label = memory;
    free(label->given);
    free(label->words);
    ui_dots_close(&label->dots);
}

const ui_kind *control_label_kind(void) {
    static const ui_kind kind = {
        .memory = sizeof(remembered), .most_parts = 1, .fits = fits, .arrange = arrange, .paint = paint, .close = close};
    return &kind;
}

float control_label_height(const control_label *state) {
    if (!control_is_type(&state->type) || state->text == NULL) {
        return CONTROL_LEAST_LINE;
    }
    char *const words = state->wraps ? words_of(state) : NULL;
    const float height = height_of(state, words);
    free(words);
    return height;
}

float control_label_width(const control_label *state) {
    if (!control_is_type(&state->type) || state->text == NULL) {
        return 1.0F;
    }
    if (ui_text_lacks(state->type.font, state->text)) {
        return UI_LONGEST;
    }
    char *const words = words_of(state);
    const ui_lettering lettering = control_lettering(&state->type);
    const float width = words != NULL ? ui_text_width(&lettering, words, strlen(words)) : 0.0F;
    free(words);
    return fmaxf(1.0F, ceilf(width));
}
