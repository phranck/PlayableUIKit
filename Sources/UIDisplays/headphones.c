/**
 * @file headphones.c
 * @brief A listener sign whose picture stays while the number beside it changes.
 */
#include "panes.h"
#include "surface.h"
#include <displays/headphones.h>

/** @brief The sign needs only its state and picture number between paints. */
typedef struct {
    display_headphones shown; /**< @brief Light and shape of the sign. */
    uint32_t picture;         /**< @brief Number of its picture. */
} remembered;

/**
 * @brief Whether the light is known.
 * @param given a ::display_headphones
 * @return true for any display color
 */
static bool fits(const void *given) { return display_is_phosphor(((const display_headphones *)given)->phosphor); }

/**
 * @brief Arranges the sign.
 * @param memory what the sign remembers
 * @param given the new state
 * @param time unused because the sign never moves
 * @param letters unused because the sign has no letters
 * @param parts receives the sign
 * @return one part and no next change
 */
static ui_arranged arrange(void *memory, const void *given, double time, const ui_letters *letters, ui_part *parts) {
    (void)time;
    (void)letters;
    remembered *const sign = memory;
    const display_headphones *const state = given;
    const bool changed = state->phosphor != sign->shown.phosphor || (state->narrow ? 1 : 0) != (sign->shown.narrow ? 1 : 0);
    sign->picture = ui_picture_number(sign->picture, changed);
    sign->shown = *state;
    const ui_rect place = {0.0F, 0.0F, display_field_length(DISPLAY_HEADPHONES_COLUMNS),
                           display_field_length(DISPLAY_HEADPHONES_ROWS)};
    parts[0] = (ui_part){.name = DISPLAY_HEADPHONES_SIGN, .picture = sign->picture, .place = place};
    return (ui_arranged){1, INFINITY};
}

/**
 * @brief Paints the dots of the headphones over the unlit dots of the screen.
 * @param memory what the sign remembers
 * @param part unused because the picture is the whole sign
 * @param target its clear picture
 */
static void paint(const void *memory, const ui_part *part, ui_target *target) {
    (void)part;
    const display_headphones state = ((const remembered *)memory)->shown;
    const display_area all = {0, 0, DISPLAY_HEADPHONES_COLUMNS, DISPLAY_HEADPHONES_ROWS};
    uint32_t dots[DISPLAY_HEADPHONES_ROWS * DISPLAY_HEADPHONES_COLUMNS] = {0};
    display sign = {dots, all.columns, all.rows, state.phosphor};
    const uint32_t light = display_pixel(state.phosphor, DISPLAY_NORMAL, 1.0);
    display_fill(&sign, (display_area){2, 0, 5, 1}, light);
    const int width = state.narrow ? 2 : 3;
    for (int side = 0; side < 2; side++) {
        const int edge = side == 0 ? 0 : all.columns - 1;
        const int inside = side == 0 ? 1 : -1;
        const int start = side == 0 ? 0 : all.columns - width;
        display_fill(&sign, (display_area){edge + inside, 1, 1, 1}, light);
        display_fill(&sign, (display_area){edge, 2, 1, 2}, light);
        display_fill(&sign, (display_area){start, 4, width, 2}, light);
        display_fill(&sign, (display_area){start + (state.narrow || side != 0 ? 0 : 1), 6, 2, 1}, light);
    }
    display_pane_draw_dots(target, &sign, all);
}

const ui_kind *display_headphones_kind(void) {
    static const ui_kind kind = {.memory = sizeof(remembered), .most_parts = 1, .fits = fits, .arrange = arrange, .paint = paint};
    return &kind;
}
