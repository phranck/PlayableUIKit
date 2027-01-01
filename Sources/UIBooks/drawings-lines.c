/**
 * @file drawings-lines.c
 * @brief The drawn bindings 21 to 31: film, music, plans, maps, print.
 */
#include "drawing.h"
#include <kit/exact.h>
#include <math.h>

void book_draw_film_strip(book_drawing *drawing) {
    const double edge = 11.0;
    const double hole = book_random(drawing, 4.0, 6.0);
    const double step = hole * book_random(drawing, 1.7, 2.1);
    for (int side = 0; side < 2; side++) {
        const double x = side == 0 ? 0.0 : drawing->w - edge;
        book_path_box(drawing->paths[0], x, 0.0, edge, drawing->h);
        for (int index = 0; index < ui_number_steps(step * 0.3, drawing->h, step); index++) {
            const double y = step * 0.3 + index * step;
            book_path_box(drawing->paths[1], x + edge * 0.26, y, edge * 0.48, hole);
        }
    }
    book_print_area(drawing, 0, 0.55, ui_color_dark(255));
    book_print_area(drawing, 1, 0.8, drawing->design->ink);
}

void book_draw_staves(book_drawing *drawing) {
    const double gap = book_random(drawing, 6.0, 8.0);
    // Two values nothing uses any more. Without them the notes of every book would move.
    (void)book_random(drawing, 0.0, 1.0);
    (void)book_random(drawing, 0.0, 1.0);
    for (int index = -2; index < 3; index++) {
        book_path_segment(drawing->paths[0], 30.0 + index * gap, 0.0, 30.0 + index * gap, drawing->h);
    }
    book_print_line(drawing, 0, 0.2, 1.0, drawing->design->ink);
    double y = book_random(drawing, 10.0, 30.0);
    while (y < drawing->h) {
        const double x = 30.0 + book_random_int(drawing, -4, 4) * gap / 2.0;
        book_path_circle(drawing->paths[1], x, y, gap * 0.46);
        book_path_segment(drawing->paths[2], x, y + gap * 0.42, x + gap * 3.0, y + gap * 0.42);
        y += book_random(drawing, 26.0, 54.0);
    }
    book_print_area(drawing, 1, 0.2, drawing->design->ink);
    book_print_line(drawing, 2, 0.2, 1.2, drawing->design->ink);
}

void book_draw_blueprint(book_drawing *drawing) {
    const double step = book_random(drawing, 7.0, 10.0);
    const double start = book_random(drawing, 0.0, step);
    const int coarse = book_random_int(drawing, 4, 6);
    for (int pass = 0; pass < 2; pass++) {
        const double gap = pass == 0 ? step : step * coarse;
        for (int index = 0; index < ui_number_steps(start, drawing->w, gap); index++) {
            const double x = start + index * gap;
            book_path_segment(drawing->paths[0], x, 0.0, x, drawing->h);
        }
        for (int index = 0; index < ui_number_steps(start, drawing->h, gap); index++) {
            const double y = start + index * gap;
            book_path_segment(drawing->paths[0], 0.0, y, drawing->w, y);
        }
        book_print_line(drawing, 0, pass == 0 ? 0.1 : 0.24, 0.8, drawing->design->ink);
    }
    const double x = 30.0;
    const double y = drawing->h * 0.74;
    const double radius = book_random(drawing, 14.0, 20.0);
    book_path_circle(drawing->paths[0], x, y, radius);
    book_path_circle(drawing->paths[0], x, y, radius * 0.62);
    book_path_segment(drawing->paths[0], x - radius * 1.25, y, x + radius * 1.25, y);
    book_path_segment(drawing->paths[0], x, y - radius * 1.25, x, y + radius * 1.25);
    book_print_line(drawing, 0, 0.36, 1.0, drawing->design->ink);
    book_path_circle(drawing->paths[0], x, y, radius * 0.82);
    plutovg_canvas_set_dash(drawing->target->canvas, 0.0F, (const float[]){6.0F, 4.0F}, 2);
    book_print_line(drawing, 0, 0.3, 1.0, drawing->design->ink);
    plutovg_canvas_set_dash(drawing->target->canvas, 0.0F, NULL, 0);
}

void book_draw_contours(book_drawing *drawing) {
    const double x = book_random(drawing, 5.0, 55.0);
    const double y = drawing->h * book_random(drawing, 0.3, 0.7);
    const double step = book_random(drawing, 8.0, 11.0);
    const double swing_0 = book_random(drawing, 0.1, 0.24);
    const double swing_1 = book_random(drawing, 0.08, 0.18);
    const double swing_2 = book_random(drawing, 0.03, 0.09);
    const double shift_0 = book_random(drawing, 0.0, 6.0);
    const double shift_1 = book_random(drawing, 0.0, 6.0);
    const double shift_2 = book_random(drawing, 0.0, 6.0);
    for (int ring = 1; ring <= 26; ring++) {
        plutovg_path_t *path = drawing->paths[ring % 4 == 0 ? 1 : 0];
        for (int point = 0; point <= 60; point++) {
            const double angle = point * UI_PI / 30.0;
            const double radius = ring * step *
                                  (1.0 + swing_0 * ui_exact_sine(angle + shift_0 + ring * 0.05) +
                                   swing_1 * ui_exact_sine(2.0 * angle + shift_1 + ring * 0.08) +
                                   swing_2 * ui_exact_sine(3.0 * angle + shift_2 - ring * 0.1));
            book_path_point(path, point, x + radius * ui_exact_cosine(angle), y + radius * ui_exact_sine(angle) * 1.5);
        }
    }
    book_print_line(drawing, 0, 0.17, 1.0, drawing->design->ink);
    book_print_line(drawing, 1, 0.32, 1.4, drawing->design->ink);
}

void book_draw_star_chart(book_drawing *drawing) {
    const double x = drawing->w * book_random(drawing, 0.2, 0.8);
    const double y = drawing->h * book_random(drawing, 0.2, 0.6);
    const double gap = book_random(drawing, 30.0, 44.0);
    for (int index = 1; index < 9; index++) {
        book_path_circle(drawing->paths[0], x, y, index * gap);
    }
    for (int index = 0; index < 12; index++) {
        const double cosine = ui_exact_cosine(index * UI_PI / 6.0);
        const double sine = ui_exact_sine(index * UI_PI / 6.0);
        book_path_segment(drawing->paths[0], x + gap * cosine, y + gap * sine, x + 800.0 * cosine, y + 800.0 * sine);
    }
    book_print_line(drawing, 0, 0.13, 0.8, drawing->design->ink);
    for (int index = 0; index < 46; index++) {
        const bool bright = book_random(drawing, 0.0, 1.0) > 0.86;
        const double px = book_random(drawing, 0.0, drawing->w);
        const double py = book_random(drawing, 0.0, drawing->h);
        book_path_circle(drawing->paths[bright ? 1 : 0], px, py,
                         bright ? book_random(drawing, 1.6, 2.6) : book_random(drawing, 0.5, 1.2));
    }
    book_print_area(drawing, 0, 0.5, drawing->design->ink);
    book_print_area(drawing, 1, 0.6, drawing->design->ink);
    const int count = book_random_int(drawing, 5, 7);
    for (int index = 0; index < count; index++) {
        const double px = book_random(drawing, 12.0, 48.0);
        const double py = drawing->h * 0.36 + index * (drawing->h * 0.42 / count) + book_random(drawing, -8.0, 8.0);
        book_path_point(drawing->paths[0], index, px, py);
        book_path_circle(drawing->paths[1], px, py, 2.2);
    }
    book_print_line(drawing, 0, 0.36, 1.0, drawing->design->ink);
    book_print_area(drawing, 1, 0.7, drawing->design->ink);
}

void book_draw_newspaper(book_drawing *drawing) {
    const double gap = book_random(drawing, 5.0, 6.0);
    const double left = 8.0;
    for (int index = 0; index < ui_number_steps(44.0, drawing->h - 20.0, gap); index++) {
        const double y = 44.0 + index * gap;
        if (book_random(drawing, 0.0, 1.0) > 0.07) {
            const double length = book_random(drawing, 0.0, 1.0) > 0.88 ? book_random(drawing, 0.3, 0.8) : 1.0;
            book_path_segment(drawing->paths[0], left, y, left + (drawing->w - 2.0 * left) * length, y);
        }
    }
    book_print_line(drawing, 0, 0.11, 1.6, drawing->design->ink);
    book_path_segment(drawing->paths[0], 0.0, 18.0, drawing->w, 18.0);
    book_print_line(drawing, 0, 0.75, book_random_int(drawing, 3, 6), drawing->design->ink);
    book_path_segment(drawing->paths[0], 0.0, 25.0, drawing->w, 25.0);
    book_path_segment(drawing->paths[0], 0.0, 29.0, drawing->w, 29.0);
    book_print_line(drawing, 0, 0.7, 1.0, drawing->design->ink);
}

void book_draw_circuit(book_drawing *drawing) {
    const double gap = book_random(drawing, 7.0, 9.0);
    for (int index = 0; index < ui_number_steps(5.0, drawing->w, gap); index++) {
        const double x = 5.0 + index * gap;
        const bool up = book_random(drawing, 0.0, 1.0) > 0.35;
        const double foot = up ? drawing->h : 0.0;
        const double way = up ? -1.0 : 1.0;
        const double length = book_random(drawing, 0.12, 0.44) * drawing->h;
        const double aside = book_random_int(drawing, -2, 2) * gap;
        const double y = foot + way * length;
        const double end = y + way * fabs(aside) + way * book_random(drawing, 10.0, 90.0);
        if (book_random(drawing, 0.0, 1.0) < 0.16) {
            continue;
        }
        book_path_segment(drawing->paths[0], x, foot, x, y);
        book_path_line(drawing->paths[0], x + aside, y + way * fabs(aside));
        book_path_line(drawing->paths[0], x + aside, end);
        book_path_circle(drawing->paths[1], x + aside, end + way * gap * 0.26, gap * 0.26);
        if (book_random(drawing, 0.0, 1.0) > 0.7) {
            book_path_circle(drawing->paths[2], x + aside, end + way * gap * 0.26, gap * 0.26);
        }
    }
    book_print_line(drawing, 0, 0.24, 1.5, drawing->design->ink);
    book_print_line(drawing, 1, 0.42, 1.5, drawing->design->ink);
    book_print_area(drawing, 2, 0.5, drawing->design->ink);
}

void book_draw_art_deco(book_drawing *drawing) {
    const int count = book_random_int(drawing, 2, 4);
    const double gap = 4.0;
    for (int index = 0; index < count + 2; index++) {
        const double up = 10.0 + index * gap * 1.6;
        const double down = 410.0 - index * gap * 1.6;
        book_path_segment(drawing->paths[0], 0.0, up, 30.0, up + 14.0);
        book_path_line(drawing->paths[0], 60.0, up);
        book_path_segment(drawing->paths[0], 0.0, down, 30.0, down - 14.0);
        book_path_line(drawing->paths[0], 60.0, down);
    }
    book_print_line(drawing, 0, 0.62, 1.3, drawing->design->ink);
    for (int index = 0; index < count; index++) {
        book_path_segment(drawing->paths[0], 4.0 + index * 4.0, 0.0, 4.0 + index * 4.0, drawing->h);
        book_path_segment(drawing->paths[0], 56.0 - index * 4.0, 0.0, 56.0 - index * 4.0, drawing->h);
    }
    book_print_line(drawing, 0, 0.24, 1.0, drawing->design->ink);
}
