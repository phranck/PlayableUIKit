/**
 * @file caption.c
 * @brief A word or a sign printed on the metal.
 */
#include "shades.h"
#include <controls/caption.h>
#include <kit/kind.h>
#include <kit/text.h>

/** @brief Size of the letters in points. */
#define TEXT_SIZE 10.0F
/** @brief Additional room between two letters in points. */
#define TEXT_SPACING 0.3F
/** @brief Width of the outline that makes the letters a little bolder, in points. Half of it lies outside of them. */
#define TEXT_OUTLINE 0.3F

/** @brief Width of a sign in points, with half a point on both sides. */
#define SIGN_WIDTH 7.0F
/** @brief Length of its strokes in points. */
#define SIGN_LENGTH 6.0F
/** @brief Width of its strokes in points. */
#define SIGN_STROKE 1.0F
/** @brief How far its middle lies above the line the letters stand on, half of a capital letter, in points. */
#define SIGN_RISE 3.5F

/** @brief What a caption remembers. */
typedef struct {
    control_metal metal;              /**< @brief The metal of the last state. */
    control_sign sign;                /**< @brief The sign of the last state. */
    const ui_font *font;              /**< @brief The font of the last word. */
    char text[CONTROL_CAPTION_BYTES]; /**< @brief The last word, without characters the font lacks. */
    uint32_t print;                   /**< @brief Number of the picture, #UI_PICTURE_NONE before the first state. */
} remembered;

/**
 * @brief The lettering of the captions.
 * @param font the font of the host
 * @return the lettering
 */
static ui_lettering lettering_of(const ui_font *font) { return ui_lettering_of(font, TEXT_SIZE, TEXT_SPACING); }

/**
 * @brief Width of a word without the room behind its last letter.
 * @param font its font
 * @param text the word
 * @return the width in points
 */
static float text_width(const ui_font *font, const char *text) {
    const ui_lettering lettering = lettering_of(font);
    return ui_text_width(&lettering, text, strlen(text)) - TEXT_SPACING;
}

/**
 * @brief The narrowest odd number of whole points a word fits into.
 * @param width width of the word in points
 * @return the width of its caption
 */
static float odd_width(float width) { return 2.0F * ceilf((width - 1.0F) / 2.0F) + 1.0F; }

/**
 * @brief Whether a caption shows a sign and no word.
 * @param sign the sign of its state
 * @return true for a plus and a minus
 */
static bool is_sign(control_sign sign) { return sign == CONTROL_MINUS_SIGN || sign == CONTROL_PLUS_SIGN; }

/**
 * @brief Width of a caption after the letters it cannot show have been removed.
 * @param font font of the word, or NULL for no word
 * @param text the cleaned word, empty for no word
 * @return the width in whole points, zero when there is nothing to print
 */
static float clean_width(const ui_font *font, const char *text) {
    return text[0] == '\0' ? 0.0F : odd_width(text_width(font, text));
}

float control_caption_width(const control_caption *state) {
    if (is_sign(state->sign)) {
        return SIGN_WIDTH;
    }
    char text[CONTROL_CAPTION_BYTES] = {0};
    if (state->font != NULL && state->text != NULL) {
        ui_text_clean(state->font, state->text, text, sizeof text);
    }
    return clean_width(state->font, text);
}

/**
 * @brief Whether a state can be shown, as ui_kind::fits says.
 * @param given the state, a ::control_caption
 * @return false when a number of the state is out of range or there is nothing to print
 */
static bool fits(const void *given) {
    const control_caption *const state = given;
    return control_is_metal(state->metal) && (is_sign(state->sign) || state->sign == CONTROL_NO_SIGN) &&
           control_caption_width(state) > 0.0F;
}

/**
 * @brief Arranges a caption, as ui_kind::arrange says.
 * @param memory  the caption
 * @param given   its new state, a ::control_caption
 * @param time    not needed, because a caption changes at once
 * @param letters not needed, because the host brings a font
 * @param parts   receives the caption
 * @return its one part
 */
static ui_arranged arrange(void *memory, const void *given, double time, const ui_letters *letters, ui_part *parts) {
    (void)time;
    (void)letters;
    remembered *const caption = memory;
    const control_caption *const state = given;
    remembered next = {.metal = state->metal, .sign = state->sign};
    if (state->sign == CONTROL_NO_SIGN) {
        next.font = state->font;
        ui_text_clean(state->font, state->text, next.text, sizeof next.text);
    }
    const bool changed = next.metal != caption->metal || next.sign != caption->sign || next.font != caption->font ||
                         memcmp(next.text, caption->text, sizeof next.text) != 0;
    next.print = ui_picture_number(caption->print, changed);
    *caption = next;
    const float width = is_sign(next.sign) ? SIGN_WIDTH : clean_width(next.font, next.text);
    parts[0] =
        (ui_part){.name = CONTROL_CAPTION_PRINT, .picture = next.print, .place = {0.0F, 0.0F, width, CONTROL_CAPTION_HEIGHT}};
    return (ui_arranged){1, INFINITY};
}

/**
 * @brief Paints a plus or a minus.
 * @param target the target
 * @param plus   true for a plus
 * @param print  color of the print
 */
static void draw_sign(ui_target *target, bool plus, ui_color print) {
    const float across = target->w / 2.0F;
    const float down = CONTROL_CAPTION_BASE - SIGN_RISE;
    ui_draw_rect(target, (ui_rect){across - SIGN_LENGTH / 2.0F, down - SIGN_STROKE / 2.0F, SIGN_LENGTH, SIGN_STROKE}, print);
    if (plus) {
        ui_draw_rect(target, (ui_rect){across - SIGN_STROKE / 2.0F, down - SIGN_LENGTH / 2.0F, SIGN_STROKE, SIGN_LENGTH}, print);
    }
}

/**
 * @brief Paints a caption, as ui_kind::paint says.
 * @param memory the caption
 * @param part   its only part
 * @param target its clear picture
 */
static void paint(const void *memory, const ui_part *part, ui_target *target) {
    (void)part;
    const remembered *const caption = memory;
    const ui_color print = ui_color_rgb(control_print_color(caption->metal), 1.0F);
    if (caption->sign != CONTROL_NO_SIGN) {
        draw_sign(target, caption->sign == CONTROL_PLUS_SIGN, print);
        return;
    }
    const ui_lettering lettering = lettering_of(caption->font);
    const float left = (target->w - text_width(caption->font, caption->text)) / 2.0F;
    ui_text_path_on(target, &lettering, caption->text, strlen(caption->text), left, CONTROL_CAPTION_BASE);
    ui_draw_path(target, print);
    ui_text_path_on(target, &lettering, caption->text, strlen(caption->text), left, CONTROL_CAPTION_BASE);
    ui_draw_outline(target, TEXT_OUTLINE, print);
}

const ui_kind *control_caption_kind(void) {
    static const ui_kind kind = {.memory = sizeof(remembered), .most_parts = 1, .fits = fits, .arrange = arrange, .paint = paint};
    return &kind;
}
