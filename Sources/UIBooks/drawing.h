/**
 * @file drawing.h
 * @brief The area on which the drawn bindings, those from 21 on, are laid out, whatever the size of the spine.
 *
 * Every drawing takes its random values in a fixed order. That order must never change, or books would look different.
 */
#ifndef BOOK_DRAWING_H
#define BOOK_DRAWING_H

#include "bindings.h"

/** @brief Number of paths one drawing collects at the same time. */
#define BOOK_DRAWING_PATHS 4

/** @brief The area of a drawing, #BOOK_DRAWING_WIDTH by #BOOK_DRAWING_HEIGHT. book_paint_drawing() fills it. */
typedef struct {
    ui_target *target;                         /**< @brief The spine it is painted on. */
    const book_design *design;                 /**< @brief The book it belongs to. */
    double w;                                  /**< @brief Its width. */
    double h;                                  /**< @brief Its height. */
    uint32_t number;                           /**< @brief The random number before the next one. */
    plutovg_path_t *paths[BOOK_DRAWING_PATHS]; /**< @brief Areas or lines waiting to be printed. */
} book_drawing;

/**
 * @brief Next random value of a drawing.
 * @param drawing the drawing, which moves on to the next one
 * @param low     the smallest value
 * @param high    the limit that is not reached
 * @return a value from `low` on and below `high`, in 10000 steps
 */
double book_random(book_drawing *drawing, double low, double high);

/**
 * @brief Next random whole number of a drawing.
 * @param drawing the drawing, which moves on to the next one
 * @param low     the smallest number
 * @param high    the largest number
 * @return a number from `low` to `high`
 */
int book_random_int(book_drawing *drawing, int low, int high);

/**
 * @brief Starts a line.
 * @param path the path
 * @param x    where it starts
 * @param y    the same downwards
 */
static inline void book_path_move(plutovg_path_t *path, double x, double y) { plutovg_path_move_to(path, (float)x, (float)y); }

/**
 * @brief Continues a line.
 * @param path the path
 * @param x    where it leads
 * @param y    the same downwards
 */
static inline void book_path_line(plutovg_path_t *path, double x, double y) { plutovg_path_line_to(path, (float)x, (float)y); }

/**
 * @brief Continues a line whose points are computed in a loop, or starts it.
 * @param path  the path
 * @param index number of the point, 0 for the first one
 * @param x     its place
 * @param y     the same downwards
 */
static inline void book_path_point(plutovg_path_t *path, int index, double x, double y) {
    (index == 0 ? book_path_move : book_path_line)(path, x, y);
}

/**
 * @brief Adds a line between two points.
 * @param path the path
 * @param x    where it starts
 * @param y    the same downwards
 * @param to_x where it ends
 * @param to_y the same downwards
 */
static inline void book_path_segment(plutovg_path_t *path, double x, double y, double to_x, double to_y) {
    book_path_move(path, x, y);
    book_path_line(path, to_x, to_y);
}

/**
 * @brief Adds a rectangle.
 * @param path the path
 * @param x    its left edge
 * @param y    its upper edge
 * @param w    its width
 * @param h    its height
 */
static inline void book_path_box(plutovg_path_t *path, double x, double y, double w, double h) {
    plutovg_path_add_rect(path, (float)x, (float)y, (float)w, (float)h);
}

/**
 * @brief Adds a circle.
 * @param path   the path
 * @param x      its middle
 * @param y      the same downwards
 * @param radius its radius
 */
static inline void book_path_circle(plutovg_path_t *path, double x, double y, double radius) {
    plutovg_path_add_circle(path, (float)x, (float)y, (float)radius);
}

/**
 * @brief Continues with a curve. Its points count from the current point.
 * @param path      the path
 * @param control_x the point that pulls the curve
 * @param control_y the same downwards
 * @param x         where it leads
 * @param y         the same downwards
 */
static inline void book_path_bend(plutovg_path_t *path, double control_x, double control_y, double x, double y) {
    float from_x = 0.0F;
    float from_y = 0.0F;
    plutovg_path_get_current_point(path, &from_x, &from_y);
    plutovg_path_quad_to(path, from_x + (float)control_x, from_y + (float)control_y, from_x + (float)x, from_y + (float)y);
}

/**
 * @brief Prints a path as an area and empties it.
 * @param drawing the drawing
 * @param path    number of the path, below #BOOK_DRAWING_PATHS
 * @param opacity 0 to 1
 * @param color   the color, whose own opacity is not read
 */
void book_print_area(book_drawing *drawing, int path, double opacity, ui_color color);

/**
 * @brief Prints a path as a line and empties it.
 * @param drawing the drawing
 * @param path    number of the path, below #BOOK_DRAWING_PATHS
 * @param opacity 0 to 1
 * @param width   thickness of the line
 * @param color   the color, whose own opacity is not read
 */
void book_print_line(book_drawing *drawing, int path, double opacity, double width, ui_color color);

/**
 * @brief Film with its perforation.
 * @param drawing the area
 */
void book_draw_film_strip(book_drawing *drawing);

/**
 * @brief Staves with notes.
 * @param drawing the area
 */
void book_draw_staves(book_drawing *drawing);

/**
 * @brief Graph paper with a construction.
 * @param drawing the area
 */
void book_draw_blueprint(book_drawing *drawing);

/**
 * @brief Contour lines around a summit.
 * @param drawing the area
 */
void book_draw_contours(book_drawing *drawing);

/**
 * @brief A chart of stars with one constellation.
 * @param drawing the area
 */
void book_draw_star_chart(book_drawing *drawing);

/**
 * @brief A column of a newspaper, too small to read.
 * @param drawing the area
 */
void book_draw_newspaper(book_drawing *drawing);

/**
 * @brief Conductors of a circuit board.
 * @param drawing the area
 */
void book_draw_circuit(book_drawing *drawing);

/**
 * @brief Stepped frames and a fan of the twenties.
 * @param drawing the area
 */
void book_draw_art_deco(book_drawing *drawing);

/**
 * @brief A playing field seen from above.
 * @param drawing the area
 */
void book_draw_playing_field(book_drawing *drawing);

/**
 * @brief Two racing stripes.
 * @param drawing the area
 */
void book_draw_racing_stripes(book_drawing *drawing);

/**
 * @brief A vine with leaves.
 * @param drawing the area
 */
void book_draw_vines(book_drawing *drawing);

/**
 * @brief Bare thread sewing over fibrous paper.
 * @param drawing the area
 */
void book_draw_thread_sewn(book_drawing *drawing);

/**
 * @brief Ranges of mountains, one behind the other.
 * @param drawing the area
 */
void book_draw_mountains(book_drawing *drawing);

/**
 * @brief A folder for files, closed with a string.
 * @param drawing the area
 */
void book_draw_file_folder(book_drawing *drawing);

/**
 * @brief Two rows of houses, the front one with lit windows.
 * @param drawing the area
 */
void book_draw_skyline(book_drawing *drawing);

/**
 * @brief An airmail envelope.
 * @param drawing the area
 */
void book_draw_airmail(book_drawing *drawing);

/**
 * @brief Confetti: discs, bars, triangles and squiggles.
 * @param drawing the area
 */
void book_draw_confetti(book_drawing *drawing);

#endif
