/**
 * @file grounds.c
 * @brief Materials and decoration of the bindings 1 to 20.
 */
#include "bindings.h"
#include <kit/exact.h>
#include <math.h>
#include <string.h>

/**
 * @brief Lays threads of one point over the target, a dark, a light and a free one.
 * @param target  the target
 * @param pale    true for a light book, which gets thinner shadows
 * @param degrees direction in which they follow each other, as in ui_draw_gradient()
 * @param shade   opacity of the dark thread, 0 to 255
 * @param shine   opacity of the light thread, 0 to 255
 * @param period  points after which they repeat, 2 for no free one
 */
static void threads(ui_target *target, bool pale, float degrees, int shade, int shine, float period) {
    // The bright threads do not show on a light ground, so full shadows would only turn it gray
    shade = pale ? shade * 5 / 9 : shade;
    ui_gradient gradient = {.count = 0, .repeats = true};
    ui_gradient_add(&gradient, 0.0F, ui_color_dark(shade));
    ui_gradient_add(&gradient, 1.0F, ui_color_dark(shade));
    ui_gradient_add(&gradient, 1.0F, ui_color_light(shine));
    ui_gradient_add(&gradient, 2.0F, ui_color_light(shine));
    if (period > 2.0F) {
        ui_gradient_add(&gradient, 2.0F, ui_color_dark(0));
        ui_gradient_add(&gradient, period, ui_color_dark(0));
    }
    ui_draw_gradient(target, ui_target_area(target), degrees, &gradient);
}

void book_paint_linen(ui_target *target, bool pale) {
    threads(target, pale, 90.0F, 23, 18, 3.0F);
    threads(target, pale, 0.0F, 28, 20, 3.0F);
}

/**
 * @brief Repeats dots of one color over the target.
 * @param target the target
 * @param tile   size and place of a tile
 * @param solid  radius up to which a dot is solid
 * @param gone   radius at which it has run out
 * @param color  the color
 */
static void dots(ui_target *target, ui_tile tile, float solid, float gone, ui_color color) {
    ui_gradient gradient = {.count = 0, .repeats = false};
    ui_gradient_add(&gradient, solid, color);
    ui_gradient_add(&gradient, gone, ui_color_faded(color, 0.0F));
    ui_draw_tiles(target, ui_target_area(target), &tile, &gradient);
}

void book_paint_grain(ui_target *target, book_material material, bool pale) {
    if (material == BOOK_MATERIAL_WOVEN) {
        threads(target, pale, 90.0F, 11, 11, 2.0F);
        threads(target, pale, 0.0F, 11, 11, 2.0F);
    } else if (material == BOOK_MATERIAL_RIBBED) {
        threads(target, pale, 0.0F, 10, 13, 3.0F);
    } else if (material == BOOK_MATERIAL_GRAINED) {
        dots(target, (ui_tile){2.0F, 3.0F, 7.0F, 5.0F, true}, 0.8F, 1.4F, ui_color_light(31));
        dots(target, (ui_tile){0.0F, 0.0F, 5.0F, 7.0F, true}, 0.8F, 1.4F, ui_color_dark(31));
    }
}

/**
 * @brief Fills a strip across the whole width.
 * @param target the target
 * @param y      its upper edge
 * @param height its height
 * @param color  the color
 */
static void across(ui_target *target, float y, float height, ui_color color) {
    ui_draw_rect(target, (ui_rect){0.0F, y, target->w, height}, color);
}

/**
 * @brief Paints #BOOK_BINDING_LINEN: the printed border, whose distance, gap and style are its measures.
 * @param target the spine
 * @param design the book
 */
static void linen(ui_target *target, const book_design *design) {
    book_paint_linen(target, design->pale);
    const ui_line_style style = (ui_line_style)(int)design->measures[3];
    const float tops[] = {design->measures[1], design->measures[1] + 1.0F + design->measures[2],
                          target->h - design->measures[1] - 1.0F, target->h - design->measures[1] - 2.0F - design->measures[2]};
    for (int index = 0; index < UI_COUNT(tops); index++) {
        ui_draw_line(target, 0.0F, tops[index], target->w, 1.0F, style, design->foil);
    }
}

/**
 * @brief How much darker than the book the back of #BOOK_BINDING_HALF_LINEN is.
 * @param design the book
 * @return the opacity of the black on it, 0 to 1
 */
static float back_darkness(const book_design *design) { return design->measures[2] / 100.0F; }

/**
 * @brief Strength of the strongest field of #BOOK_BINDING_COLOR_FIELDS.
 * @param design the book
 * @return the opacity of the ink in it, 0 to 1
 */
static float field_strength(const book_design *design) { return design->measures[5] / 100.0F; }

ui_color book_spine_ground(const book_design *design) {
    return design->binding == BOOK_BINDING_HALF_LINEN
               ? ui_color_mixed(ui_color_rgb(0U, 1.0F), design->ground, back_darkness(design))
               : design->ground;
}

bool book_spine_field(const book_design *design, ui_color *field) {
    if (design->binding != BOOK_BINDING_COLOR_FIELDS) {
        return false;
    }
    *field = ui_color_mixed(design->ink, design->ground, field_strength(design));
    return true;
}

/**
 * @brief Paints #BOOK_BINDING_HALF_LINEN. Its measures are free, the darkness of the back, the height of the stripe
 * and its place.
 * @param target the spine
 * @param design the book
 */
static void half_linen(ui_target *target, const book_design *design) {
    across(target, 0.0F, target->h, ui_color_rgb(0U, back_darkness(design)));
    across(target, design->measures[4], 1.0F, design->foil);
    across(target, design->measures[4] + 1.0F, design->measures[3], design->soft);
    across(target, design->measures[4] + 1.0F + design->measures[3], 1.0F, design->foil);
    book_paint_linen(target, design->pale);
}

/**
 * @brief Paints #BOOK_BINDING_LEATHER: the raised bands, whose distances are its measures.
 * @param target the spine
 * @param design the book
 */
static void leather(ui_target *target, const book_design *design) {
    const float tops[] = {target->h - 79.0F - design->measures[1], target->h - 79.0F, target->h - 21.0F,
                          9.0F + design->measures[2] * 15.0F, 9.0F};
    const ui_stop band[] = {{0.0F, ui_color_dark(0)},   {1.0F, ui_color_dark(77)},   {4.0F, ui_color_light(89)},
                            {7.0F, ui_color_light(26)}, {11.0F, ui_color_dark(102)}, {13.0F, ui_color_dark(0)}};
    for (int index = 0; index < UI_COUNT(tops); index++) {
        ui_draw_ramp(target, (ui_rect){0.0F, tops[index], target->w, 13.0F}, 180.0F, band, UI_COUNT(band));
    }
}

/**
 * @brief Paints #BOOK_BINDING_TITLE_PLATE. The plate comes with the title.
 * @param target the spine
 * @param design the book
 */
static void title_plate(ui_target *target, const book_design *design) { book_paint_linen(target, design->pale); }

/**
 * @brief Paints #BOOK_BINDING_COLOR_FIELDS. Its measures are the width of the fields, that of the strong stripe, the
 * strength of the middle field, the angle and the strength of the strong one.
 * @param target the spine
 * @param design the book
 */
static void color_fields(ui_target *target, const book_design *design) {
    const float end = ui_gradient_length(ui_target_area(target), design->measures[4]);
    const ui_color middle = ui_color_faded(design->ink, design->measures[3] / 100.0F);
    const ui_color strong = ui_color_faded(design->ink, field_strength(design));
    ui_gradient gradient = {.count = 0, .repeats = false};
    ui_gradient_add_stripe(&gradient, -1.0F, design->measures[2], strong);
    ui_gradient_add(&gradient, end - 3.0F * design->measures[1] - UI_SOFT_EDGE, ui_color_faded(design->ink, 0.0F));
    ui_gradient_add(&gradient, end - 3.0F * design->measures[1] + UI_SOFT_EDGE, design->faint);
    ui_gradient_add(&gradient, end - 2.0F * design->measures[1] - UI_SOFT_EDGE, design->faint);
    ui_gradient_add(&gradient, end - 2.0F * design->measures[1] + UI_SOFT_EDGE, middle);
    ui_gradient_add(&gradient, end - design->measures[1] - UI_SOFT_EDGE, middle);
    ui_gradient_add(&gradient, end - design->measures[1] + UI_SOFT_EDGE, strong);
    ui_draw_gradient(target, ui_target_area(target), design->measures[4], &gradient);
}

/**
 * @brief Paints #BOOK_BINDING_PAPER_BAND. Its measures are the height, the paper, and the place, thickness and style
 * of the line on it.
 * @param target the spine
 * @param design the book
 */
static void paper_band(ui_target *target, const book_design *design) {
    const float top = target->h - design->measures[1];
    ui_draw_shadow(target, (ui_rect){-20.0F, top - 1.0F, target->w + 40.0F, design->measures[1] + 20.0F}, 0.0F, 0.0F, 3.0F,
                   ui_color_dark(85));
    across(target, top, design->measures[1], ui_color_rgb(design->label, 1.0F));
    across(target, top, 1.0F, ui_color_light(255));
    ui_draw_line(target, 0.0F, top + design->measures[3], target->w, design->measures[4], (ui_line_style)(int)design->measures[5],
                 ui_color_faded(design->ground, 0.6F));
}

/**
 * @brief Paints a disc with a hole.
 * @param target the target
 * @param x      its middle
 * @param y      the same downwards
 * @param radius its radius
 * @param hole   radius of the hole, or 0 for none
 * @param color  the color
 */
static void disc(ui_target *target, float x, float y, float radius, float hole, ui_color color) {
    plutovg_canvas_circle(target->canvas, x, y, radius);
    if (hole > 0.0F) {
        plutovg_canvas_circle(target->canvas, x, y, hole);
    }
    plutovg_canvas_set_fill_rule(target->canvas, PLUTOVG_FILL_RULE_EVEN_ODD);
    ui_draw_path(target, color);
    plutovg_canvas_set_fill_rule(target->canvas, PLUTOVG_FILL_RULE_NON_ZERO);
}

/**
 * @brief Paints #BOOK_BINDING_CIRCLES. Its measures are the place in percent, two radii and the kind of ring.
 * @param target the spine
 * @param design the book
 */
static void circles(ui_target *target, const book_design *design) {
    static const float holes[] = {0.0F, 0.0F, 0.5F, 0.62F, 0.76F};
    const float hole = holes[(int)design->measures[5]];
    const float x = target->w * design->measures[1] / 100.0F;
    const float y = target->h * design->measures[2] / 100.0F;
    disc(target, x, target->h * 0.04F, design->measures[3] * 0.7F, 0.0F, design->faint);
    disc(target, target->w - x, y * 0.55F, design->measures[4] * 0.7F, design->measures[4] * 0.7F * hole, design->faint);
    disc(target, target->w - x, target->h, design->measures[4], 0.0F, design->faint);
    disc(target, x, y, design->measures[3], design->measures[3] * hole, design->soft);
}

/**
 * @brief Repeats broad faint stripes with a narrow stronger one in between.
 * @param target  the spine
 * @param design  the book
 * @param degrees direction as in ui_draw_gradient()
 * @param broad   width of the faint stripe
 * @param from    start of the strong one
 * @param to      its end. Not above `from` for none
 * @param period  length after which both repeat
 */
static void bars(ui_target *target, const book_design *design, float degrees, float broad, float from, float to, float period) {
    const float edge = ui_exact_is_straight(degrees) ? 0.0F : 0.4F;
    const ui_color none = ui_color_faded(design->ink, 0.0F);
    ui_gradient gradient = {.count = 0, .repeats = true};
    ui_gradient_add(&gradient, 0.0F, design->faint);
    ui_gradient_add(&gradient, broad, design->faint);
    ui_gradient_add(&gradient, broad + edge, none);
    if (to > from) {
        ui_gradient_add(&gradient, from, none);
        ui_gradient_add(&gradient, from + edge, design->soft);
        ui_gradient_add(&gradient, to, design->soft);
        ui_gradient_add(&gradient, to + edge, none);
    }
    ui_gradient_add(&gradient, period - edge, none);
    ui_gradient_add(&gradient, period, edge > 0.0F ? design->faint : none);
    ui_draw_gradient(target, ui_target_area(target), degrees, &gradient);
}

/**
 * @brief Paints #BOOK_BINDING_STRIPES. Its measures are the angle, the broad stripe, the gap and the narrow stripe.
 * @param target the spine
 * @param design the book
 */
static void stripes(ui_target *target, const book_design *design) {
    static const float angles[] = {20.0F, 32.0F, 45.0F, 58.0F, 122.0F, 135.0F, 148.0F, 160.0F};
    const float from = design->measures[2] + design->measures[3] * 0.5F;
    bars(target, design, angles[(int)design->measures[1]], design->measures[2], from, from + design->measures[4],
         design->measures[2] + design->measures[3] + design->measures[4]);
}

/**
 * @brief Paints #BOOK_BINDING_WRAPAROUND. Its measures are the part of the cover, its height, its strength and where
 * it runs out.
 * @param target the spine
 * @param design the book
 */
static void wraparound(ui_target *target, const book_design *design) {
    const float h = target->h * design->measures[2] / 100.0F;
    const float w = h / ui_picture_ratio(book_cover_picture());
    ui_picture_place(target, book_cover_picture(), (ui_rect){(target->w - w) * design->measures[1] / 100.0F, target->h - h, w, h},
                     design->measures[3], target->h * design->measures[4] / 100.0F, target->h * 0.8F);
}

/**
 * @brief Adds one ornament of the border on the spine.
 * @param canvas receives the ornament in its current path
 * @param kind   0 for a bow tie, 1 for a dot, 2 for a house, 3 for a ring, 4 for a bar, anything else for an arch
 * @param x      left edge of its square
 * @param y      upper edge of its square
 * @param size   side of its square
 */
static void ornament(plutovg_canvas_t *canvas, int kind, float x, float y, float size) {
    const float middle = x + size / 2.0F;
    if (kind == 0) {
        for (int half = 0; half < 2; half++) {
            const float far = x + (float)half * size;
            plutovg_canvas_move_to(canvas, middle, y + size / 2.0F);
            plutovg_canvas_line_to(canvas, far, y);
            plutovg_canvas_line_to(canvas, far, y + size);
            plutovg_canvas_close_path(canvas);
        }
    } else if (kind == 1 || kind == 3) {
        plutovg_canvas_circle(canvas, middle, y + size / 2.0F, size * (kind == 1 ? 0.2475F : 0.361F));
        if (kind == 3) {
            plutovg_canvas_circle(canvas, middle, y + size / 2.0F, size * 0.219F);
        }
    } else if (kind == 2) {
        plutovg_canvas_move_to(canvas, middle, y);
        plutovg_canvas_line_to(canvas, x + size, y + size * 0.866F);
        plutovg_canvas_line_to(canvas, x + size, y + size);
        plutovg_canvas_line_to(canvas, x, y + size);
        plutovg_canvas_line_to(canvas, x, y + size * 0.866F);
        plutovg_canvas_close_path(canvas);
    } else if (kind == 4) {
        plutovg_canvas_rect(canvas, x, y, size * 0.45F, size);
    } else {
        plutovg_canvas_circle(canvas, middle, y + size, size * 0.66F);
        plutovg_canvas_circle(canvas, middle, y + size, size * 0.414F);
    }
}

/**
 * @brief Paints #BOOK_BINDING_ORNAMENTAL_FRAME. Its measures are the size of the ornaments, their kind and the line
 * below them.
 * @param target the spine
 * @param design the book
 */
static void ornamental_frame(ui_target *target, const book_design *design) {
    const float size = design->measures[1];
    const float middle = (target->w - size) / 2.0F;
    plutovg_canvas_set_fill_rule(target->canvas, PLUTOVG_FILL_RULE_EVEN_ODD);
    const float left = middle - ceilf(middle / size) * size;
    for (int index = 0; index < ui_number_steps((double)left, (double)target->w, (double)size); index++) {
        const float x = left + (float)index * size;
        plutovg_canvas_save(target->canvas);
        plutovg_canvas_clip_rect(target->canvas, x, 7.0F, size, size);
        ornament(target->canvas, (int)design->measures[2], x, 7.0F, size);
        ui_draw_path(target, design->foil);
        plutovg_canvas_restore(target->canvas);
    }
    plutovg_canvas_set_fill_rule(target->canvas, PLUTOVG_FILL_RULE_NON_ZERO);
    across(target, 11.0F + size, design->measures[3], design->foil);
    across(target, target->h - 10.0F, 1.0F, design->foil);
}

/**
 * @brief Paints #BOOK_BINDING_NOTEBOOK. Its measures from the third on are color, place and height of the elastic
 * band.
 * @param target the spine
 * @param design the book
 */
static void notebook(ui_target *target, const book_design *design) {
    static const uint32_t bands[] = {0U, 0x1F2124U, 0xB3261EU, 0xE8B321U, 0x2F6F8FU};
    const ui_color color = (int)design->measures[3] == 0 ? ui_color_mixed(design->ink, design->ground, 0.6F)
                                                         : ui_color_rgb(bands[(int)design->measures[3]], 1.0F);
    dots(target, (ui_tile){0.0F, 0.0F, 4.0F, 5.0F, false}, 1.0F, 1.5F, ui_color_dark(20));
    across(target, design->measures[4], design->measures[5], color);
}

/**
 * @brief The capital letter of a small one, for Latin, Greek and Cyrillic.
 * @param letter any character
 * @return the capital letter, or the character itself
 */
static int capital(int letter) {
    if ((letter >= 'a' && letter <= 'z') || (letter >= 0xE0 && letter <= 0xFE && letter != 0xF7) ||
        (letter >= 0x3B1 && letter <= 0x3C9 && letter != 0x3C2) || (letter >= 0x430 && letter <= 0x44F)) {
        return letter - 32;
    }
    if (letter >= 0x450 && letter <= 0x45F) {
        return letter - 80;
    }
    if (letter == 0x131) {
        return 'I';
    }
    // In these blocks capitals and small letters alternate
    const bool odd = (letter >= 0x100 && letter <= 0x137) || (letter >= 0x14A && letter <= 0x177);
    const bool even = (letter >= 0x139 && letter <= 0x148) || (letter >= 0x179 && letter <= 0x17E);
    return (odd && letter % 2 == 1) || (even && letter % 2 == 0) ? letter - 1 : letter;
}

/**
 * @brief The large initial.
 * @param design the book
 * @param size   size of the font
 * @param letter receives the letter with a closing zero
 * @return its lettering
 */
static ui_lettering initial(const book_design *design, float size, char letter[8]) {
    const bool serif = design->face >= BOOK_ASSET_SOURCE_SERIF && design->face <= BOOK_ASSET_PLAYFAIR;
    const size_t length = strlen(design->title);
    memset(letter, 0, 8U);
    if (length > 0U) {
        size_t used = 0U;
        const int character = capital(ui_text_next(design->title, length, &used));
        memcpy(letter, design->title, used);
        if (character < 0x80) {
            letter[0] = (char)character;
            letter[1] = '\0';
        } else if (character < 0x800) {
            letter[0] = (char)(0xC0U | (uint32_t)character >> 6U);
            letter[1] = (char)(0x80U | ((uint32_t)character & 0x3FU));
        }
    }
    return ui_lettering_of(book_asset_font(serif ? BOOK_ASSET_INITIAL_SERIF : BOOK_ASSET_INITIAL_SANS), size, 0.0F);
}

/**
 * @brief Adds the initial to the current path, turned by the fourth measure.
 * @param target the spine
 * @param design the book
 * @param size   size of the font
 * @param line   height of its line
 * @param center middle of the letter
 * @param top    upper edge of the line
 */
static void initial_path(ui_target *target, const book_design *design, float size, float line, float center, float top) {
    char letter[8];
    const ui_lettering lettering = initial(design, size, letter);
    const float w = ui_text_width(&lettering, letter, strlen(letter));
    ui_draw_turned(target, center, top + line / 2.0F, design->measures[4]);
    ui_text_path(target, &lettering, line, letter, strlen(letter), center - w / 2.0F, top);
}

/**
 * @brief Paints #BOOK_BINDING_INITIAL. Its measures are the size, the distance from the foot, the strength and the
 * turn.
 * @param target the spine
 * @param design the book
 */
static void large_initial(ui_target *target, const book_design *design) {
    const float line = design->measures[1] * 0.72F;
    plutovg_canvas_save(target->canvas);
    initial_path(target, design, design->measures[1], line, target->w / 2.0F, target->h - design->measures[2] - line);
    ui_draw_path(target, ui_color_faded(design->ink, design->measures[3]));
    plutovg_canvas_restore(target->canvas);
}

/**
 * @brief Where the voice curve starts. Test shelves count their podcasts, real permanent IDs are no numbers.
 * @param id permanent identifier
 * @return a remainder from 0 to 6
 */
static uint32_t voice_start(const char *id) {
    uint32_t rest = 0U;
    for (const char *digit = id; *digit != '\0'; digit++) {
        if (*digit < '0' || *digit > '9') {
            return book_number(id, "") % 7U;
        }
        rest = (rest * 10U + (uint32_t)(*digit - '0')) % 7U;
    }
    return rest;
}

/**
 * @brief Paints #BOOK_BINDING_VOICE. Its measures are the strength and the width of the curve.
 * @param target the spine
 * @param design the book
 */
static void voice(ui_target *target, const book_design *design) {
    const char *id = design->info->id;
    const int count = 30 + (int)(book_number(id, "n") % 26U);
    const float round = (float)(book_number(id, "r") % 2U) * 2.5F;
    const float broad = 3.0F + (float)(book_number(id, "b") % 5U);
    const double start = (double)voice_start(id);
    const float length = 120.0F;
    const float height = 0.62F * target->w * design->measures[2];
    const float unit = length / (float)(count * 10);
    uint32_t number = book_number(id, "w");
    for (int index = 0; index < count; index++) {
        number = ui_number_after(number);
        const double wave = fabs(ui_exact_sine((double)index * 0.31 + start));
        const float h = (8.0F + (float)((double)(number % 1000U) / 1000.0 * 84.0 * (0.35 + 0.65 * wave))) / 100.0F * height;
        const float at = ((float)(index * 10) + 2.0F) * unit;
        const float radius = fminf(round, broad / 2.0F) * unit;
        plutovg_canvas_round_rect(target->canvas, (target->w - h) / 2.0F, target->h - target->w - 128.0F + at, h, broad * unit,
                                  radius, radius);
    }
    ui_draw_path(target, ui_color_faded(design->ink, design->measures[1]));
}

/**
 * @brief Paints #BOOK_BINDING_LEATHER_CORNERS. Its measures are the height of the leather, a free one, its darkness
 * and the distance of the second line.
 * @param target the spine
 * @param design the book
 */
static void leather_corners(ui_target *target, const book_design *design) {
    const ui_color skin = ui_color_rgb(0U, design->measures[3] / 100.0F);
    const float height = design->measures[1];
    across(target, 0.0F, height, skin);
    across(target, height, 1.0F, design->foil);
    across(target, height + 1.0F + design->measures[4], 1.0F, design->foil);
    across(target, target->h - height - 1.0F, 1.0F, design->foil);
    across(target, target->h - height, height, skin);
}

/**
 * @brief Paints #BOOK_BINDING_RAYS. Its measures are the place of the sun, the width of the rays, the size of the sun
 * and its strength.
 * @param target the spine
 * @param design the book
 */
static void rays(ui_target *target, const book_design *design) {
    static const float widths[] = {4.0F, 5.0F, 6.0F, 7.5F, 9.0F, 10.0F, 12.0F};
    const float x = target->w * (design->measures[1] / 100.0F);
    const float y = target->h * 1.04F;
    const float reach = 1.5F * (target->w + target->h);
    const float step = widths[(int)design->measures[2]];
    for (int index = 0; index < ui_number_steps(0.0, 359.0, 2.0 * (double)step); index++) {
        const float angle = 2.0F * step * (float)index;
        const double from = ui_exact_radians(angle);
        const double to = ui_exact_radians(angle + step);
        plutovg_canvas_move_to(target->canvas, x, y);
        plutovg_canvas_line_to(target->canvas, x + reach * (float)ui_exact_sine(from), y - reach * (float)ui_exact_cosine(from));
        plutovg_canvas_line_to(target->canvas, x + reach * (float)ui_exact_sine(to), y - reach * (float)ui_exact_cosine(to));
        plutovg_canvas_close_path(target->canvas);
    }
    ui_draw_path(target, design->faint);
    disc(target, x, target->h + 0.015F * design->measures[3], 0.225F * design->measures[3], 0.0F,
         ui_color_mixed(design->ink, design->ground, design->measures[4] / 100.0F));
}

/**
 * @brief Paints #BOOK_BINDING_PINSTRIPES. Its measures are the broad stripe, the gap, the narrow stripe and the gap
 * behind it.
 * @param target the spine
 * @param design the book
 */
static void pinstripes(ui_target *target, const book_design *design) {
    const float from = design->measures[1] + design->measures[2];
    bars(target, design, 90.0F, design->measures[1], from, from + design->measures[3],
         from + design->measures[3] + design->measures[4]);
}

void book_paint_ground(ui_target *target, const book_design *design) {
    static void (*const grounds[])(ui_target *, const book_design *) = {
        [BOOK_BINDING_LINEN] = linen,
        [BOOK_BINDING_HALF_LINEN] = half_linen,
        [BOOK_BINDING_LEATHER] = leather,
        [BOOK_BINDING_TITLE_PLATE] = title_plate,
        [BOOK_BINDING_COLOR_FIELDS] = color_fields,
        [BOOK_BINDING_PAPER_BAND] = paper_band,
        [BOOK_BINDING_CIRCLES] = circles,
        [BOOK_BINDING_STRIPES] = stripes,
        [BOOK_BINDING_WRAPAROUND] = wraparound,
        [BOOK_BINDING_ORNAMENTAL_FRAME] = ornamental_frame,
        [BOOK_BINDING_NOTEBOOK] = notebook,
        [BOOK_BINDING_INITIAL] = large_initial,
        [BOOK_BINDING_VOICE] = voice,
        [BOOK_BINDING_LEATHER_CORNERS] = leather_corners,
        [BOOK_BINDING_RAYS] = rays,
        [BOOK_BINDING_PINSTRIPES] = pinstripes,
    };
    if (design->binding >= UI_COUNT(grounds)) {
        book_paint_drawing(target, design);
    } else if (grounds[design->binding] != NULL) {
        grounds[design->binding](target, design);
    }
}

float book_foot_height(const book_design *design) {
    switch (design->binding) {
    case BOOK_BINDING_LINEN:
        return design->measures[1] + design->measures[2] + 2.0F;
    case BOOK_BINDING_LEATHER:
        return 26.0F;
    case BOOK_BINDING_PAPER_BAND:
        return design->measures[1];
    case BOOK_BINDING_ORNAMENTAL_FRAME:
        return 10.0F;
    case BOOK_BINDING_LEATHER_CORNERS:
        return design->measures[1] + 1.0F;
    default:
        return 0.0F;
    }
}
