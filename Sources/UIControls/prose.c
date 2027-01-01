/**
 * @file prose.c
 * @brief A longer text. It keeps where each line begins, so its links have their places without the host.
 */
#include "lettering.h"
#include "shades.h"
#include <controls/lamp.h>
#include <controls/prose.h>
#include <kit/kind.h>
#include <stdlib.h>

/** @brief Points between the letters of a link and the line below them. */
#define LINK_DROP 3.0F
/** @brief Thickness of that line in points. */
#define LINK_LINE 1.0F
/** @brief The most parts of a text. */
#define MOST_PARTS (CONTROL_PROSE_PARAGRAPHS + CONTROL_PROSE_LINKS * CONTROL_PROSE_LINK_LINES)

/** @brief A line of a text. */
typedef struct {
    size_t from;   /**< @brief Where it begins in the text, in bytes. */
    size_t end;    /**< @brief The position behind it. */
    int paragraph; /**< @brief The paragraph it belongs to, from 0. */
} text_line;

/** @brief What a text remembers. */
typedef struct {
    control_prose shown;                           /**< @brief The last state, without its text and links. */
    char *text;                                    /**< @brief The text of that state, or NULL before the first one. */
    text_line *lines;                              /**< @brief Its lines. */
    int count;                                     /**< @brief Number of lines. */
    control_prose_link links[CONTROL_PROSE_LINKS]; /**< @brief Its links. */
    uint32_t picture; /**< @brief Number of all its pictures, #UI_PICTURE_NONE before the first state. */
} remembered;

/**
 * @brief Breaks a text into its lines.
 * @param state the state
 * @param lines receives the lines, or NULL to only count them
 * @param room  number of lines `lines` has room for
 * @return the number of lines
 */
static int break_text(const control_prose *state, text_line *lines, int room) {
    const ui_lettering lettering = control_lettering(&state->type);
    const size_t length = strlen(state->text);
    int count = 0;
    int paragraph = 0;
    for (size_t at = 0U; at < length; count++) {
        size_t next = at;
        const size_t end = ui_text_break(&lettering, state->text, length, at, state->width, &next);
        if (lines != NULL && count < room) {
            lines[count] = (text_line){at, end, paragraph};
        }
        paragraph += state->text[end] == '\n' ? 1 : 0;
        at = next;
    }
    return count;
}

/**
 * @brief Counts the paragraphs of a text.
 * @param text the text
 * @return the number. A line feed at its end begins none
 */
static int paragraphs_of(const char *text) {
    int count = 1;
    for (const char *feed = strchr(text, '\n'); feed != NULL && feed[1] != '\0'; feed = strchr(&feed[1], '\n')) {
        count++;
    }
    return count;
}

/**
 * @brief Whether the text of a state can be broken into lines.
 * @param state the state
 * @return false when there are no words, no font or no room
 */
static bool is_set(const control_prose *state) {
    return control_is_type(&state->type) && ui_side_fits(state->width, 0.0F) && ui_length_fits(state->gap) &&
           state->text != NULL && state->text[0] != '\0';
}

float control_prose_height(const control_prose *state) {
    if (!is_set(state)) {
        return state->type.line;
    }
    return (float)break_text(state, NULL, 0) * state->type.line + (float)(paragraphs_of(state->text) - 1) * state->gap;
}

/**
 * @brief Whether a state can be shown, as ui_kind::fits says.
 * @param given the state, a ::control_prose
 * @return false when a number of it is out of range, there are no words or a link leaves the text
 */
static bool fits(const void *given) {
    const control_prose *const state = given;
    const bool linked = state->link_count == 0 || (state->links != NULL && state->link_count > 0);
    if (!control_is_metal(state->metal) || !is_set(state) || !linked || state->link_count > CONTROL_PROSE_LINKS) {
        return false;
    }
    const size_t length = strlen(state->text);
    for (int index = 0; index < state->link_count; index++) {
        const control_prose_link link = state->links[index];
        if (link.length == 0U || link.length > length || link.from > length - link.length) {
            return false;
        }
    }
    return paragraphs_of(state->text) <= CONTROL_PROSE_PARAGRAPHS && control_prose_height(state) <= UI_LONGEST;
}

/**
 * @brief Whether a state has other links than the last one.
 * @param prose the text
 * @param state the new state
 * @return true when a link looks different
 */
static bool has_other_links(const remembered *prose, const control_prose *state) {
    if (state->link_count != prose->shown.link_count) {
        return true;
    }
    for (int index = 0; index < state->link_count; index++) {
        if (state->links[index].from != prose->links[index].from || state->links[index].length != prose->links[index].length) {
            return true;
        }
    }
    return false;
}

/**
 * @brief Takes another state over.
 * @param prose the text
 * @param state the new state
 * @return false when memory runs out. The text then stays as it was
 */
static bool take(remembered *prose, const control_prose *state) {
    const control_prose *const shown = &prose->shown;
    const bool same = ui_text_same(prose->text, state->text) && control_same_type(&shown->type, &state->type) &&
                      shown->metal == state->metal && !(fabsf(shown->width - state->width) > 0.0F) &&
                      !(fabsf(shown->gap - state->gap) > 0.0F);
    if (same && !has_other_links(prose, state)) {
        return true;
    }
    const int count = break_text(state, NULL, 0);
    text_line *const lines = count > 0 ? calloc((size_t)count, sizeof *lines) : NULL;
    bool changed = false;
    if (lines == NULL || !ui_text_keep(&prose->text, state->text, &changed)) {
        free(lines);
        return false;
    }
    (void)break_text(state, lines, count);
    free(prose->lines);
    prose->lines = lines;
    prose->count = count;
    for (int index = 0; index < state->link_count; index++) {
        prose->links[index] = state->links[index];
    }
    prose->picture = ui_picture_number(prose->picture, true);
    prose->shown = *state;
    prose->shown.text = NULL;
    prose->shown.links = NULL;
    return true;
}

/**
 * @brief Where a line begins, downwards.
 * @param prose the text
 * @param index place of the line
 * @return its upper edge in points
 */
static float line_top(const remembered *prose, int index) {
    return (float)index * prose->shown.type.line + (float)prose->lines[index].paragraph * prose->shown.gap;
}

/**
 * @brief Where the piece of a link on a line lies.
 * @param prose the text
 * @param index place of the line
 * @param link  the link
 * @return the place on the surface, without a width when the link has nothing on this line
 */
static ui_rect link_place(const remembered *prose, int index, control_prose_link link) {
    const text_line line = prose->lines[index];
    const size_t from = link.from > line.from ? link.from : line.from;
    const size_t end = link.from + link.length < line.end ? link.from + link.length : line.end;
    if (from >= end) {
        return (ui_rect){0};
    }
    const ui_lettering lettering = control_lettering(&prose->shown.type);
    return (ui_rect){ui_text_width(&lettering, &prose->text[line.from], from - line.from), line_top(prose, index),
                     ui_text_width(&lettering, &prose->text[from], end - from), prose->shown.type.line};
}

/**
 * @brief Adds the places of a link.
 * @param prose the text
 * @param index place of the link
 * @param next  receives the parts
 * @return the place for the next part
 */
static ui_part *add_link(const remembered *prose, int index, ui_part *next) {
    int pieces = 0;
    for (int line = 0; line < prose->count && pieces < CONTROL_PROSE_LINK_LINES; line++) {
        const ui_rect place = link_place(prose, line, prose->links[index]);
        if (place.w > 0.0F) {
            *next++ = (ui_part){.name = (uint32_t)(CONTROL_PROSE_LINK + index * CONTROL_PROSE_LINK_LINES + pieces),
                                .place = place,
                                .touch = UI_TOUCH_TAKES,
                                .aid = {.role = pieces == 0 ? UI_AID_LINK : UI_AID_NONE}};
            pieces++;
        }
    }
    return next;
}

/**
 * @brief Arranges a text, as ui_kind::arrange says.
 * @param memory  the text
 * @param given   its new state, a ::control_prose
 * @param time    not needed, because a text changes at once
 * @param letters not needed, because the font has every character
 * @param parts   receives its paragraphs and links
 * @return the parts, or #UI_ARRANGED_NOT when memory runs out
 */
static ui_arranged arrange(void *memory, const void *given, double time, const ui_letters *letters, ui_part *parts) {
    (void)time;
    (void)letters;
    remembered *const prose = memory;
    if (!take(prose, given)) {
        return (ui_arranged){UI_ARRANGED_NOT, INFINITY};
    }
    ui_part *next = parts;
    int last = -1;
    for (int index = 0; index < prose->count; index++) {
        const text_line *const line = &prose->lines[index];
        if (line->paragraph != last) {
            last = line->paragraph;
            *next++ = (ui_part){.name = (uint32_t)(CONTROL_PROSE_PARAGRAPH + line->paragraph),
                                .picture = prose->picture,
                                .place = {0.0F, line_top(prose, index), prose->shown.width, 0.0F},
                                .aid = {.role = UI_AID_TEXT}};
        }
        next[-1].place.h += prose->shown.type.line;
    }
    for (int index = 0; index < prose->shown.link_count; index++) {
        next = add_link(prose, index, next);
    }
    return (ui_arranged){(int)(next - parts), INFINITY};
}

/**
 * @brief Paints a paragraph, as ui_kind::paint says.
 * @param memory the text
 * @param part   the paragraph
 * @param target its clear picture
 */
static void paint(const void *memory, const ui_part *part, ui_target *target) {
    const remembered *const prose = memory;
    const control_type *const type = &prose->shown.type;
    const ui_lettering lettering = control_lettering(type);
    // On whole points the thin line stays sharp
    const float base = roundf(ui_text_base(&lettering, type->line, 0.0F));
    const int paragraph = (int)part->name - CONTROL_PROSE_PARAGRAPH;
    for (int index = 0; index < prose->count; index++) {
        const text_line line = prose->lines[index];
        if (line.paragraph != paragraph) {
            continue;
        }
        const float top = line_top(prose, index) - part->place.y;
        ui_text_path(target, &lettering, type->line, &prose->text[line.from], line.end - line.from, 0.0F, top);
        ui_draw_path(target, control_ink_color(CONTROL_PRINT_INK, CONTROL_GRAY_CAP, prose->shown.metal, false));
        for (int link = 0; link < prose->shown.link_count; link++) {
            const ui_rect place = link_place(prose, index, prose->links[link]);
            if (place.w > 0.0F) {
                ui_draw_rect(target, (ui_rect){place.x, top + base + LINK_DROP, place.w, LINK_LINE},
                             ui_color_rgb(CONTROL_RED_LIGHT, 1.0F));
            }
        }
    }
}

/**
 * @brief Answers a press, as ui_kind::press says.
 * @param memory not needed
 * @param part   a piece of a link, or NULL
 * @param press  what happened
 * @return the link once it is lifted on the piece it began on, or an aid chose it
 */
static ui_action press_link(void *memory, const ui_part *part, const ui_press *press) {
    (void)memory;
    const bool lifted = press->step == UI_PRESS_UP && part != NULL && ui_rect_contains(part->place, press->x, press->y);
    if (part == NULL || (!lifted && press->step != UI_PRESS_CHOSEN)) {
        return (ui_action){UI_ACTION_NONE, 0.0F};
    }
    const uint32_t link = (part->name - CONTROL_PROSE_LINK) / CONTROL_PROSE_LINK_LINES;
    return (ui_action){CONTROL_PROSE_FOLLOWED, (float)link};
}

/**
 * @brief Releases what a text holds, as ui_kind::close says.
 * @param memory the text
 */
static void close(void *memory) {
    remembered *const prose = memory;
    free(prose->text);
    free(prose->lines);
}

const ui_kind *control_prose_kind(void) {
    static const ui_kind kind = {.memory = sizeof(remembered),
                                 .most_parts = MOST_PARTS,
                                 .fits = fits,
                                 .arrange = arrange,
                                 .paint = paint,
                                 .press = press_link,
                                 .close = close};
    return &kind;
}
