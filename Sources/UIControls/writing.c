/**
 * @file writing.c
 * @brief A line somebody writes. It keeps the place of every edge between two characters, so a press finds its place without the
 * host.
 */
#include "host-line.h"
#include "lettering.h"
#include "motion.h"
#include "shades.h"
#include <controls/lamp.h>
#include <controls/writing.h>
#include <kit/number.h>
#include <stdlib.h>

/** @brief What stands for a hidden character. */
#define HIDDEN_CHARACTER "•"
/** @brief Bytes of it. */
#define HIDDEN_BYTES (sizeof HIDDEN_CHARACTER - 1U)
/** @brief The first byte that is printed. Those below it only control something. */
#define FIRST_PRINTED 0x20U
/** @brief Opacity of the ground of the selected characters. */
#define SELECTION_SHARE 0.35F
/** @brief Width of the mark in points. */
#define MARK_WIDTH 2.0F
/** @brief Radius of its ends in points. */
#define MARK_CORNER 1.0F
/** @brief The most parts of a line. */
#define MOST_PARTS 4

/** @brief The course of a blinking mark: it stands half a second, and is gone for a little less. */
static const ui_moment BLINK[] = {{0.0, 0.0F, 0.0F, 1.0F, 1.0F, 0.0F, 1.0F},
                                  {0.5, 0.0F, 0.0F, 1.0F, 1.0F, 0.0F, 1.0F},
                                  {0.58, 0.0F, 0.0F, 1.0F, 1.0F, 0.0F, 0.0F},
                                  {0.92, 0.0F, 0.0F, 1.0F, 1.0F, 0.0F, 0.0F},
                                  {1.0, 0.0F, 0.0F, 1.0F, 1.0F, 0.0F, 1.0F}};

/** @brief What a line remembers. */
typedef struct {
    control_writing shown; /**< @brief The last state, without its text. */
    char *text;            /**< @brief What is printed, or NULL before the first state. Never the characters of a hidden text. */
    float *edges;          /**< @brief Where each character begins, and where the last one ends, in points from the first one. */
    int count;             /**< @brief Number of characters. */
    ui_dots dots;          /**< @brief The text from the host, empty when the font has all of it. */
    float shift;           /**< @brief How far the text has moved to the left, in points. */
    uint32_t picture;      /**< @brief Number of the picture of the text, #UI_PICTURE_NONE before the first state. */
    uint32_t selection;    /**< @brief Number of the picture of the selection. */
    uint32_t mark;         /**< @brief Number of the picture of the mark, which is as high as a line. */
    ui_course course;      /**< @brief How the mark blinks. */
} remembered;

/**
 * @brief Counts the characters of a text.
 * @param text the text
 * @return the number, not above #CONTROL_WRITING_MOST + 1
 */
static int count_of(const char *text) {
    const size_t length = strlen(text);
    int count = 0;
    for (size_t at = 0U; at < length && count <= CONTROL_WRITING_MOST; count++) {
        (void)ui_text_next(text, length, &at);
    }
    return count;
}

/**
 * @brief Whether a state can be shown, as ui_kind::fits says.
 * @param given the state, a ::control_writing
 * @return false when a number of it is out of range or the text is too long
 */
static bool fits(const void *given) {
    const control_writing *const state = given;
    const bool sized = ui_side_fits(state->width, 0.0F) && state->width > 2.0F * CONTROL_WRITING_MARGIN &&
                       ui_side_fits(state->height, 0.0F) && state->height >= state->type.line;
    if (!control_is_metal(state->metal) || !control_is_type(&state->type) || !sized || state->text == NULL) {
        return false;
    }
    const int count = count_of(state->text);
    return count <= CONTROL_WRITING_MOST && state->mark >= 0 && state->mark <= count && state->anchor >= 0 &&
           state->anchor <= count;
}

/**
 * @brief The text of a state as it is printed. Every character keeps its place, so a line break within it becomes a space.
 * @param state the state
 * @param count its characters
 * @return the text, which free() releases, or NULL when memory runs out
 */
static char *printed_text(const control_writing *state, int count) {
    const size_t length = state->hidden ? (size_t)count * HIDDEN_BYTES : strlen(state->text);
    char *const text = malloc(length + 1U);
    if (text == NULL) {
        return NULL;
    }
    if (state->hidden) {
        for (int index = 0; index < count; index++) {
            memcpy(&text[(size_t)index * HIDDEN_BYTES], HIDDEN_CHARACTER, HIDDEN_BYTES);
        }
    } else {
        for (size_t index = 0U; index < length; index++) {
            text[index] = (uint8_t)state->text[index] < FIRST_PRINTED ? ' ' : state->text[index];
        }
    }
    text[length] = '\0';
    return text;
}

/**
 * @brief Where the characters of a text begin, in the font.
 * @param type  how it is set
 * @param text  the text
 * @param count its characters
 * @param edges receives the places, one more than there are characters
 */
static void measure_font(const control_type *type, const char *text, int count, float *edges) {
    const ui_lettering lettering = control_lettering(type);
    const size_t length = strlen(text);
    size_t at = 0U;
    edges[0] = 0.0F;
    for (int index = 0; index < count && at < length; index++) {
        const size_t from = at;
        (void)ui_text_next(text, length, &at);
        size_t behind = at;
        if (behind < length) {
            (void)ui_text_next(text, length, &behind);
        }
        // What the next character adds is taken away again, so that the room between both counts
        const float both = ui_text_width(&lettering, &text[from], behind - from);
        const float after = behind > at ? ui_text_width(&lettering, &text[at], behind - at) : 0.0F;
        edges[index + 1] = edges[index] + both - after;
    }
}

/**
 * @brief The same as the host sets it.
 * @param type    how it is set
 * @param text    the text
 * @param count   its characters
 * @param letters help of the host, which can draw
 * @param edges   receives the places
 */
static void measure_host(const control_type *type, const char *text, int count, const ui_letters *letters, float *edges) {
    const size_t length = strlen(text);
    size_t at = 0U;
    edges[0] = 0.0F;
    for (int index = 0; index < count; index++) {
        (void)ui_text_next(text, length, &at);
        const ui_letters_line line = control_host_line(type, text, at);
        const float end = (float)letters->draw(letters->host, &line, 0, NULL) / (float)CONTROL_DOTS_PER_POINT;
        edges[index + 1] = ui_number_most(end, edges[index]);
    }
}

/**
 * @brief Takes another text over.
 * @param line    the line
 * @param state   the new state
 * @param letters help of the host
 * @param changed becomes true when the text looks different
 * @return false when memory runs out. The line then stays as it was
 */
static bool take_text(remembered *line, const control_writing *state, const ui_letters *letters, bool *changed) {
    const int count = count_of(state->text);
    char *const text = printed_text(state, count);
    const bool same = text != NULL && ui_text_same(line->text, text) && control_same_type(&line->shown.type, &state->type);
    if (same) {
        free(text);
        return true;
    }
    float *const edges = calloc((size_t)count + 1U, sizeof *edges);
    if (text == NULL || edges == NULL) {
        free(text);
        free(edges);
        return false;
    }
    ui_dots_close(&line->dots);
    if (letters->draw != NULL && ui_text_lacks(state->type.font, text)) {
        const ui_letters_line whole = control_host_line(&state->type, text, strlen(text));
        (void)ui_dots_open(&line->dots, letters, &whole);
        measure_host(&state->type, text, count, letters, edges);
    } else {
        measure_font(&state->type, text, count, edges);
    }
    free(line->text);
    free(line->edges);
    line->text = text;
    line->edges = edges;
    line->count = count;
    *changed = true;
    return true;
}

/**
 * @brief Where an edge between two characters lies.
 * @param line the line
 * @param edge the edge. One beyond the text means its end
 * @return the place in points from the first character
 */
static float edge_place(const remembered *line, int edge) {
    const int last = line->count > 0 ? line->count : 0;
    return line->edges[edge >= 0 && edge < last ? edge : last];
}

/**
 * @brief How far the text has to move so that the mark is in sight, and no room stays empty behind it.
 * @param line  the line with its new text
 * @param state its new state
 * @return the distance to the left in points
 */
static float shift_for(const remembered *line, const control_writing *state) {
    if (!state->active) {
        return 0.0F;
    }
    const float room = state->width - 2.0F * CONTROL_WRITING_MARGIN - MARK_WIDTH;
    const float mark = edge_place(line, state->mark);
    const float seen = ui_number_most(ui_number_least(line->shift, mark), mark - room);
    return ui_number_within(seen, ui_number_most(edge_place(line, line->count) - room, 0.0F));
}

/**
 * @brief Adds the ground of the selected characters.
 * @param line  the line
 * @param room  where the text is seen
 * @param next  receives the part
 * @return the place for the next part
 */
static ui_part *add_selection(const remembered *line, ui_rect room, ui_part *next) {
    const control_writing *const state = &line->shown;
    const int first = state->mark < state->anchor ? state->mark : state->anchor;
    const int last = state->mark < state->anchor ? state->anchor : state->mark;
    const float left = ui_number_most(edge_place(line, first) - line->shift, 0.0F);
    const float right = ui_number_least(edge_place(line, last) - line->shift, room.w);
    if (!state->active || right <= left) {
        return next;
    }
    *next = (ui_part){
        .name = CONTROL_WRITING_SELECTION, .picture = line->selection, .place = {room.x + left, room.y, right - left, room.h}};
    return next + 1;
}

/**
 * @brief Arranges a line, as ui_kind::arrange says.
 * @param memory  the line
 * @param given   its new state, a ::control_writing
 * @param time    now
 * @param letters help of the host with characters the font lacks
 * @param parts   receives its parts
 * @return the parts, or #UI_ARRANGED_NOT when memory runs out
 */
static ui_arranged arrange(void *memory, const void *given, double time, const ui_letters *letters, ui_part *parts) {
    remembered *const line = memory;
    const control_writing *const state = given;
    const control_writing before = line->shown;
    bool changed = false;
    if (!take_text(line, state, letters, &changed)) {
        return (ui_arranged){UI_ARRANGED_NOT, INFINITY};
    }
    const float shift = shift_for(line, state);
    const bool moved = changed || state->mark != before.mark || state->active != before.active;
    const bool selected = state->mark != before.mark || state->anchor != before.anchor || state->active != before.active;
    const bool resized = fabsf(state->width - before.width) > 0.0F || fabsf(state->height - before.height) > 0.0F;
    const bool shifted = fabsf(shift - line->shift) > 0.0F;
    const bool inked = state->metal != before.metal || state->locked != before.locked;
    line->picture = ui_picture_number(line->picture, changed || resized || shifted || inked);
    line->selection = ui_picture_number(line->selection, changed || resized || shifted || selected);
    line->mark = ui_picture_number(line->mark, fabsf(state->type.line - before.type.line) > 0.0F);
    if (moved || line->course.moments == NULL) {
        line->course = (ui_course){BLINK, UI_COUNT(BLINK), time, true};
    }
    line->shift = shift;
    line->shown = *state;
    line->shown.text = NULL;

    const ui_rect room = {CONTROL_WRITING_MARGIN, (state->height - state->type.line) / 2.0F,
                          state->width - 2.0F * CONTROL_WRITING_MARGIN, state->type.line};
    ui_part *next = parts;
    *next++ = (ui_part){.name = CONTROL_WRITING_FIELD,
                        .place = {0.0F, 0.0F, state->width, state->height},
                        .touch = UI_TOUCH_TAKES,
                        .aid = {.role = UI_AID_FIELD, .disabled = state->locked}};
    next = add_selection(line, room, next);
    if (line->count > 0) {
        *next++ = (ui_part){.name = CONTROL_WRITING_TEXT, .picture = line->picture, .place = room};
    }
    if (state->active && state->mark == state->anchor) {
        *next++ = (ui_part){.name = CONTROL_WRITING_MARK,
                            .picture = line->mark,
                            .place = {room.x + edge_place(line, state->mark) - shift, room.y, MARK_WIDTH, room.h},
                            .course = state->still ? NULL : &line->course};
    }
    return (ui_arranged){(int)(next - parts), INFINITY};
}

/**
 * @brief Paints a part of a line, as ui_kind::paint says.
 * @param memory the line
 * @param part   the part
 * @param target its clear picture
 */
static void paint(const void *memory, const ui_part *part, ui_target *target) {
    const remembered *const line = memory;
    if (part->name == CONTROL_WRITING_MARK) {
        ui_draw_round_rect(target, ui_target_area(target), MARK_CORNER, ui_color_rgb(CONTROL_RED_LIGHT, 1.0F));
        return;
    }
    if (part->name == CONTROL_WRITING_SELECTION) {
        ui_draw_round_rect(target, ui_target_area(target), 0.0F, ui_color_rgb(CONTROL_RED_LIGHT, SELECTION_SHARE));
        return;
    }
    const control_writing *const state = &line->shown;
    const ui_color ink = control_ink_color(CONTROL_PRINT_INK, CONTROL_GRAY_CAP, state->metal, state->locked);
    if (line->dots.coverage != NULL) {
        control_draw_dots(target, &line->dots, -line->shift, ink);
        return;
    }
    const ui_lettering lettering = control_lettering(&state->type);
    ui_text_path(target, &lettering, state->type.line, line->text, strlen(line->text), -line->shift, 0.0F);
    ui_draw_path(target, ink);
}

/**
 * @brief The edge between two characters that is closest to a place.
 * @param line the line
 * @param x    the place on the surface in points
 * @return the edge, 0 to the number of characters
 */
static int edge_at(const remembered *line, float x) {
    const float place = x - CONTROL_WRITING_MARGIN + line->shift;
    int closest = 0;
    for (int index = 1; index <= line->count; index++) {
        if (fabsf(line->edges[index] - place) < fabsf(line->edges[closest] - place)) {
            closest = index;
        }
    }
    return closest;
}

/**
 * @brief Answers a press, as ui_kind::press says.
 * @param memory the line
 * @param part   the field, or NULL
 * @param press  what happened. An aid that chooses the field writes on at its end
 * @return where the mark goes, or nothing
 */
static ui_action press_line(void *memory, const ui_part *part, const ui_press *press) {
    (void)part;
    const remembered *const line = memory;
    if (press->step == UI_PRESS_DOWN) {
        return (ui_action){CONTROL_WRITING_PLACED, (float)edge_at(line, press->x)};
    }
    if (press->step == UI_PRESS_CHOSEN) {
        return (ui_action){CONTROL_WRITING_PLACED, (float)line->count};
    }
    if (press->step == UI_PRESS_MOVED && edge_at(line, press->x) != line->shown.mark) {
        return (ui_action){CONTROL_WRITING_EXTENDED, (float)edge_at(line, press->x)};
    }
    return (ui_action){UI_ACTION_NONE, 0.0F};
}

/**
 * @brief Releases what a line holds, as ui_kind::close says.
 * @param memory the line
 */
static void close(void *memory) {
    remembered *const line = memory;
    free(line->text);
    free(line->edges);
    ui_dots_close(&line->dots);
}

const ui_kind *control_writing_kind(void) {
    static const ui_kind kind = {.memory = sizeof(remembered),
                                 .most_parts = MOST_PARTS,
                                 .fits = fits,
                                 .arrange = arrange,
                                 .paint = paint,
                                 .press = press_line,
                                 .close = close};
    return &kind;
}
