/**
 * @file buttons.c
 * @brief The buttons on a front: their sizes, their rows and their colors.
 */
#include "buttons.h"
#include "assets.h"
#include <math.h>
#include <string.h>

/** @brief Room between the lettering of a button and its ends. */
#define BUTTON_PADDING 16.0F
/** @brief The same on a compact front. */
#define SMALL_BUTTON_PADDING 13.0F
/** @brief The same in a low button. */
#define LOW_BUTTON_PADDING 12.0F
/** @brief The same in a low button on a compact front. */
#define LOW_SMALL_BUTTON_PADDING 11.0F
/** @brief Room between two buttons. */
#define BUTTON_GAP 8.0F
/** @brief The lightest color as 0xRRGGBB. */
#define WHITE 0xFFFFFFU
/** @brief The darkest color as 0xRRGGBB. */
#define BLACK 0U

/** @brief Measures of a button in points. */
typedef struct {
    float height;  /**< @brief Its height. */
    float padding; /**< @brief Room between its lettering and its ends. */
} button_measures;

/**
 * @brief The measures of the buttons on a front.
 * @param low   true for low buttons
 * @param small true for a compact front
 * @return the measures
 */
static button_measures measures_of(bool low, bool small) {
    static const button_measures usual[] = {{BOOK_BUTTON_HEIGHT, BUTTON_PADDING},
                                            {BOOK_SMALL_BUTTON_HEIGHT, SMALL_BUTTON_PADDING}};
    static const button_measures lower[] = {{BOOK_LOW_BUTTON_HEIGHT, LOW_BUTTON_PADDING},
                                            {BOOK_LOW_SMALL_BUTTON_HEIGHT, LOW_SMALL_BUTTON_PADDING}};
    return (low ? lower : usual)[small ? 1 : 0];
}

float book_button_height(bool low, bool small) { return measures_of(low, small).height; }

/**
 * @brief Moves a row of buttons that starts at 0 to its place in the room.
 * @param layout  layout of the front
 * @param buttons the first button of the row
 * @param count   number of buttons in the row
 * @param width   width of the row
 */
static void place_row(const book_layout *layout, book_button *buttons, int count, float width) {
    const float rest = layout->actions.w - width;
    const float start = roundf(layout->actions.x + (layout->centered > 0.0F ? fmaxf(0.0F, rest / 2.0F) : 0.0F));
    for (int index = 0; index < count; index++) {
        buttons[index].box.x += start;
    }
}

/**
 * @brief Whether a button has no lettering in either state and shows a sign instead.
 * @param labels two labels per button
 * @param button number of the button
 * @return true for a round one
 */
static bool is_round(const char *const *labels, int button) {
    const char *const *own = &labels[(size_t)button * 2U];
    return own[0][0] == '\0' && own[1][0] == '\0';
}

/**
 * @brief Width of what has to share a row from a button on: all round buttons in a row of them, otherwise the button
 * alone.
 * @param labels  two labels per button
 * @param buttons the buttons with their widths
 * @param count   number of buttons
 * @param button  number of the first one
 * @return the width in points
 */
static float width_together(const char *const *labels, const book_button *buttons, int count, int button) {
    float width = buttons[button].box.w;
    for (int index = button + 1; index < count && is_round(labels, index - 1) && is_round(labels, index); index++) {
        width += BUTTON_GAP + buttons[index].box.w;
    }
    return width;
}

book_row book_place_buttons(const book_layout *layout, bool low, const char *const *labels, int count, book_button *buttons) {
    const bool small = layout->small > 0.0F;
    const button_measures measures = measures_of(low, small);
    const float height = measures.height;
    const ui_lettering lettering =
        ui_lettering_of(book_asset_font(BOOK_BUTTON_FONT), small ? BOOK_SMALL_BUTTON_TEXT : BOOK_BUTTON_TEXT, 0.0F);
    if (lettering.face == NULL) {
        return BOOK_ROW_FAILED;
    }
    // Whole points keep every host from rounding in its own way. Rounding down lifts the lettering to its optical middle.
    const float baseline = floorf((height + ui_text_capital(&lettering)) / 2.0F);
    for (int index = 0; index < count; index++) {
        float w[2];
        for (int side = 0; side < 2; side++) {
            const char *name = labels[index * 2 + side];
            w[side] = ui_text_width(&lettering, name, strlen(name));
        }
        const float width = fmaxf(height, ceilf(fmaxf(w[0], w[1])) + 2.0F * measures.padding);
        buttons[index].box = (ui_rect){0.0F, 0.0F, width, height};
        buttons[index].baseline = baseline;
        for (int side = 0; side < 2; side++) {
            buttons[index].text_x[side] = roundf(width - w[side]) / 2.0F;
        }
    }
    float x = 0.0F;
    float y = 0.0F;
    float widest = 0.0F;
    int first = 0;
    for (int index = 0; index < count; index++) {
        const bool follows_round = index > 0 && is_round(labels, index - 1) && is_round(labels, index);
        if (index > first && !follows_round && x + width_together(labels, buttons, count, index) > layout->actions.w) {
            place_row(layout, &buttons[first], index - first, x - BUTTON_GAP);
            first = index;
            x = 0.0F;
            y += height + BUTTON_GAP;
        }
        buttons[index].box.x = x;
        buttons[index].box.y = roundf(layout->actions.y) + y;
        widest = fmaxf(widest, x + buttons[index].box.w);
        x += buttons[index].box.w + BUTTON_GAP;
    }
    place_row(layout, &buttons[first], count - first, x - BUTTON_GAP);
    return widest <= layout->actions.w && y + height <= layout->actions.h ? BOOK_ROW_FITS : BOOK_ROW_TOO_LARGE;
}

bool book_reads_well(uint32_t ink, uint32_t ground) {
    return ui_color_reads_well(ui_color_rgb(ink, 1.0F), ui_color_rgb(ground, 1.0F));
}

/**
 * @brief Mixes two colors.
 * @param first  the first one as 0xRRGGBB
 * @param second the second one as 0xRRGGBB
 * @param share  share of the first one, 0 to 1
 * @return the mixture as 0xRRGGBB
 */
static uint32_t mixed(uint32_t first, uint32_t second, float share) {
    uint32_t mixture = 0U;
    for (uint32_t shift = 0U; shift < 24U; shift += 8U) {
        const float one = (float)((first >> shift) & 255U);
        const float other = (float)((second >> shift) & 255U);
        mixture |= (uint32_t)(other + (one - other) * share + 0.5F) << shift;
    }
    return mixture;
}

uint32_t book_button_color(const book_info *book, bool filled, book_button_state state) {
    static const float shares[2][3] = {{0.13F, 0.22F, 0.32F}, {1.0F, 0.90F, 0.78F}};
    const float share = shares[filled ? 1 : 0][state];
    const uint32_t lettering = filled ? book->color : book->ink;
    const uint32_t usual = mixed(book->ink, book->color, share);
    if (book_reads_well(lettering, usual)) {
        return usual;
    }
    // Then the ground moves away from the lettering instead of towards it, which makes both only easier to tell apart
    const ui_color below = ui_color_rgb(filled ? book->ink : book->color, 1.0F);
    const bool lighter = ui_color_contrast(below, ui_color_dark(UINT8_MAX)) >
                         ui_color_contrast(ui_color_rgb(lettering, 1.0F), ui_color_dark(UINT8_MAX));
    return mixed(filled ? book->ink : book->color, lighter ? WHITE : BLACK, filled ? share : 1.0F - share);
}
