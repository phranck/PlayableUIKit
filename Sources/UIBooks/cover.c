/**
 * @file cover.c
 * @brief How a cover becomes a part of the book: it runs out into the binding, or an embossing holds it.
 */
#include "bindings.h"
#include <math.h>

/** @brief Share of the height of a cover on the spine down to which it is seen completely. Below it runs out. */
#define SPINE_FULL 0.66F
/** @brief Room between the head of a spine and its title. */
#define HEAD_GAP 12.0F
/** @brief Height of the head without a cover. The sign of the host reaches down that far. */
#define BARE_HEAD 16.0F
/** @brief Distance of the recess from the sides of a spine. */
#define RECESS_SIDE 4.0F
/** @brief Distance of the recess from the upper edge of a spine. */
#define RECESS_TOP 7.0F
/** @brief Distance of the cover from the edge of the recess. */
#define RECESS_EDGE 3.0F

/** @brief The end of an axis at which an image does not run out. */
#define SEEN ((ui_fade){-1000001.0F, -1000000.0F})

book_front book_front_of(const char *id) {
    return id != NULL ? (book_front)(book_number(id, "-front") % (uint32_t)BOOK_FRONTS) : BOOK_FRONT_EDGE;
}

/**
 * @brief The same rectangle, further down.
 * @param rect the rectangle
 * @param by   how far in points
 * @return the new rectangle
 */
static ui_rect lowered(ui_rect rect, float by) { return (ui_rect){rect.x, rect.y + by, rect.w, rect.h}; }

/**
 * @brief Presses a flat hollow into the binding.
 * @param target the target
 * @param rect   the hollow
 */
static void paint_recess(ui_target *target, ui_rect rect) {
    const float radius = 4.0F;
    ui_draw_round_rect(target, rect, radius, ui_color_dark(34));
    ui_draw_rim(target, rect, lowered(rect, 1.5F), radius, 3.0F, ui_color_dark(153));
    ui_draw_rim(target, rect, ui_rect_grown(rect, -0.5F), radius, 0.0F, ui_color_dark(85));
    ui_draw_rim(target, lowered(rect, 1.0F), rect, radius, 0.0F, ui_color_light(61));
}

/**
 * @brief Paints a cover with round corners.
 * @param target the target
 * @param rect   the place of the cover
 * @param radius radius of its corners
 */
static void paint_inlaid(ui_target *target, ui_rect rect, float radius) {
    plutovg_canvas_save(target->canvas);
    plutovg_canvas_round_rect(target->canvas, rect.x, rect.y, rect.w, rect.h, radius, radius);
    ui_picture_fill(target, book_cover_picture(), rect, 1.0F);
    plutovg_canvas_restore(target->canvas);
}

bool book_is_embossed(const book_design *design) {
    return design->front == BOOK_FRONT_RECESS || design->front == BOOK_FRONT_FRAME;
}

/**
 * @brief Paints a cover that lies in an embossing: a thin edge and a shadow of its own.
 * @param target the target
 * @param rect   the place of the cover
 */
static void paint_laid(ui_target *target, ui_rect rect) {
    const float radius = 2.0F;
    ui_draw_shadow(target, lowered(rect, 3.0F), radius, 0.0F, 8.0F, ui_color_dark(68));
    ui_draw_shadow(target, lowered(rect, 1.0F), radius, 0.0F, 2.0F, ui_color_dark(102));
    ui_draw_round_rect(target, ui_rect_grown(rect, 0.5F), radius + 0.5F, ui_color_dark(85));
    paint_inlaid(target, rect, radius);
}

/**
 * @brief Presses the line of a frame into the binding.
 * @param target the target
 * @param rect   outer edge of the line
 * @param radius radius of its corners
 * @param width  thickness of the line
 */
static void paint_groove(ui_target *target, ui_rect rect, float radius, float width) {
    const ui_rect inner = ui_rect_grown(rect, -width);
    const float round = radius - width;
    ui_draw_frame(target, rect, radius, width, UI_LINE_SOLID, ui_color_dark(51));
    ui_draw_rim(target, inner, lowered(inner, 1.0F), round, 1.0F, ui_color_dark(102));
    ui_draw_rim(target, inner, lowered(inner, -1.0F), round, 0.0F, ui_color_light(51));
    ui_draw_rim(target, lowered(rect, 1.0F), rect, radius, 0.0F, ui_color_light(85));
}

/**
 * @brief Paints a cover that runs out. Its square may be higher than the place it has.
 * @param target the front
 * @param design the book
 * @param rect   the place of the cover
 */
static void paint_running(ui_target *target, const book_design *design, ui_rect rect) {
    const float side = rect.w;
    ui_run across = {SEEN, SEEN};
    // Cut sharply where the place ends
    ui_run down = {SEEN, {rect.y + rect.h, rect.y + rect.h - 0.01F}};
    const bool wide = design->info->contents;
    ui_rect cover = {rect.x, rect.y, side, side};
    if (design->front == BOOK_FRONT_RUNNING) {
        down.end = (ui_fade){rect.y + 0.98F * rect.h, rect.y + 0.62F * rect.h};
        if (wide) {
            across.begin = (ui_fade){rect.x + 0.08F * side, rect.x + 0.58F * side};
        }
    } else if (design->front == BOOK_FRONT_SOFTENED) {
        down.end = (ui_fade){rect.y + rect.h, rect.y + 0.70F * rect.h};
        if (wide) {
            across.end = (ui_fade){rect.x + side, rect.x + 0.66F * side};
        }
    } else if (design->front == BOOK_FRONT_MELTING) {
        const float square = fminf(side, rect.h);
        const float edge = 0.2F * square;
        cover = (ui_rect){rect.x + (side - square) / 2.0F, rect.y, square, square};
        across = (ui_run){{cover.x, cover.x + edge}, {cover.x + square, cover.x + square - edge}};
        down = (ui_run){{rect.y, rect.y + edge}, {rect.y + square, rect.y + square - edge}};
    }
    ui_picture_blend(target, book_cover_picture(), cover, 1.0F, across, down);
}

void book_paint_front_cover(ui_target *target, const book_design *design, ui_rect rect) {
    if (design->front == BOOK_FRONT_RECESS) {
        const float edge = 8.0F;
        paint_recess(target, rect);
        if (rect.w > 2.0F * edge) {
            paint_laid(target, ui_rect_grown(rect, -edge));
        }
    } else if (design->front == BOOK_FRONT_FRAME) {
        const float inset = 7.0F;
        const float edge = 13.0F;
        if (rect.w > 2.0F * edge) {
            const ui_rect inner = ui_rect_grown(rect, -inset);
            paint_groove(target, rect, 9.0F, 2.0F);
            ui_draw_round_rect(target, inner, 5.0F, ui_color_dark(34));
            paint_groove(target, inner, 5.0F, 1.0F);
            paint_inlaid(target, ui_rect_grown(rect, -edge), 0.0F);
        }
    } else {
        paint_running(target, design, rect);
    }
}

float book_spine_head(float width) { return (book_cover_picture() != NULL ? width : BARE_HEAD) + HEAD_GAP; }

void book_paint_spine_cover(ui_target *target, const book_design *design) {
    const float w = target->w;
    if (book_cover_picture() == NULL) {
        return;
    }
    const float side = w - 2.0F * (RECESS_SIDE + RECESS_EDGE);
    if (book_is_embossed(design) && side > 0.0F) {
        const ui_rect rect = {RECESS_SIDE, RECESS_TOP, w - 2.0F * RECESS_SIDE, w - 2.0F * RECESS_SIDE};
        paint_recess(target, rect);
        paint_inlaid(target, ui_rect_grown(rect, -RECESS_EDGE), 3.0F);
    } else {
        ui_picture_place(target, book_cover_picture(), (ui_rect){0.0F, 0.0F, w, w}, 1.0F, w, SPINE_FULL * w);
    }
}
