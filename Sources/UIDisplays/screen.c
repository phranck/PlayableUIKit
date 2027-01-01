/**
 * @file screen.c
 * @brief A screen: it keeps a picture of each text, puts them together, and moves the ones that run.
 */
#include "panes.h"
#include "surface.h"
#include <displays/screen.h>
#include <kit/text.h>
#include <stdlib.h>
#include <string.h>

/** @brief The most parts of a screen. */
#define MOST_PARTS (DISPLAY_SCREEN_TEXT - 1 + DISPLAY_SCREEN_TEXTS)

/** @brief A text as a screen keeps it. */
typedef struct {
    display_text shown; /**< @brief The last state, whose text is not read. */
    char *text;         /**< @brief The text of that state, or NULL before the first one. */
    display *picture;   /**< @brief Its picture. */
    display_run run;    /**< @brief How that moves. */
    double begin;       /**< @brief When it began to run. */
    int place;          /**< @brief Where the picture is, in dots from the beginning of the line. */
    uint32_t number;    /**< @brief Number of the picture of its part. */
    display_area seen;  /**< @brief What of it lies behind the glass, without columns or rows when nothing does. It belongs to
                             remembered::whole and stays when a new state is refused. */
} kept_text;

/** @brief What a screen remembers. */
typedef struct {
    display_pane_memory pane;              /**< @brief The glass, with the dots of everything that rests. */
    display *whole;                        /**< @brief The same dots with the texts that run, or NULL before the first state. */
    kept_text texts[DISPLAY_SCREEN_TEXTS]; /**< @brief The texts. */
} remembered;

/**
 * @brief Whether a text may begin at a column or a row, which may lie beside the display.
 * @param dot the column or the row
 * @return false for one so far away that numbers with it could overflow
 */
static bool is_near(int dot) { return dot >= -DISPLAY_LONGEST && dot <= DISPLAY_LONGEST; }

/**
 * @brief Whether a text can be shown.
 * @param text the text
 * @return false when it is missing or a number of it is out of range
 */
static bool text_fits(const display_text *text) {
    const int face = (int)text->lettering.face;
    const int tone = (int)text->lettering.tone;
    const int alignment = (int)text->line.alignment;
    const bool named = face >= DISPLAY_SMALL && face <= DISPLAY_TINY && tone >= DISPLAY_GHOST && tone <= DISPLAY_PEAK &&
                       alignment >= DISPLAY_LEFT && alignment <= DISPLAY_RIGHT;
    const bool placed =
        is_near(text->column) && is_near(text->row) && text->line.length >= 1 && text->line.length <= DISPLAY_LONGEST;
    const int most = text->line.down ? 1 : DISPLAY_SCREEN_LINES;
    return text->text != NULL && named && placed && text->lines >= 0 && text->lines <= most;
}

/**
 * @brief Whether a state can be shown, as ui_kind::fits says.
 * @param given the state, a ::display_screen
 * @return false when its glass or a text cannot be shown
 */
static bool fits(const void *given) {
    const display_screen *const state = given;
    const bool listed = state->count == 0 || (state->count > 0 && state->texts != NULL);
    if (!display_pane_fits(&state->pane) || !listed || state->count > DISPLAY_SCREEN_TEXTS) {
        return false;
    }
    for (int index = 0; index < state->count; index++) {
        if (!text_fits(&state->texts[index])) {
            return false;
        }
    }
    return true;
}

/**
 * @brief Finds where a line of a text ends.
 * @param rest      what is left of the text, which is as it was afterwards
 * @param columns   the room
 * @param lettering how it looks
 * @param letters   help of the host, or NULL
 * @return the bytes of the line, all when the rest fits. A first word that is too long is a line of its own
 */
static size_t line_end(char *rest, int columns, display_lettering lettering, const ui_letters *letters) {
    size_t end = strcspn(rest, " ");
    for (size_t next = end; rest[next] != '\0';) {
        next += 1U + strcspn(&rest[next + 1U], " ");
        const char behind = rest[next];
        rest[next] = '\0';
        const bool wide = display_text_columns(rest, lettering, letters) > columns;
        rest[next] = behind;
        if (wide) {
            return end;
        }
        end = next;
    }
    return end;
}

/**
 * @brief Writes the lines of a text into a picture.
 * @param picture  receives the lines
 * @param text     how the text stands
 * @param rest     a copy of its words, which is changed
 * @param phosphor color of the light
 * @param letters  help of the host, or NULL
 * @return false when memory runs out
 */
static bool write_lines(display *picture, const display_text *text, char *rest, display_phosphor phosphor,
                        const ui_letters *letters) {
    const display_line line = {.length = text->line.length, .alignment = text->line.alignment, .still = true};
    const int height = display_face_rows(text->lettering.face);
    for (int index = 0; index < text->lines && *rest != '\0'; index++) {
        const size_t end = index < text->lines - 1 ? line_end(rest, line.length, text->lettering, letters) : strlen(rest);
        const char behind = rest[end];
        rest[end] = '\0';
        display_run run = {0};
        display *const written = display_open_line(rest, &line, text->lettering, phosphor, letters, &run);
        if (written == NULL) {
            return false;
        }
        const display_area area = {0, index * (height + DISPLAY_LINE_GAP), line.length, height};
        display_show(picture, area, written, run.start, 0);
        display_close(written);
        rest += end + (behind != '\0' ? 1U : 0U);
    }
    return true;
}

/**
 * @brief Makes the picture of a text that breaks into lines.
 * @param text     the text
 * @param phosphor color of the light
 * @param letters  help of the host, or NULL
 * @return the picture, as wide as the line, or NULL when memory runs out
 */
static display *open_lines(const display_text *text, display_phosphor phosphor, const ui_letters *letters) {
    display_text plain = *text;
    plain.lettering.size = 1;
    const int step = display_face_rows(text->lettering.face) + DISPLAY_LINE_GAP;
    display *picture = display_open(text->line.length, text->lines * step, phosphor);
    char *words = NULL;
    bool changed = false;
    if (picture == NULL || !ui_text_keep(&words, text->text, &changed) ||
        !write_lines(picture, &plain, words, phosphor, letters)) {
        display_close(picture);
        picture = NULL;
    }
    free(words);
    return picture;
}

/**
 * @brief Whether the picture of a text stays the same in another state.
 * @param kept the text so far
 * @param text its new state
 * @return true when words, line and lettering are the same. Its light may differ
 */
static bool same_line(const kept_text *kept, const display_text *text) {
    const display_line one = kept->shown.line;
    const display_line other = text->line;
    const bool alike = one.length == other.length && one.alignment == other.alignment &&
                       (one.still ? 1 : 0) == (other.still ? 1 : 0) && (one.down ? 1 : 0) == (other.down ? 1 : 0);
    return alike && kept->shown.lines == text->lines && kept->shown.lettering.face == text->lettering.face &&
           ui_text_same(kept->text, text->text);
}

/**
 * @brief Brings a text up to date.
 * @param kept    the text
 * @param text     its new state
 * @param phosphor color of the light
 * @param letters  help of the host, or NULL
 * @param time     now
 * @return false when memory runs out. The text then stays as it was
 */
static bool renew(kept_text *kept, const display_text *text, display_phosphor phosphor, const ui_letters *letters, double time) {
    const bool same = same_line(kept, text);
    if (!same || kept->picture->phosphor != phosphor || kept->shown.lettering.tone != text->lettering.tone) {
        display_run run = {0};
        display *const picture = text->lines > 1
                                     ? open_lines(text, phosphor, letters)
                                     : display_open_line(text->text, &text->line, text->lettering, phosphor, letters, &run);
        bool changed = false;
        if (picture == NULL || !ui_text_keep(&kept->text, text->text, &changed)) {
            display_close(picture);
            return false;
        }
        display_close(kept->picture);
        kept->picture = picture;
        kept->run = run;
        kept->number = ui_picture_number(kept->number, true);
        // The same text in another light runs on from where it is
        kept->begin = same ? kept->begin : time;
    }
    kept->shown = *text;
    kept->shown.text = NULL;
    return true;
}

/**
 * @brief The dots a text has for itself.
 * @param kept the text
 * @return its line, or its lines
 */
static display_area area_of(const kept_text *kept) {
    const display_text *const text = &kept->shown;
    return text->line.down ? (display_area){text->column, text->row, kept->picture->columns, text->line.length}
                           : (display_area){text->column, text->row, text->line.length, kept->picture->rows};
}

/**
 * @brief Shows a text on a display.
 * @param shown the display
 * @param kept  the text
 */
static void show(display *shown, const kept_text *kept) {
    const bool down = kept->shown.line.down;
    display_show(shown, area_of(kept), kept->picture, down ? 0 : kept->place, down ? kept->place : 0);
}

/**
 * @brief Moves a text to its place at a time.
 * @param kept the text
 * @param time now
 */
static void move(kept_text *kept, double time) {
    const int place = display_run_place(kept->run, time - kept->begin);
    kept->number = ui_picture_number(kept->number, place != kept->place);
    kept->place = place;
}

/**
 * @brief Finds the dots of a text that lie behind the glass.
 * @param kept    the text
 * @param columns dots of the glass across
 * @param rows    the same downwards
 * @return true when they are others than before, so that its part shows another piece of the text
 */
static bool find_seen(kept_text *kept, int columns, int rows) {
    const display_area before = kept->seen;
    const display_area now = display_area_within(area_of(kept), columns, rows);
    kept->seen = now;
    return before.column != now.column || before.row != now.row || before.columns != now.columns || before.rows != now.rows;
}

/**
 * @brief Puts everything together that rests, and then everything else.
 * @param screen the screen, whose texts are up to date
 * @param state  its state
 * @return false when memory runs out. The dots then stay as they were
 */
static bool compose(remembered *screen, const display_screen *state) {
    const int columns = display_pane_columns(&state->pane);
    const int rows = display_pane_rows(&state->pane);
    display *const base = display_open(columns, rows, state->pane.phosphor);
    display *const whole = display_open(columns, rows, state->pane.phosphor);
    if (base == NULL || whole == NULL) {
        display_close(base);
        display_close(whole);
        return false;
    }
    const display_area all = {0, 0, columns, rows};
    if (state->drawing != NULL) {
        display_show(base, all, state->drawing, 0, 0);
    }
    for (int index = 0; index < state->count; index++) {
        if (screen->texts[index].run.steps == 0) {
            show(base, &screen->texts[index]);
        }
    }
    display_show(whole, all, base, 0, 0);
    const bool changed = display_pane_take(&screen->pane, &state->pane, base);
    for (int index = 0; index < state->count; index++) {
        kept_text *const kept = &screen->texts[index];
        const bool moved = find_seen(kept, columns, rows);
        if (kept->run.steps > 0) {
            show(whole, kept);
            kept->number = ui_picture_number(kept->number, changed || moved);
        }
    }
    display_close(screen->whole);
    screen->whole = whole;
    return true;
}

/**
 * @brief Arranges a screen, as ui_kind::arrange says.
 * @param memory  the screen
 * @param given   its new state, a ::display_screen
 * @param time    now
 * @param letters help of the host with letters
 * @param parts   receives its glass and the texts that run
 * @return the parts and the time of the next step of a text, or #UI_ARRANGED_NOT when memory runs out
 */
static ui_arranged arrange(void *memory, const void *given, double time, const ui_letters *letters, ui_part *parts) {
    remembered *const screen = memory;
    const display_screen *const state = given;
    for (int index = 0; index < state->count; index++) {
        if (!renew(&screen->texts[index], &state->texts[index], state->pane.phosphor, letters, time)) {
            return (ui_arranged){UI_ARRANGED_NOT, INFINITY};
        }
        move(&screen->texts[index], time);
    }
    if (!compose(screen, state)) {
        return (ui_arranged){UI_ARRANGED_NOT, INFINITY};
    }
    ui_part *next = parts;
    *next = display_pane_part(&screen->pane, DISPLAY_PANE_FRAME);
    next->aid.role = state->spoken ? UI_AID_TEXT : UI_AID_NONE;
    next++;
    *next++ = display_pane_part(&screen->pane, DISPLAY_PANE_DOTS);
    double soonest = INFINITY;
    for (int index = 0; index < state->count; index++) {
        const kept_text *const kept = &screen->texts[index];
        if (kept->run.steps == 0 || kept->seen.columns < 1 || kept->seen.rows < 1) {
            continue;
        }
        *next++ = (ui_part){.name = DISPLAY_SCREEN_TEXT + (uint32_t)index,
                            .picture = kept->number,
                            .place = display_pane_place(&screen->pane.shown, kept->seen)};
        soonest = fmin(soonest, kept->begin + display_run_next(kept->run, time - kept->begin));
    }
    *next++ = display_pane_part(&screen->pane, DISPLAY_PANE_SHADE);
    return (ui_arranged){(int)(next - parts), soonest};
}

/**
 * @brief Paints a part of a screen, as ui_kind::paint says.
 * @param memory the screen
 * @param part   the part
 * @param target its clear picture
 */
static void paint(const void *memory, const ui_part *part, ui_target *target) {
    const remembered *const screen = memory;
    if (part->name < DISPLAY_SCREEN_TEXT) {
        display_pane_paint(&screen->pane, part, target);
        return;
    }
    display_pane_draw_dots(target, screen->whole, screen->texts[part->name - DISPLAY_SCREEN_TEXT].seen);
}

/**
 * @brief Releases what a screen holds, as ui_kind::close says.
 * @param memory the screen
 */
static void close(void *memory) {
    remembered *const screen = memory;
    for (int index = 0; index < DISPLAY_SCREEN_TEXTS; index++) {
        free(screen->texts[index].text);
        display_close(screen->texts[index].picture);
    }
    display_close(screen->whole);
    display_close(screen->pane.drawn);
}

const ui_kind *display_screen_kind(void) {
    static const ui_kind kind = {
        .memory = sizeof(remembered), .most_parts = MOST_PARTS, .fits = fits, .arrange = arrange, .paint = paint, .close = close};
    return &kind;
}
