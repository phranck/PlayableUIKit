/**
 * @file screen.c
 * @brief A screen: it keeps a picture of each text, puts them together, and moves the ones that run.
 */
#include "analyzer.h"
#include "panes.h"
#include "surface.h"
#include <displays/screen.h>
#include <kit/text.h>
#include <stdlib.h>
#include <string.h>

/** @brief The most parts of a screen. */
#define MOST_PARTS DISPLAY_SCREEN_ANALYZER_LATTICE

_Static_assert(DISPLAY_DOT_PITCH *UI_COARSEST <= 1.0F, "A picture may have as few pixels as a display has dots");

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
    display *whole;                        /**< @brief The same dots with the texts that run. NULL when none runs. */
    int composed;                          /**< @brief Texts in the last composition, or -1 if they cannot be reused. */
    kept_text texts[DISPLAY_SCREEN_TEXTS]; /**< @brief The texts. */
    display_analyzer_memory analyzer;      /**< @brief The bars of a sound. */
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
    if (state->analyzer != NULL && !display_analyzer_fits(state->analyzer, &state->pane)) {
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
 * @brief Restores the stationary dots and puts all running texts over them.
 * @param screen the composed screen with room for its running texts
 * @param count texts in the new state
 */
static void run_texts(const remembered *screen, int count) {
    const display *const base = screen->pane.drawn;
    display *const whole = screen->whole;
    memcpy(whole->dots, base->dots, (size_t)base->columns * (size_t)base->rows * sizeof *base->dots);
    for (int index = 0; index < count; index++) {
        const kept_text *const kept = &screen->texts[index];
        if (kept->run.steps > 0) {
            show(whole, kept);
        }
    }
}

/**
 * @brief Puts the stationary dots together and reserves the picture for any running texts.
 * @param screen the screen, whose texts are up to date
 * @param state  its state
 * @param moving true if a text runs and needs a picture over the stationary dots
 * @return false when memory runs out. The dots then stay as they were
 */
static bool compose(remembered *screen, const display_screen *state, bool moving) {
    const int columns = display_pane_columns(&state->pane);
    const int rows = display_pane_rows(&state->pane);
    display *const base = display_open(columns, rows, state->pane.phosphor);
    display *const whole = moving ? display_open(columns, rows, state->pane.phosphor) : NULL;
    if (base == NULL || (moving && whole == NULL)) {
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
    const bool changed = display_pane_take(&screen->pane, &state->pane, base);
    for (int index = 0; index < state->count; index++) {
        kept_text *const kept = &screen->texts[index];
        const bool moved = find_seen(kept, columns, rows);
        if (kept->run.steps > 0) {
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
    // The host can change a drawing in place. Only screens made entirely of our own pictures can reuse their dots.
    bool same = state->drawing == NULL && screen->composed == state->count &&
                !display_pane_resized(&screen->pane.shown, &state->pane) && screen->pane.shown.phosphor == state->pane.phosphor;
    bool moving = false;
    bool advanced = false;
    // A failed update can leave some texts renewed while the pictures still show the last successful composition.
    screen->composed = -1;
    for (int index = 0; index < state->count; index++) {
        kept_text *const kept = &screen->texts[index];
        const display_text *const text = &state->texts[index];
        const uint32_t previous = kept->number;
        same = same && kept->shown.column == text->column && kept->shown.row == text->row;
        if (!renew(kept, text, state->pane.phosphor, letters, time)) {
            return (ui_arranged){UI_ARRANGED_NOT, INFINITY};
        }
        same = same && previous == kept->number;
        const int before = kept->place;
        move(kept, time);
        advanced = advanced || before != kept->place;
        moving = moving || kept->run.steps > 0;
    }
    display *const light =
        state->analyzer != NULL ? display_analyzer_next(&screen->analyzer, state->analyzer, state->pane.phosphor) : NULL;
    if ((light == NULL && state->analyzer != NULL) || (!same && !compose(screen, state, moving))) {
        display_close(light);
        return (ui_arranged){UI_ARRANGED_NOT, INFINITY};
    }
    if (moving && (!same || advanced)) {
        run_texts(screen, state->count);
    }
    if (state->drawing == NULL) {
        screen->composed = state->count;
    }
    display_analyzer_take(&screen->analyzer, state->analyzer, light, time);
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
    next += display_analyzer_parts(&screen->analyzer, &screen->pane.shown, next);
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
    if (part->name >= DISPLAY_SCREEN_ANALYZER_FIELD) {
        display_analyzer_paint(&screen->analyzer, part, target);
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
    display_close(screen->analyzer.light);
    display_close(screen->analyzer.spare);
    display_close(screen->whole);
    display_close(screen->pane.drawn);
}

/**
 * @brief The field and bars use one pixel per dot. The lattice above them uses the scale of the screen.
 * @param memory the screen
 * @param name a part of the screen
 * @return pixels per point for the two pictures while the analyzer is present, otherwise zero
 */
static float density(const void *memory, uint32_t name) {
    const remembered *const screen = memory;
    const bool dots = name == DISPLAY_SCREEN_ANALYZER_FIELD || name == DISPLAY_SCREEN_ANALYZER_BARS;
    return dots && screen->analyzer.light != NULL ? 1.0F / DISPLAY_DOT_PITCH : 0.0F;
}

const ui_kind *display_screen_kind(void) {
    static const ui_kind kind = {.memory = sizeof(remembered),
                                 .most_parts = MOST_PARTS,
                                 .fits = fits,
                                 .arrange = arrange,
                                 .paint = paint,
                                 .close = close,
                                 .density = density};
    return &kind;
}

/** @brief A screen on a grid remembers the glass separately because its size can change without moving any dot. */
typedef struct {
    remembered screen;  /**< @brief First so the ordinary screen paints and releases it. */
    display_pane glass; /**< @brief The actual glass, zero before the first state. */
    uint32_t frame;     /**< @brief Picture number of its frame and shade. */
} grid_memory;

/**
 * @brief Gives a screen just enough room for the requested grid. The frame and shade get their actual size afterwards.
 * @param grid the screen on its grid
 * @return the screen by value with the same borrowed texts and drawings
 */
static display_screen screen_for_grid(const display_screen_grid *grid) {
    display_screen screen = grid->screen;
    screen.pane.width = display_glass_length(grid->columns);
    screen.pane.height = display_glass_length(grid->rows);
    return screen;
}

/**
 * @brief Whether the screen and its grid fit.
 * @param given a ::display_screen_grid
 * @return false when the screen refuses its state or the dots extend beyond the glass
 */
static bool grid_fits(const void *given) {
    const display_screen_grid *const grid = given;
    const display_pane glass = grid->screen.pane;
    const display_screen screen = screen_for_grid(grid);
    return display_pane_fits(&glass) && fits(&screen) && grid->left >= 0.0F && grid->top >= 0.0F &&
           grid->left + display_field_length(grid->columns) <= glass.width &&
           grid->top + display_field_length(grid->rows) <= glass.height;
}

/**
 * @brief Moves the dots, running texts and analyzer as one and sizes the frame and shade to the glass.
 * @param memory what the grid remembers
 * @param given a ::display_screen_grid
 * @param time now
 * @param letters help of the host with letters
 * @param parts receives the parts of the screen
 * @return the parts and time of the next change, or #UI_ARRANGED_NOT when memory runs out
 */
static ui_arranged arrange_grid(void *memory, const void *given, double time, const ui_letters *letters, ui_part *parts) {
    grid_memory *const kept = memory;
    const display_screen_grid *const grid = given;
    const display_screen screen = screen_for_grid(grid);
    const ui_arranged result = arrange(&kept->screen, &screen, time, letters, parts);
    if (result.count == UI_ARRANGED_NOT) {
        return result;
    }
    const display_pane glass = grid->screen.pane;
    kept->frame = ui_picture_number(kept->frame, display_pane_resized(&kept->glass, &glass));
    kept->glass = glass;
    for (int index = 0; index < result.count; index++) {
        ui_part *const part = &parts[index];
        if (part->name == DISPLAY_PANE_FRAME || part->name == DISPLAY_PANE_SHADE) {
            part->place = (ui_rect){0.0F, 0.0F, glass.width, glass.height};
            part->picture = kept->frame;
        } else {
            part->place = ui_rect_moved(part->place, grid->left - DISPLAY_PAD, grid->top - DISPLAY_PAD);
        }
    }
    return result;
}

const ui_kind *display_screen_grid_kind(void) {
    static const ui_kind kind = {.memory = sizeof(grid_memory),
                                 .most_parts = MOST_PARTS,
                                 .fits = grid_fits,
                                 .arrange = arrange_grid,
                                 .paint = paint,
                                 .density = density,
                                 .close = close};
    return &kind;
}
