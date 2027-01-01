/**
 * @file draw.h
 * @brief The picture that is being painted, and fills, gradients, shadows and lines on it.
 *
 * Everything works in points. Gradients, shadows and lines look as CSS defines them.
 */
#ifndef KIT_DRAW_H
#define KIT_DRAW_H

#include <kit/color.h>
#include <kit/number.h>
#include <kit/pixel.h>
#include <plutovg.h>
#include <stdbool.h>
#include <ui/geometry.h>

/** @brief The most color stops of one gradient. */
#define UI_MAX_STOPS 12

/** @brief How far a soft edge between two colors of a gradient reaches to either side, in points. Slanted ones look jagged
 * without. */
#define UI_SOFT_EDGE 0.2F

/** @brief The farthest column or row a position is given, far beyond every picture and small enough to subtract two of them. */
#define UI_FARTHEST_CELL 1.0e6F

/** @brief A color at a position on a gradient. */
typedef struct {
    float at;       /**< @brief Position in points. */
    ui_color color; /**< @brief Color at this position. */
} ui_stop;

/** @brief A gradient. Empty by default, ui_gradient_add() fills it. */
typedef struct {
    ui_stop stops[UI_MAX_STOPS]; /**< @brief The stops, whose positions ascend. */
    int count;                   /**< @brief Number of stops, 0 to #UI_MAX_STOPS. At least 1 when it is drawn. */
    bool repeats;                /**< @brief True when it starts again after the last stop, false when the last color goes on. */
} ui_gradient;

/** @brief A block of pixels: all whose centers lie in a rectangle. The ends are not part of it. */
typedef struct {
    int left;   /**< @brief First column. */
    int right;  /**< @brief Column behind the last one. */
    int top;    /**< @brief First row. */
    int bottom; /**< @brief Row behind the last one. */
} ui_cells;

/** @brief The picture that is being painted. ui_target_open() fills it. */
typedef struct {
    plutovg_surface_t *surface; /**< @brief The pixels as PlutoVG sees them. */
    plutovg_canvas_t *canvas;   /**< @brief Draws paths, in points. */
    uint32_t *pixels;           /**< @brief The pixels themselves, premultiplied BGRA. They belong to the caller. */
    int columns;                /**< @brief Width in pixels. */
    int rows;                   /**< @brief Height in pixels. */
    float w;                    /**< @brief Width in points. */
    float h;                    /**< @brief Height in points. */
    float scale;                /**< @brief Pixels per point. */
    ui_cells open;              /**< @brief The pixels that may change, all of them unless ui_target_confine() says otherwise. */
} ui_target;

/** @brief Style of a line, with the meaning CSS gives these names. */
typedef enum {
    UI_LINE_SOLID,  /**< @brief One line without a gap. The default. */
    UI_LINE_DOUBLE, /**< @brief Two lines with a gap of the same width, or a solid one below 2 points. */
    UI_LINE_DOTTED, /**< @brief Squares as long as the line is thick. */
    UI_LINE_DASHED, /**< @brief Dashes up to three times as long as the line is thick. */
    UI_LINE_RIDGE   /**< @brief Raised, with light from above. Only frames have it, other lines are solid. */
} ui_line_style;

/** @brief One tile of a repeating pattern of dots, each in the middle of its tile. */
typedef struct {
    float x;        /**< @brief Distance of the first tile from the left edge of the filled rectangle. */
    float y;        /**< @brief Distance of the first tile from its upper edge. */
    float w;        /**< @brief Width of a tile, above 0. */
    float h;        /**< @brief Height of a tile, above 0. */
    bool stretched; /**< @brief True for a dot with the proportions of the tile, false for a round one. */
} ui_tile;

/**
 * @brief Appends a stop. A full gradient stays as it is.
 * @param gradient the gradient
 * @param at       position in points. One before the last stop moves up to it
 * @param color    color at this position
 */
void ui_gradient_add(ui_gradient *gradient, float at, ui_color color);

/**
 * @brief Appends a stripe of one color with slightly soft edges, so that slanted stripes do not look jagged.
 * @param gradient the gradient
 * @param from     start in points
 * @param to       end in points. Without a length nothing is appended
 * @param color    color of the stripe
 */
void ui_gradient_add_stripe(ui_gradient *gradient, float from, float to, ui_color color);

/**
 * @brief Length of the line a gradient runs along, for stops given as a share of it.
 * @param rect    the filled rectangle
 * @param degrees angle as in ui_draw_gradient()
 * @return the length in points
 */
float ui_gradient_length(ui_rect rect, float degrees);

/**
 * @brief Opens a target on memory of the caller and clears it.
 * @param target receives the target, which ui_target_close() releases
 * @param w      width in points, 1 to #UI_LONGEST
 * @param h      height in points, 1 to #UI_LONGEST
 * @param scale  pixels per point, #UI_COARSEST to #UI_FINEST
 * @param pixels room for ui_pixels_of() the width by ui_pixels_of() the height, #UI_PIXEL_BYTES each
 * @return false when `pixels` is NULL, a size is out of range or memory runs out. The pixels are only cleared for a valid size
 */
bool ui_target_open(ui_target *target, float w, float h, float scale, uint8_t *pixels);

/**
 * @brief Releases a target. The pixels stay.
 * @param target the target
 */
void ui_target_close(ui_target *target);

/**
 * @brief The whole area of a target.
 * @param target the target
 * @return the rectangle from 0, 0
 */
ui_rect ui_target_area(const ui_target *target);

/**
 * @brief The pixels of a target in a rectangle.
 * @param target the target
 * @param rect   the rectangle, which may stick out of the target
 * @return the pixels of the target in it that may change
 */
ui_cells ui_target_cells(const ui_target *target, ui_rect rect);

/**
 * @brief Lets every drawing function change only some columns, until ui_target_release(). Two neighbors meet without a seam,
 * because each column belongs to one of them.
 * @param target the target, which is not confined yet
 * @param from   where the columns begin, in points
 * @param to     where they end
 */
void ui_target_confine(ui_target *target, float from, float to);

/**
 * @brief Ends ui_target_confine().
 * @param target the target
 */
void ui_target_release(ui_target *target);

/**
 * @brief Address of a pixel.
 * @param target the target
 * @param column column of the pixel, within the target
 * @param row    row of the pixel, within the target
 * @return the address
 */
static inline uint32_t *ui_target_pixel(const ui_target *target, int column, int row) {
    return &target->pixels[(size_t)row * (size_t)target->columns + (size_t)column];
}

/**
 * @brief The first pixel whose center lies at or behind a position.
 * @param position the position in points
 * @param scale    pixels per point
 * @return column or row of the pixel, not beyond #UI_FARTHEST_CELL in either direction
 */
static inline int ui_cell_from(float position, float scale) {
    return (int)fmaxf(-UI_FARTHEST_CELL, fminf(ceilf(position * scale - 0.5F), UI_FARTHEST_CELL));
}

/**
 * @brief Where the center of a pixel lies.
 * @param cell  column or row of the pixel
 * @param scale pixels per point
 * @return the position in points
 */
static inline float ui_cell_center(int cell, float scale) { return ((float)cell + 0.5F) / scale; }

/**
 * @brief The pixels in a rectangle of a grid.
 * @param rect    the rectangle in points
 * @param scale   pixels per point
 * @param columns width of the grid in pixels
 * @param rows    height of the grid in pixels
 * @return the pixels of the grid whose centers lie in the rectangle
 */
ui_cells ui_cells_of(ui_rect rect, float scale, int columns, int rows);

/**
 * @brief The same rectangle, larger on all sides.
 * @param rect the rectangle
 * @param by   distance in points. A negative one makes it smaller
 * @return the new rectangle
 */
ui_rect ui_rect_grown(ui_rect rect, float by);

/**
 * @brief The same rectangle at another place.
 * @param rect   the rectangle
 * @param across how far to the right, in points
 * @param down   how far downwards
 * @return the moved one
 */
ui_rect ui_rect_moved(ui_rect rect, float across, float down);

/**
 * @brief Whether a point lies in a rectangle. The right and the lower edge belong to what is next to it.
 * @param rect the rectangle
 * @param x    the point
 * @param y    the same downwards
 * @return true when it does
 */
bool ui_rect_contains(ui_rect rect, float x, float y);

/**
 * @brief How much of a pixel lies within a rectangle with round corners, for whatever is painted pixel by pixel.
 * @param rect   the rectangle
 * @param radius radius of its corners as in ui_draw_round_rect()
 * @param x      center of the pixel in points
 * @param y      the same downwards
 * @param scale  pixels per point
 * @return 0 to 1
 */
float ui_rect_share(ui_rect rect, float radius, float x, float y, float scale);

/**
 * @brief Turns every path drawn from now on, until the canvas is restored.
 * @param target  the target
 * @param x       the point it turns around
 * @param y       the same downwards
 * @param degrees angle in degrees, clockwise
 */
void ui_draw_turned(ui_target *target, float x, float y, float degrees);

/**
 * @brief Fills the current path of the canvas and ends it.
 * @param target the target
 * @param color  the color
 */
void ui_draw_path(ui_target *target, ui_color color);

/**
 * @brief Strokes the current path of the canvas and ends it.
 * @param target the target
 * @param width  thickness of the line in points
 * @param color  the color
 */
void ui_draw_outline(ui_target *target, float width, ui_color color);

/**
 * @brief Fills a rectangle.
 * @param target the target
 * @param rect   the rectangle
 * @param color  the color
 */
void ui_draw_rect(ui_target *target, ui_rect rect, ui_color color);

/**
 * @brief Fills a rectangle with round corners.
 * @param target the target
 * @param rect   the rectangle
 * @param radius radius of the corners. Half of the shorter side at most, which makes a capsule or a circle
 * @param color  the color
 */
void ui_draw_round_rect(ui_target *target, ui_rect rect, float radius, ui_color color);

/**
 * @brief Fills a rectangle with a linear gradient.
 * @param target   the target
 * @param rect     the rectangle
 * @param degrees  direction, 0 upwards, 90 to the right and 180 downwards
 * @param gradient the gradient, with at least one stop
 */
void ui_draw_gradient(ui_target *target, ui_rect rect, float degrees, const ui_gradient *gradient);

/**
 * @brief The same from a plain list of stops.
 * @param target  the target
 * @param rect    the rectangle
 * @param degrees direction as in ui_draw_gradient()
 * @param stops   the stops
 * @param count   number of stops, 1 to #UI_MAX_STOPS
 */
void ui_draw_ramp(ui_target *target, ui_rect rect, float degrees, const ui_stop *stops, int count);

/**
 * @brief Fills a rectangle with round corners with a gradient from its top to its bottom.
 * @param target the target
 * @param rect   the rectangle
 * @param radius radius of its corners as in ui_draw_round_rect()
 * @param stops  the stops, in points from the upper edge
 * @param count  number of stops, 1 to #UI_MAX_STOPS
 */
void ui_draw_round_ramp(ui_target *target, ui_rect rect, float radius, const ui_stop *stops, int count);

/**
 * @brief Repeats a radial gradient over a rectangle. A tile as large as the rectangle gives a single one.
 * @param target   the target
 * @param rect     the rectangle
 * @param tile     size and place of a tile
 * @param gradient the gradient from the middle of a dot outwards. Nothing is painted beyond its last stop
 */
void ui_draw_tiles(ui_target *target, ui_rect rect, const ui_tile *tile, const ui_gradient *gradient);

/**
 * @brief Fills a rectangle with round corners with a radial gradient around any point.
 * @param target the target
 * @param rect   the rectangle
 * @param radius radius of its corners as in ui_draw_round_rect()
 * @param x      middle of the gradient, which may lie outside of the rectangle
 * @param y      the same downwards
 * @param stops  the stops, in points from its middle outwards
 * @param count  number of stops, 1 to #UI_MAX_STOPS
 */
void ui_draw_round_light(ui_target *target, ui_rect rect, float radius, float x, float y, const ui_stop *stops, int count);

/**
 * @brief Outer shadow of a rectangle with round corners. It also covers what lies below the rectangle.
 * @param target  the target
 * @param rect    the rectangle, already moved to the place of its shadow
 * @param radius  radius of its corners as in ui_draw_round_rect()
 * @param degrees turn around the middle of the rectangle, clockwise
 * @param blur    blur of the edge in points, twice the standard deviation
 * @param color   color of the shadow
 */
void ui_draw_shadow(ui_target *target, ui_rect rect, float radius, float degrees, float blur, ui_color color);

/**
 * @brief Inner shadow, or light on an inner edge: fills what lies inside of one rectangle and outside of another one.
 * @param target the target
 * @param inside the rectangle that receives the shadow
 * @param beyond the same rectangle, moved or resized by where the shadow comes from
 * @param radius radius of the corners of both as in ui_draw_round_rect()
 * @param blur   blur of the edge of `beyond` in points, twice the standard deviation, or 0 for a sharp one
 * @param color  color of the shadow
 */
void ui_draw_rim(ui_target *target, ui_rect inside, ui_rect beyond, float radius, float blur, ui_color color);

/**
 * @brief Takes everything out of a rectangle with round corners, so that the picture is clear there.
 * @param target the target
 * @param rect   the rectangle
 * @param radius radius of its corners as in ui_draw_round_rect()
 */
void ui_draw_hole(ui_target *target, ui_rect rect, float radius);

/**
 * @brief Rounds the corners of everything painted so far, for a picture that was painted pixel by pixel.
 * @param target the target, whose whole area gets the corners
 * @param radius their radius as in ui_draw_round_rect()
 */
void ui_draw_corners(ui_target *target, float radius);

/**
 * @brief Draws a horizontal line.
 * @param target the target
 * @param x      its left end
 * @param y      its upper edge
 * @param length its length in points
 * @param width  its thickness in points
 * @param style  its style
 * @param color  its color
 */
void ui_draw_line(ui_target *target, float x, float y, float length, float width, ui_line_style style, ui_color color);

/**
 * @brief Draws the outlines of a rectangle, inside of it.
 * @param target the target
 * @param rect   the rectangle. One too small for its lines stays without them
 * @param radius radius of the corners as in ui_draw_round_rect(). A ridge has none
 * @param width  thickness of the lines in points
 * @param style  their style
 * @param color  their color
 */
void ui_draw_frame(ui_target *target, ui_rect rect, float radius, float width, ui_line_style style, ui_color color);

#endif
