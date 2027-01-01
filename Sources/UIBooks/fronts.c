/**
 * @file fronts.c
 * @brief How a front arranges cover, title, description, buttons and the sheet for the contents.
 *
 * A front with a sheet is wide: its words stand beside the cover. One without is narrow: they stand below it.
 */
#include "bindings.h"
#include <math.h>
#include <string.h>

/** @brief Line height of a title as a share of its size. */
#define TITLE_LINE 1.16F
/** @brief The size no long word makes a title fall below. */
#define TITLE_LEAST 13.0F
/** @brief Most lines of a title. */
#define TITLE_LINES 3
/** @brief Least contrast of the description with the plain color of the book. Thread and light take a part of it. */
#define TEXT_CONTRAST 6.0F
/** @brief Least contrast of the description with the soft copy of the cover, and of the cross with its disc. */
#define COVER_CONTRAST 5.5F
/** @brief How strong the description is where the colors of the book allow it. */
#define TEXT_STRENGTH 0.78F
/** @brief How much of the book's color lies over the soft copy of the cover. */
#define SOFT_TINT 0.62F
/** @brief How strong the disc behind the cross is where that stands on a cover. */
#define DISC_STRENGTH 0.86F
/** @brief Step in which a color grows stronger until it is legible. */
#define STRENGTH_STEP 0.02F

/** @brief Radius of the corners of the sheet. */
#define SHEET_RADIUS 12.0F

/** @brief Measures of a head above a sheet, in points. */
typedef struct {
    float width;                 /**< @brief Width the front was designed for. Narrower ones shrink with the front. */
    float head;                  /**< @brief Height of the head. */
    float left;                  /**< @brief Left edge of words without a cover beside them. */
    float sheet_left;            /**< @brief Distance of the sheet from the left edge of the front. */
    float sheet_right;           /**< @brief The same from the right edge. */
    float sheet_below;           /**< @brief The same from the lower edge. */
    float sheet_above;           /**< @brief Room between the head and the sheet. */
    float buttons_below;         /**< @brief Further room between buttons that reach below the head and the sheet. */
    float words_top;             /**< @brief Upper edge of the words. */
    float buttons_end;           /**< @brief Lower edge of the buttons below them. */
    float words_right;           /**< @brief Distance of the words from the right edge. */
    float buttons_right;         /**< @brief Distance of the buttons from the right edge. */
    float running_words;         /**< @brief Width of the words beside a cover that runs out. */
    float title;                 /**< @brief Size of the title. */
    float title_below;           /**< @brief Room below the title. */
    float text_below;            /**< @brief Room below the description. */
    float text;                  /**< @brief Size of the description. */
    float leading;               /**< @brief Line height of the description. */
    float starts[BOOK_FRONTS];   /**< @brief Where the words begin beside the cover. */
    ui_rect places[BOOK_FRONTS]; /**< @brief Where the cover stands. One that runs out counts from the right edge. */
} head_measures;

/** @brief The usual head, which also gives its description to the fronts without a sheet. */
static const head_measures usual_head = {
    .width = 580.0F,
    .head = 232.0F,
    .left = 42.0F,
    .sheet_left = 42.0F,
    .sheet_right = 22.0F,
    .sheet_below = 24.0F,
    .sheet_above = 14.0F,
    .buttons_below = 14.0F,
    .words_top = 36.0F,
    .buttons_end = 204.0F,
    .words_right = 52.0F,
    .buttons_right = 36.0F,
    .running_words = 270.0F,
    .title = 24.0F,
    .title_below = 4.0F,
    .text_below = 6.0F,
    .text = 14.0F,
    .leading = 18.2F,
    .starts = {[BOOK_FRONT_EDGE] = 252.0F,
               [BOOK_FRONT_RUNNING] = 42.0F,
               [BOOK_FRONT_MELTING] = 262.0F,
               [BOOK_FRONT_SOFTENED] = 252.0F,
               [BOOK_FRONT_RECESS] = 234.0F,
               [BOOK_FRONT_FRAME] = 250.0F},
    .places = {[BOOK_FRONT_EDGE] = {0.0F, 0.0F, 232.0F, 232.0F},
               [BOOK_FRONT_RUNNING] = {290.0F, 0.0F, 290.0F, 290.0F},
               [BOOK_FRONT_MELTING] = {16.0F, 0.0F, 232.0F, 232.0F},
               [BOOK_FRONT_SOFTENED] = {0.0F, 0.0F, 232.0F, 232.0F},
               [BOOK_FRONT_RECESS] = {42.0F, 32.0F, 172.0F, 172.0F},
               [BOOK_FRONT_FRAME] = {42.0F, 26.0F, 184.0F, 184.0F}},
};

/** @brief The head of a compact front. It fits as it is into the narrowest one, so it never shrinks. */
static const head_measures compact_head = {
    .width = 1.0F,
    .head = 130.0F,
    .left = 46.0F,
    .sheet_left = 46.0F,
    .sheet_right = 12.0F,
    .sheet_below = 12.0F,
    .sheet_above = 12.0F,
    .buttons_below = 0.0F,
    .words_top = 14.0F,
    .buttons_end = 124.0F,
    .words_right = 38.0F,
    .buttons_right = 12.0F,
    .running_words = 254.0F,
    .title = 20.0F,
    .title_below = 2.0F,
    .text_below = 4.0F,
    .text = 12.5F,
    .leading = 16.9F,
    .starts = {[BOOK_FRONT_EDGE] = 184.0F,
               [BOOK_FRONT_RUNNING] = 46.0F,
               [BOOK_FRONT_MELTING] = 184.0F,
               [BOOK_FRONT_SOFTENED] = 184.0F,
               [BOOK_FRONT_RECESS] = 172.0F,
               [BOOK_FRONT_FRAME] = 178.0F},
    .places = {[BOOK_FRONT_EDGE] = {BOOK_FOLD, 0.0F, 132.0F, 132.0F},
               [BOOK_FRONT_RUNNING] = {170.0F, 0.0F, 170.0F, 170.0F},
               [BOOK_FRONT_MELTING] = {BOOK_FOLD, 0.0F, 132.0F, 132.0F},
               [BOOK_FRONT_SOFTENED] = {BOOK_FOLD, 0.0F, 132.0F, 132.0F},
               [BOOK_FRONT_RECESS] = {46.0F, 14.0F, 108.0F, 108.0F},
               [BOOK_FRONT_FRAME] = {46.0F, 12.0F, 114.0F, 114.0F}},
};

/** @brief Width a front without a sheet was designed for. The following measures hold there and grow with the front. */
#define NARROW 240.0F
/** @brief The most they grow. */
#define NARROW_GROWTH 1.5F
/** @brief Size of the title. */
#define NARROW_TITLE 17.0F
/** @brief Margin of the words. */
#define NARROW_SIDE 10.0F
/** @brief Room below the buttons. */
#define NARROW_FOOT 14.0F
/** @brief Room above the title. */
#define NARROW_ABOVE_TITLE 12.0F
/** @brief Room below the title. */
#define NARROW_BELOW_TITLE 5.0F
/** @brief Room below the description. */
#define NARROW_BELOW_TEXT 9.0F
/** @brief Upper edge of an embossing. */
#define NARROW_EMBOSSED_TOP 32.0F
/** @brief Side of an embossing. */
#define NARROW_EMBOSSED 166.0F
/** @brief Share of the height that the cover keeps, however long the words are. */
#define NARROW_COVER 0.42F
/** @brief Lines of the description shown at once; a half line more hints at the rest. */
#define TEXT_SHOWN 3
/** @brief Most lines of the creator that make room for themselves. */
#define CREATOR_LINES 4

bool book_is_compact(const book_design *design) { return design->info->contents && design->info->compact; }

/**
 * @brief The measures of the head of a front.
 * @param design the book
 * @return the usual or the compact ones
 */
static const head_measures *measures(const book_design *design) { return book_is_compact(design) ? &compact_head : &usual_head; }

ui_lettering book_text_lettering(const book_design *design) {
    return ui_lettering_of(book_asset_font(BOOK_ASSET_TEXT), measures(design)->text, 0.0F);
}

float book_text_leading(const book_design *design) { return measures(design)->leading; }

bool book_is_centered(const book_design *design) { return !design->info->contents; }

ui_color book_strong_enough(ui_color color, ui_color against, float strength, float contrast) {
    while (strength < 1.0F) {
        const ui_color mixed = ui_color_mixed(color, against, strength);
        if (ui_color_contrast(mixed, against) >= contrast && ui_color_reads_well(mixed, against)) {
            break;
        }
        strength += STRENGTH_STEP;
    }
    return ui_color_faded(color, fminf(1.0F, strength));
}

ui_color book_text_color(const book_design *design) {
    return book_strong_enough(design->ink, design->ground, TEXT_STRENGTH, TEXT_CONTRAST);
}

/**
 * @brief Color of the disc behind the cross: just strong enough for the cross on a cover that has its color.
 * @param design the book
 * @return the color of the book with an opacity
 */
static ui_color disc_color(const book_design *design) {
    return book_strong_enough(design->ground, design->ink, DISC_STRENGTH, COVER_CONTRAST);
}

/**
 * @brief Lettering of the title.
 * @param design the book
 * @param size   its size in points
 * @return the lettering
 */
static ui_lettering title_lettering(const book_design *design, float size) {
    return ui_lettering_of(book_asset_font(design->face), size, design->spacing);
}

/**
 * @brief The largest size in which no word of the title is broken.
 * @param design the book
 * @param most   the size to begin with
 * @param width  room for the title
 * @return the size in points, not below #TITLE_LEAST
 */
static float title_size(const book_design *design, float most, float width) {
    float size = most;
    for (int attempt = 0; attempt < 30 && size > TITLE_LEAST; attempt++) {
        const ui_lettering lettering = title_lettering(design, size);
        if (ui_text_widest_word(&lettering, design->title) <= width) {
            break;
        }
        size = fmaxf(TITLE_LEAST, 0.95F * size);
    }
    return size;
}

/**
 * @brief Height of the title.
 * @param design      the book
 * @param arrangement the arrangement, with the size of the title and its lines
 * @return the height in points
 */
static float title_height(const book_design *design, const book_arrangement *arrangement) {
    const ui_lettering lettering = title_lettering(design, arrangement->size);
    return TITLE_LINE * arrangement->size *
           (float)ui_text_block(NULL, &lettering, 0.0F, design->title, arrangement->area, false, arrangement->title_lines);
}

/**
 * @brief Lines of the description with its creator.
 * @param design      the book
 * @param arrangement the arrangement, with the room for the words
 * @return the number of lines
 */
static int text_lines(const book_design *design, const book_arrangement *arrangement) {
    const ui_lettering lettering = book_text_lettering(design);
    return ui_text_block(NULL, &lettering, 0.0F, design->text, arrangement->area, false, BOOK_TEXT_LINES);
}

/**
 * @brief Lines the creator takes above the description, so that no less of the description is seen.
 * @param design      the book
 * @param arrangement the arrangement, with the room for the words
 * @return the number of lines, at most #CREATOR_LINES
 */
static int creator_lines(const book_design *design, const book_arrangement *arrangement) {
    const char *end = strchr(design->text, '\n');
    if (end == NULL) {
        return 0;
    }
    char creator[BOOK_TEXT_BYTES];
    const size_t length = (size_t)(end - design->text);
    memcpy(creator, design->text, length);
    creator[length] = '\0';
    const ui_lettering lettering = book_text_lettering(design);
    return ui_text_block(NULL, &lettering, 0.0F, creator, arrangement->area, false, CREATOR_LINES);
}

/**
 * @brief Where the cover stands in a wide head.
 * @param design the book
 * @param w      width of the front
 * @param scale  size of the measures, 1 for the designed one
 * @param words  receives where the words beside it begin. Without a cover that is the left edge
 * @return the box of the cover, empty without one
 */
static ui_rect wide_picture(const book_design *design, float w, float scale, float *words) {
    const head_measures *head = measures(design);
    if (book_cover_picture() == NULL) {
        *words = head->left;
        return (ui_rect){0.0F, 0.0F, 0.0F, 0.0F};
    }
    const ui_rect place = head->places[design->front];
    *words = fmaxf(head->left, scale * head->starts[design->front]);
    return (ui_rect){design->front == BOOK_FRONT_RUNNING ? w - scale * place.x : scale * place.x, scale * place.y,
                     scale * place.w, scale * place.h};
}

/**
 * @brief Arranges a front with a head and a sheet below it.
 * @param design  the book
 * @param w       width of the front
 * @param h       height of the front
 * @param actions height of the buttons
 * @return where everything stands
 */
static book_arrangement arrange_wide(const book_design *design, float w, float h, float actions) {
    const head_measures *head = measures(design);
    const float scale = fminf(1.0F, w / head->width);
    book_arrangement arrangement;
    memset(&arrangement, 0, sizeof arrangement);
    float from = 0.0F;
    arrangement.picture = wide_picture(design, w, scale, &from);
    const bool running = arrangement.picture.w > 0.0F && design->front == BOOK_FRONT_RUNNING;
    arrangement.area =
        (ui_rect){from, head->words_top, fmaxf(1.0F, running ? scale * head->running_words : w - from - head->words_right), h};
    arrangement.actions =
        (ui_rect){from, 0.0F, fmaxf(1.0F, running ? arrangement.area.w : w - from - head->buttons_right), actions};
    arrangement.size = title_size(design, fmaxf(TITLE_LEAST, scale * head->title), arrangement.area.w);
    arrangement.title_lines = TITLE_LINES;
    const int all = text_lines(design, &arrangement);
    const float line = all > 0 ? head->title_below + head->leading : 0.0F;
    const float usual = scale * head->buttons_end - actions;
    // Without this first line nobody would find the way to the whole description, so the title gives way
    while (arrangement.title_lines > 1 &&
           head->words_top + title_height(design, &arrangement) + line + head->text_below > usual) {
        arrangement.title_lines--;
    }
    arrangement.title = (ui_rect){from, head->words_top, arrangement.area.w, title_height(design, &arrangement)};
    const float end = arrangement.title.y + arrangement.title.h;
    arrangement.actions.y = fminf(fmaxf(usual, end + line + head->text_below), fmaxf(0.0F, h - actions));
    const float room =
        floorf(fmaxf(0.0F, arrangement.actions.y - head->text_below - end - head->title_below) / head->leading + 0.01F);
    arrangement.text = (ui_rect){from, end + head->title_below, arrangement.area.w, head->leading * fminf(room, (float)all)};
    arrangement.text_full = head->leading * (float)all;
    const float top =
        roundf(fmaxf(scale * head->head, arrangement.actions.y + actions + head->buttons_below) + head->sheet_above);
    arrangement.sheet = (ui_rect){head->sheet_left, top, fmaxf(0.0F, w - head->sheet_left - head->sheet_right),
                                  fmaxf(0.0F, h - head->sheet_below - top)};
    return arrangement;
}

/**
 * @brief Arranges a front whose words stand below the cover.
 * @param design  the book
 * @param w       width of the front
 * @param h       height of the front
 * @param actions height of the buttons
 * @return where everything stands
 */
static book_arrangement arrange_narrow(const book_design *design, float w, float h, float actions) {
    const float scale = fminf(NARROW_GROWTH, w / NARROW);
    const float gaps = scale * (NARROW_ABOVE_TITLE + NARROW_BELOW_TITLE + NARROW_BELOW_TEXT);
    const bool covered = book_cover_picture() != NULL;
    const float leading = book_text_leading(design);
    book_arrangement arrangement;
    memset(&arrangement, 0, sizeof arrangement);
    arrangement.area =
        (ui_rect){BOOK_FOLD + scale * NARROW_SIDE, 0.0F, fmaxf(1.0F, w - BOOK_FOLD - 2.0F * scale * NARROW_SIDE), h};
    arrangement.actions =
        (ui_rect){arrangement.area.x, fmaxf(0.0F, h - scale * NARROW_FOOT - actions), arrangement.area.w, actions};
    arrangement.size = title_size(design, fmaxf(TITLE_LEAST, scale * NARROW_TITLE), arrangement.area.w);
    arrangement.title_lines = TITLE_LINES;
    float shown = 0.0F;
    if (h > BOOK_SMALL_FRONT) {
        const int all = text_lines(design, &arrangement);
        const int whole = TEXT_SHOWN + creator_lines(design, &arrangement);
        arrangement.text_full = leading * (float)all;
        shown = all > whole ? leading * ((float)whole + 0.5F) : arrangement.text_full;
    }
    // First the description loses lines, then the title, before the cover becomes too small
    float room = arrangement.actions.y - gaps - shown - title_height(design, &arrangement);
    while (room < (covered ? NARROW_COVER * h : 0.0F) && (shown > 2.0F * leading || arrangement.title_lines > 1)) {
        if (shown > 2.0F * leading) {
            shown = leading * (floorf(shown / leading - 1.0F) + 0.5F);
        } else {
            arrangement.title_lines--;
        }
        room = arrangement.actions.y - gaps - shown - title_height(design, &arrangement);
    }
    float used = 0.0F;
    if (covered && room > 0.0F) {
        if (book_is_embossed(design)) {
            const float top = scale * NARROW_EMBOSSED_TOP;
            const float side = ui_number_within(scale * NARROW_EMBOSSED, room - top);
            arrangement.picture = (ui_rect){(BOOK_FOLD + w - side) / 2.0F, top, side, side};
            used = top + side;
        } else {
            used = fminf(w, room);
            arrangement.picture = (ui_rect){0.0F, 0.0F, w, used};
        }
    }
    const float free = fmaxf(0.0F, room - used) / 2.0F;
    arrangement.title = (ui_rect){arrangement.area.x, used + free + scale * NARROW_ABOVE_TITLE, arrangement.area.w,
                                  title_height(design, &arrangement)};
    arrangement.text = (ui_rect){arrangement.area.x, arrangement.title.y + arrangement.title.h + scale * NARROW_BELOW_TITLE,
                                 arrangement.area.w, shown};
    return arrangement;
}

book_arrangement book_arrange(const book_design *design, float width, float height, float actions) {
    return design->info->contents ? arrange_wide(design, width, height, actions) : arrange_narrow(design, width, height, actions);
}

void book_paint_words_and_picture(ui_target *target, const book_design *design, const book_arrangement *arrangement) {
    if (arrangement->picture.w > 0.0F) {
        if (design->front == BOOK_FRONT_SOFTENED) {
            const ui_color ink = ui_color_mixed(design->ink, design->ground, book_text_color(design).a);
            ui_picture_soften(target, book_cover_picture(), design->ground, SOFT_TINT, ink, COVER_CONTRAST);
        }
        book_paint_front_cover(target, design, arrangement->picture);
        if (design->info->contents ? design->front == BOOK_FRONT_RUNNING : !book_is_embossed(design)) {
            const ui_rect close = book_close_area(design, target->w, target->h);
            ui_draw_round_rect(target, close, close.w / 2.0F, disc_color(design));
        }
    }
    const ui_lettering lettering = title_lettering(design, arrangement->size);
    (void)ui_text_block(target, &lettering, TITLE_LINE * arrangement->size, design->title, arrangement->title,
                        book_is_centered(design), arrangement->title_lines);
    ui_draw_path(target, design->ink);
}

void book_paint_sheet(ui_target *target, const book_design *design, const book_arrangement *arrangement) {
    const ui_rect rect = arrangement->sheet;
    if (rect.w <= 0.0F || rect.h <= 0.0F) {
        return;
    }
    const float radius = fminf(SHEET_RADIUS, fminf(rect.w, rect.h) / 2.0F);
    ui_draw_shadow(target, (ui_rect){rect.x, rect.y + 1.0F, rect.w, rect.h}, radius, 0.0F, 4.0F, ui_color_dark(85));
    ui_draw_round_rect(target, ui_rect_grown(rect, 1.0F), radius + 1.0F, ui_color_dark(34));
    ui_draw_round_rect(target, rect, radius, ui_color_rgb(design->info->paper, 1.0F));
}

ui_rect book_close_area(const book_design *design, float width, float height) {
    return height <= BOOK_SMALL_FRONT || book_is_compact(design) ? (ui_rect){width - 36.0F, 6.0F, 30.0F, 30.0F}
                                                                 : (ui_rect){width - 48.0F, 10.0F, 40.0F, 40.0F};
}
