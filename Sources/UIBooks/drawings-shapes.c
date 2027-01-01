/**
 * @file drawings-shapes.c
 * @brief The drawn bindings 32 to 42: sport, plants, paper, landscapes.
 */
#include "drawing.h"
#include <kit/exact.h>
#include <math.h>

void book_draw_playing_field(book_drawing *drawing) {
    const int count = book_random_int(drawing, 8, 12);
    const double h = drawing->h / count;
    for (int index = 0; index < count; index += 2) {
        book_path_box(drawing->paths[0], -60.0, index * h, drawing->w + 60.0, h);
    }
    book_print_area(drawing, 0, 0.08, drawing->design->ink);
    const double opacity = book_random(drawing, 0.34, 0.5);
    plutovg_path_t *path = drawing->paths[0];
    const double y = drawing->h * book_random(drawing, 0.6, 0.72);
    const double radius = book_random(drawing, 17.0, 24.0);
    book_path_segment(path, 6.0, 0.0, 6.0, drawing->h);
    book_path_segment(path, 54.0, 0.0, 54.0, drawing->h);
    book_path_segment(path, 6.0, y, 54.0, y);
    book_path_circle(path, 30.0, y, radius);
    book_path_segment(path, 6.0, 12.0, 54.0, 12.0);
    book_print_line(drawing, 0, opacity, 1.6, drawing->design->ink);
    book_path_circle(path, 30.0, y, 2.4);
    book_print_area(drawing, 0, opacity, drawing->design->ink);
}

void book_draw_racing_stripes(book_drawing *drawing) {
    const double width = book_random(drawing, 7.0, 13.0);
    const double gap = book_random(drawing, 3.0, 5.0);
    for (int index = 0; index < 2; index++) {
        const double y = index == 0 ? 14.0 : drawing->h - 78.0 - 2.0 * width - gap;
        book_path_box(drawing->paths[0], 0.0, y, drawing->w, width);
        book_path_box(drawing->paths[0], 0.0, y + width + gap, drawing->w, width);
        book_path_segment(drawing->paths[1], 0.0, y - 3.5, drawing->w, y - 3.5);
        book_path_segment(drawing->paths[1], 0.0, y + 2.0 * width + gap + 3.5, drawing->w, y + 2.0 * width + gap + 3.5);
    }
    book_print_area(drawing, 0, 0.62, drawing->design->ink);
    book_print_line(drawing, 1, 0.62, 1.2, drawing->design->ink);
}

/** @brief Measures of the vines of one book. */
typedef struct {
    double leaf;  /**< @brief Length of a leaf. */
    double gap;   /**< @brief Distance between two leaves. */
    double swing; /**< @brief How far the vine swings to the side. */
    double wave;  /**< @brief How fast it swings, as an angle per point. */
    double belly; /**< @brief How round a leaf is. */
} vine_measures;

/**
 * @brief Draws one vine growing upwards in the middle.
 * @param drawing the area
 * @param vine    its measures
 */
static void climb(book_drawing *drawing, const vine_measures *vine) {
    const double middle = drawing->w / 2.0;
    for (int index = 0; index <= 60; index++) {
        const double y = index * drawing->h / 60.0;
        book_path_point(drawing->paths[0], index, middle + vine->swing * ui_exact_sine(y * vine->wave + 2.0), y);
    }
    book_print_line(drawing, 0, 0.24, 1.4, drawing->design->ink);
    for (int index = 0; index < ui_number_steps(8.0, drawing->h + 20.0, vine->gap); index++) {
        const double y = 8.0 + index * vine->gap;
        const double leaf_x = (index % 2 == 1 ? 1.0 : -1.0) * vine->leaf * 0.78;
        const double leaf_y = -vine->leaf * 0.62;
        const double x = middle + vine->swing * ui_exact_sine(y * vine->wave + 2.0);
        const double belly_x = -leaf_y * vine->belly;
        const double belly_y = leaf_x * vine->belly;
        book_path_move(drawing->paths[0], x, y);
        book_path_bend(drawing->paths[0], leaf_x * 0.4 + belly_x, leaf_y * 0.4 + belly_y, leaf_x, leaf_y);
        book_path_bend(drawing->paths[0], -leaf_x * 0.6 - belly_x, -leaf_y * 0.6 - belly_y, -leaf_x, -leaf_y);
        plutovg_path_close(drawing->paths[0]);
        book_path_segment(drawing->paths[1], x, y, x + leaf_x * 0.8, y + leaf_y * 0.8);
    }
    book_print_area(drawing, 0, 0.14, drawing->design->ink);
    book_print_line(drawing, 1, 0.16, 0.9, drawing->design->ink);
}

void book_draw_vines(book_drawing *drawing) {
    vine_measures vine;
    vine.leaf = book_random(drawing, 20.0, 27.0);
    vine.gap = vine.leaf * book_random(drawing, 0.55, 0.8);
    vine.swing = book_random(drawing, 3.0, 7.0);
    vine.wave = book_random(drawing, 0.012, 0.02);
    vine.belly = book_random(drawing, 0.2, 0.34);
    climb(drawing, &vine);
}

/**
 * @brief Adds one layer of the thread that holds the pages.
 * @param drawing the area, whose first path receives it
 * @param count   number of rows
 * @param doubled true for further threads above and below each row
 * @param shift   how far the layer is moved, for the shadow of the thread
 */
static void thread(book_drawing *drawing, int count, bool doubled, double shift) {
    plutovg_path_t *path = drawing->paths[0];
    for (int index = 0; index < count; index++) {
        const double y = drawing->h * (0.05 + 0.9 * index / (count - 1)) + shift;
        book_path_segment(path, shift, y, drawing->w + shift, y);
        for (int side = -1; doubled && side < 2; side += 2) {
            book_path_segment(path, shift, y + side * 9.0, drawing->w + shift, y + side * 9.0);
        }
    }
}

void book_draw_thread_sewn(book_drawing *drawing) {
    const int count = book_random_int(drawing, 4, 7);
    const bool doubled = book_random_int(drawing, 0, 1) == 1;
    // A value nothing uses any more. Without it the fibers of every book would move.
    (void)book_random(drawing, 0.0, 1.0);
    const double thickness = 2.2;
    thread(drawing, count, doubled, 1.2);
    book_print_line(drawing, 0, 0.3, thickness + 1.6, ui_color_dark(255));
    thread(drawing, count, doubled, 0.0);
    book_print_line(drawing, 0, 0.95, thickness, drawing->design->ink);
    for (int index = 0; index < 24; index++) {
        const double px = book_random(drawing, 0.0, drawing->w);
        const double py = book_random(drawing, 0.0, drawing->h);
        const double length = book_random(drawing, 8.0, 26.0);
        const double angle = book_random(drawing, 0.0, 6.0);
        const double cx = length * ui_exact_cosine(angle) * 0.5 + book_random(drawing, -5.0, 5.0);
        const double cy = length * ui_exact_sine(angle) * 0.5 + book_random(drawing, -5.0, 5.0);
        book_path_move(drawing->paths[0], px, py);
        book_path_bend(drawing->paths[0], cx, cy, length * ui_exact_cosine(angle), length * ui_exact_sine(angle));
    }
    book_print_line(drawing, 0, 0.13, 0.9, drawing->design->ink);
}

void book_draw_mountains(book_drawing *drawing) {
    const int count = book_random_int(drawing, 4, 6);
    const double sun = book_random(drawing, 18.0, 42.0);
    const double high = drawing->h * book_random(drawing, 0.47, 0.52);
    book_path_circle(drawing->paths[0], sun, high, book_random(drawing, 9.0, 13.0));
    book_print_area(drawing, 0, 0.16, drawing->design->ink);
    for (int range = 0; range < count; range++) {
        const double foot = drawing->h * (0.56 + 0.26 * range / count);
        const double height = 20.0 * (1.0 - range * 0.1);
        const double shift_0 = book_random(drawing, 0.0, 6.0);
        const double shift_1 = book_random(drawing, 0.0, 6.0);
        const double shift_2 = book_random(drawing, 0.0, 6.0);
        const double stretch = 4.0;
        for (int point = 0; point <= 50; point++) {
            const double x = point * drawing->w / 50.0;
            const double wave = 0.6 * ui_exact_sine(x * 0.011 * stretch + shift_0) +
                                0.45 * fabs(ui_exact_sine(x * 0.021 * stretch + shift_1)) +
                                0.14 * ui_exact_sine(x * 0.07 * stretch + shift_2);
            book_path_point(drawing->paths[0], point, x, foot - height * wave);
        }
        book_path_line(drawing->paths[0], drawing->w, drawing->h);
        book_path_line(drawing->paths[0], 0.0, drawing->h);
        plutovg_path_close(drawing->paths[0]);
        book_print_area(drawing, 0, 0.085, drawing->design->ink);
    }
}

void book_draw_file_folder(book_drawing *drawing) {
    const double string = drawing->h * 0.62;
    book_path_box(drawing->paths[0], 0.0, 8.0, drawing->w, book_random_int(drawing, 14, 20));
    book_print_area(drawing, 0, 1.0, ui_color_rgb(drawing->design->label, 1.0F));
    book_path_segment(drawing->paths[0], 0.0, 8.0, drawing->w, 8.0);
    book_path_segment(drawing->paths[0], 0.0, 34.0, drawing->w, 34.0);
    book_print_line(drawing, 0, 0.3, 1.0, ui_color_dark(255));
    book_path_segment(drawing->paths[0], 0.0, string + 60.0, drawing->w, string + 60.0);
    book_path_segment(drawing->paths[0], 0.0, string + 64.0, drawing->w, string + 64.0);
    book_print_line(drawing, 0, 0.9, 1.8, drawing->design->ink);
    for (int index = 0; index < 60; index++) {
        const double x = book_random(drawing, 0.0, drawing->w);
        const double y = book_random(drawing, 0.0, drawing->h);
        book_path_circle(drawing->paths[0], x, y, book_random(drawing, 0.4, 1.0));
    }
    book_print_area(drawing, 0, 0.22, drawing->design->ink);
}

/** @brief Measure all parts of a house are multiples of. */
#define HOUSE_UNIT 6.0

/**
 * @brief Adds the windows of a house to the second path. About a third of them stay dark.
 * @param drawing the area
 * @param x       left edge of the house
 * @param y       its upper edge
 * @param width   its width
 */
static void windows(book_drawing *drawing, double x, double y, double width) {
    const double left = x + HOUSE_UNIT * 0.7;
    const double top = y + HOUSE_UNIT;
    const int rows = ui_number_steps(top, drawing->h - HOUSE_UNIT, HOUSE_UNIT * 1.7);
    const int columns = ui_number_steps(left, x + width - HOUSE_UNIT * 0.9, HOUSE_UNIT * 1.3);
    for (int row = 0; row < rows; row++) {
        for (int column = 0; column < columns; column++) {
            if (book_random(drawing, 0.0, 1.0) > 0.35) {
                book_path_box(drawing->paths[1], left + column * (HOUSE_UNIT * 1.3), top + row * (HOUSE_UNIT * 1.7),
                              HOUSE_UNIT * 0.6, HOUSE_UNIT * 0.8);
            }
        }
    }
}

/**
 * @brief Adds a house to the first path, some of them with a hut or a mast on the roof.
 * @param drawing the area
 * @param x       left edge of the house
 * @param front   true for a house of the front row, which is lower and has windows
 * @return the width of the house
 */
static double house(book_drawing *drawing, double x, bool front) {
    const double width = book_random(drawing, 20.0, 34.0);
    const double share = book_random(drawing, 0.22, 0.46);
    const double h = drawing->h * share * (front ? 0.72 : 1.0) + 62.0;
    const double y = drawing->h - h;
    book_path_box(drawing->paths[0], x, y, width, h);
    if (book_random(drawing, 0.0, 1.0) > 0.5) {
        book_path_box(drawing->paths[0], x + width * 0.3, y - HOUSE_UNIT, width * 0.4, HOUSE_UNIT);
    }
    if (book_random(drawing, 0.0, 1.0) > 0.75) {
        book_path_box(drawing->paths[0], x + width / 2.0 - 1.0, y - HOUSE_UNIT * 3.0, 2.0, HOUSE_UNIT * 3.0);
    }
    if (front) {
        windows(drawing, x, y, width);
    }
    return width;
}

void book_draw_skyline(book_drawing *drawing) {
    for (int row = 0; row < 2; row++) {
        double x = -6.0;
        while (x < drawing->w) {
            x += house(drawing, x, row == 1);
            if (book_random(drawing, 0.0, 1.0) > 0.7) {
                x += book_random(drawing, 2.0, 8.0);
            }
        }
        book_print_area(drawing, 0, row == 0 ? 0.09 : 0.13, drawing->design->ink);
        book_print_area(drawing, 1, 0.2, drawing->design->ink);
    }
}

void book_draw_airmail(book_drawing *drawing) {
    const double height = book_random(drawing, 10.0, 14.0);
    const double width = book_random(drawing, 9.0, 13.0);
    for (int index = 0; index < ui_number_steps(-height, drawing->w + height, width * 1.5); index++) {
        const double x = -height + index * (width * 1.5);
        for (int end = 0; end < 2; end++) {
            plutovg_path_t *path = drawing->paths[index % 2 == 1 ? 0 : 1];
            const double foot = end == 0 ? height : drawing->h - 62.0;
            book_path_move(path, x, foot);
            book_path_line(path, x + height * 0.8, foot - height);
            book_path_line(path, x + height * 0.8 + width, foot - height);
            book_path_line(path, x + width, foot);
            plutovg_path_close(path);
        }
    }
    book_print_area(drawing, 0, 0.85, drawing->design->ink);
    book_print_area(drawing, 1, 0.36, drawing->design->ink);
}

void book_draw_confetti(book_drawing *drawing) {
    const int count = book_random_int(drawing, 26, 40);
    const double scale = 0.62;
    for (int index = 0; index < count; index++) {
        const double x = book_random(drawing, 0.0, drawing->w);
        const double y = book_random(drawing, 0.0, drawing->h);
        const double size = book_random(drawing, 3.0, 7.0) * scale;
        const double angle = book_random(drawing, 0.0, 6.3);
        const double cosine = ui_exact_cosine(angle);
        const double sine = ui_exact_sine(angle);
        const int kind = book_random_int(drawing, 0, 3);
        plutovg_path_t *path = drawing->paths[book_random_int(drawing, 0, 2)];
        if (kind == 0) {
            book_path_circle(path, x, y, size * 0.8);
        } else if (kind == 1) {
            book_path_move(path, x, y);
            book_path_line(path, x + cosine * size * 3.0, y + sine * size * 3.0);
            book_path_line(path, x + cosine * size * 3.0 - sine * size, y + sine * size * 3.0 + cosine * size);
            book_path_line(path, x - sine * size, y + cosine * size);
            plutovg_path_close(path);
        } else if (kind == 2) {
            for (int corner = 0; corner < 3; corner++) {
                book_path_point(path, corner, x + size * 1.4 * ui_exact_cosine(angle + 2.1 * corner),
                                y + size * 1.4 * ui_exact_sine(angle + 2.1 * corner));
            }
            plutovg_path_close(path);
        } else {
            book_path_move(drawing->paths[3], x, y);
            book_path_bend(drawing->paths[3], size * 1.5, -size * 2.0, size * 3.0, 0.0);
            book_path_bend(drawing->paths[3], size * 1.5, size * 2.0, size * 3.0, 0.0);
        }
    }
    book_print_area(drawing, 0, 0.16, drawing->design->ink);
    book_print_area(drawing, 1, 0.28, drawing->design->ink);
    book_print_area(drawing, 2, 0.42, drawing->design->ink);
    book_print_line(drawing, 3, 0.36, 2.0 * scale, drawing->design->ink);
}
