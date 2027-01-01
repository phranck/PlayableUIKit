/**
 * @file drawing.c
 * @brief Pen and random values of the drawn bindings, and the way their area fills a book.
 */
#include "drawing.h"
#include <math.h>

double book_random(book_drawing *drawing, double low, double high) {
    drawing->number = ui_number_after(drawing->number);
    return low + (high - low) * (double)((drawing->number >> 8U) % 10000U) / 10000.0;
}

int book_random_int(book_drawing *drawing, int low, int high) {
    return (int)floor(book_random(drawing, (double)low, (double)high + 0.9999));
}

void book_print_area(book_drawing *drawing, int path, double opacity, ui_color color) {
    plutovg_canvas_set_rgba(drawing->target->canvas, color.r, color.g, color.b, (float)opacity);
    plutovg_canvas_fill_path(drawing->target->canvas, drawing->paths[path]);
    plutovg_path_reset(drawing->paths[path]);
}

void book_print_line(book_drawing *drawing, int path, double opacity, double width, ui_color color) {
    plutovg_canvas_set_rgba(drawing->target->canvas, color.r, color.g, color.b, (float)opacity);
    plutovg_canvas_set_line_width(drawing->target->canvas, (float)width);
    plutovg_canvas_stroke_path(drawing->target->canvas, drawing->paths[path]);
    plutovg_path_reset(drawing->paths[path]);
}

/** @brief What is special about a drawing. */
typedef struct {
    void (*draw)(book_drawing *drawing); /**< @brief Draws it. */
    bool stretched;         /**< @brief True when the area takes the proportions of the book, false when it is cut. */
    book_material material; /**< @brief Structure of the ground below it. */
} drawing_plan;

void book_paint_drawing(ui_target *target, const book_design *design) {
    static const drawing_plan plans[] = {
        [BOOK_BINDING_FILM_STRIP] = {book_draw_film_strip, false, BOOK_MATERIAL_PLAIN},
        [BOOK_BINDING_STAVES] = {book_draw_staves, false, BOOK_MATERIAL_PLAIN},
        [BOOK_BINDING_BLUEPRINT] = {book_draw_blueprint, false, BOOK_MATERIAL_PLAIN},
        [BOOK_BINDING_CONTOURS] = {book_draw_contours, false, BOOK_MATERIAL_PLAIN},
        [BOOK_BINDING_STAR_CHART] = {book_draw_star_chart, false, BOOK_MATERIAL_PLAIN},
        [BOOK_BINDING_NEWSPAPER] = {book_draw_newspaper, false, BOOK_MATERIAL_PLAIN},
        [BOOK_BINDING_CIRCUIT] = {book_draw_circuit, false, BOOK_MATERIAL_PLAIN},
        [BOOK_BINDING_ART_DECO] = {book_draw_art_deco, true, BOOK_MATERIAL_PLAIN},
        [BOOK_BINDING_PLAYING_FIELD] = {book_draw_playing_field, false, BOOK_MATERIAL_PLAIN},
        [BOOK_BINDING_RACING_STRIPES] = {book_draw_racing_stripes, false, BOOK_MATERIAL_PLAIN},
        [BOOK_BINDING_VINES] = {book_draw_vines, false, BOOK_MATERIAL_PLAIN},
        [BOOK_BINDING_THREAD_SEWN] = {book_draw_thread_sewn, true, BOOK_MATERIAL_WOVEN},
        [BOOK_BINDING_MOUNTAINS] = {book_draw_mountains, false, BOOK_MATERIAL_PLAIN},
        [BOOK_BINDING_FILE_FOLDER] = {book_draw_file_folder, true, BOOK_MATERIAL_WOVEN},
        [BOOK_BINDING_SKYLINE] = {book_draw_skyline, false, BOOK_MATERIAL_PLAIN},
        [BOOK_BINDING_AIRMAIL] = {book_draw_airmail, false, BOOK_MATERIAL_PLAIN},
        [BOOK_BINDING_CONFETTI] = {book_draw_confetti, false, BOOK_MATERIAL_PLAIN},
    };
    const drawing_plan *plan = &plans[design->binding];
    book_drawing drawing = {.target = target,
                            .design = design,
                            .w = (double)BOOK_DRAWING_WIDTH,
                            .h = (double)BOOK_DRAWING_HEIGHT,
                            .number = book_number(design->info->id, "-muster"),
                            .paths = {NULL}};
    bool ok = true;
    for (int index = 0; index < BOOK_DRAWING_PATHS; index++) {
        drawing.paths[index] = plutovg_path_create();
        ok = ok && drawing.paths[index] != NULL;
    }
    book_paint_grain(target, plan->material, design->pale);
    if (ok) {
        float x = target->w / (float)drawing.w;
        float y = target->h / (float)drawing.h;
        if (!plan->stretched) {
            x = fmaxf(x, y);
            y = x;
        }
        plutovg_canvas_save(target->canvas);
        // Centered, and standing on the foot where the area is taller than the book
        plutovg_canvas_translate(target->canvas, (target->w - x * (float)drawing.w) / 2.0F, target->h - y * (float)drawing.h);
        plutovg_canvas_scale(target->canvas, x, y);
        plan->draw(&drawing);
        plutovg_canvas_restore(target->canvas);
    }
    for (int index = 0; index < BOOK_DRAWING_PATHS; index++) {
        plutovg_path_destroy(drawing.paths[index]);
    }
}
