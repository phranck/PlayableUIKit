/**
 * @file initial.c
 * @brief A letter in dots that stands for a cover.
 */
#include "panes.h"
#include "surface.h"
#include <displays/glass.h>
#include <displays/initial.h>
#include <math.h>

/** @brief Rows a letter of #DISPLAY_SMALL is tall. */
#define LETTER_ROWS 7
/** @brief How many dots each dot of the letter has for each dot of the side. */
#define LETTER_SHARE (5.0F / 56.0F)

/** @brief What an initial remembers. */
typedef struct {
    display_initial shown; /**< @brief The last state. Its text is not read again. */
    display *drawn;        /**< @brief Its dots, or NULL before the first state. */
    uint32_t face;         /**< @brief Number of its picture, #UI_PICTURE_NONE before the first state. */
} remembered;

/**
 * @brief Whether a state can be shown, as ui_kind::fits says.
 * @param given the state, a ::display_initial
 * @return false when a number of it is out of range or the text is missing
 */
static bool fits(const void *given) {
    const display_initial *const state = given;
    return state->text != NULL && display_is_phosphor(state->phosphor) && ui_side_fits(state->side, 0.0F) &&
           ui_length_fits(state->corner);
}

/**
 * @brief Lights the dots.
 * @param state   the state
 * @param letters help of the host with letters
 * @return the dots, or NULL when memory runs out
 */
static display *draw(const display_initial *state, const ui_letters *letters) {
    const int side = (int)ceilf(state->side / DISPLAY_DOT_PITCH);
    display *const drawn = display_open(side, side, state->phosphor);
    if (drawn != NULL) {
        const display_lettering lettering = {DISPLAY_SMALL, DISPLAY_NORMAL, (int)lroundf((float)side * LETTER_SHARE)};
        const int rows = LETTER_ROWS * (lettering.size > 1 ? lettering.size : 1);
        display_write(drawn, state->text, (side - display_text_columns(state->text, lettering, letters)) / 2, (side - rows) / 2,
                      lettering, letters);
    }
    return drawn;
}

/**
 * @brief Arranges an initial, as ui_kind::arrange says.
 * @param memory  the initial
 * @param given   its new state, a ::display_initial
 * @param time    not needed, because an initial changes at once
 * @param letters help of the host with letters
 * @param parts   receives the initial
 * @return its one part, or #UI_ARRANGED_NOT when memory runs out
 */
static ui_arranged arrange(void *memory, const void *given, double time, const ui_letters *letters, ui_part *parts) {
    (void)time;
    remembered *const initial = memory;
    const display_initial *const state = given;
    display *const drawn = draw(state, letters);
    if (drawn == NULL) {
        return (ui_arranged){UI_ARRANGED_NOT, INFINITY};
    }
    const bool changed = initial->drawn == NULL || !display_same_dots(initial->drawn, drawn) ||
                         fabsf(state->side - initial->shown.side) > 0.0F || fabsf(state->corner - initial->shown.corner) > 0.0F;
    initial->face = ui_picture_number(initial->face, changed);
    initial->shown = *state;
    display_close(initial->drawn);
    initial->drawn = drawn;
    parts[0] = (ui_part){.name = DISPLAY_INITIAL_FACE, .picture = initial->face, .place = {0.0F, 0.0F, state->side, state->side}};
    return (ui_arranged){1, INFINITY};
}

/**
 * @brief Paints an initial, as ui_kind::paint says.
 * @param memory the initial
 * @param part   its only part
 * @param target its clear picture
 */
static void paint(const void *memory, const ui_part *part, ui_target *target) {
    (void)part;
    const remembered *const initial = memory;
    const int side = initial->drawn->columns;
    display_pane_draw_light(target, initial->drawn, (display_area){0, 0, side, side},
                            display_pixel(initial->shown.phosphor, DISPLAY_GHOST, 1.0));
    // One more each way, for the gap behind the last dot
    display_draw_lattice(target, side + 1, side + 1);
    ui_draw_corners(target, initial->shown.corner);
}

/**
 * @brief Releases what an initial holds, as ui_kind::close says.
 * @param memory the initial
 */
static void close(void *memory) { display_close(((remembered *)memory)->drawn); }

const ui_kind *display_initial_kind(void) {
    static const ui_kind kind = {
        .memory = sizeof(remembered), .most_parts = 1, .fits = fits, .arrange = arrange, .paint = paint, .close = close};
    return &kind;
}
