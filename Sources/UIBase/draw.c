/**
 * @file draw.c
 * @brief Fills, gradients, shadows and frames.
 */
#include <kit/draw.h>
#include <kit/exact.h>
#include <math.h>
#include <string.h>

/** @brief Columns whose colors are computed together. */
#define BLOCK 64
/** @brief Standard deviations after which a blurred edge has ended. */
#define SOFT_REACH 3.0F
/** @brief Fewest slices a round corner is cut into to blur it. */
#define CORNER_SLICES 8
/** @brief Thickest slice in standard deviations of the blur. Thicker ones would show as steps. */
#define THICKEST_SLICE 0.5F

void ui_gradient_add(ui_gradient *gradient, float at, ui_color color) {
    if (gradient->count < UI_MAX_STOPS) {
        gradient->stops[gradient->count].at = gradient->count > 0 ? fmaxf(at, gradient->stops[gradient->count - 1].at) : at;
        gradient->stops[gradient->count].color = color;
        gradient->count++;
    }
}

void ui_gradient_add_stripe(ui_gradient *gradient, float from, float to, ui_color color) {
    const ui_color none = ui_color_faded(color, 0.0F);
    if (to > from) {
        ui_gradient_add(gradient, from - UI_SOFT_EDGE, none);
        ui_gradient_add(gradient, from + UI_SOFT_EDGE, color);
        ui_gradient_add(gradient, to - UI_SOFT_EDGE, color);
        ui_gradient_add(gradient, to + UI_SOFT_EDGE, none);
    }
}

/**
 * @brief The radius the corners of a rectangle really have.
 * @param rect   the rectangle
 * @param radius the radius asked for
 * @return the radius, not below 0 and at most half of the shorter side
 */
static float fitting_radius(ui_rect rect, float radius) { return ui_number_within(radius, fminf(rect.w, rect.h) / 2.0F); }

/**
 * @brief Distance to the edge of a rectangle with round corners.
 * @param rect   the rectangle, of which only the size is read
 * @param round  radius of its corners, from fitting_radius()
 * @param across distance from its middle to the right
 * @param down   distance from its middle downwards
 * @return the distance in points, negative inside
 */
static float edge_distance(ui_rect rect, float round, float across, float down) {
    const float past_side = fabsf(across) - rect.w / 2.0F + round;
    const float past_end = fabsf(down) - rect.h / 2.0F + round;
    const float right = ui_number_most(past_side, 0.0F);
    const float below = ui_number_most(past_end, 0.0F);
    return sqrtf(right * right + below * below) + ui_number_least(ui_number_most(past_side, past_end), 0.0F) - round;
}

/** @brief Neighboring columns of a row. */
typedef struct {
    int first; /**< @brief The first column. */
    int end;   /**< @brief The column after the last one, not below `first`. */
} columns_between;

/**
 * @brief The columns of a row that lie deep within a rectangle with round corners. What only its edge changes is the same in
 * all of them, so nobody has to compute their distance to it.
 * @param rect  the rectangle
 * @param round radius of its corners, from fitting_radius()
 * @param depth how far they are away from the edge at least, in points above 0. One pixel more is left out
 * @param y     middle of the row in points
 * @param scale pixels per point
 * @param cells the columns to choose from
 * @return the columns. A row without such ones has none, at its beginning
 */
static columns_between deep_columns(ui_rect rect, float round, float depth, float y, float scale, ui_cells cells) {
    const float least = depth + 1.0F / scale;
    const float inwards = ui_number_least(y - rect.y, rect.y + rect.h - y);
    // Beside a corner the edge comes closer from the side
    const float aside = inwards < round ? ui_number_most(round, least) : least;
    const int first = ui_cell_from(rect.x + aside, scale);
    const int end = ui_cell_from(rect.x + rect.w - aside, scale);
    const columns_between deep = {first > cells.left ? first : cells.left, end < cells.right ? end : cells.right};
    return inwards < least || deep.end < deep.first ? (columns_between){cells.left, cells.left} : deep;
}

/**
 * @brief Share of a pixel that lies within a rectangle with round corners.
 * @param rect  the rectangle
 * @param round radius of its corners, from fitting_radius()
 * @param x     center of the pixel in points
 * @param y     the same downwards
 * @param scale pixels per point
 * @return 0 to 1
 */
static float share_within(ui_rect rect, float round, float x, float y, float scale) {
    return ui_number_share(0.5F - edge_distance(rect, round, x - rect.x - rect.w / 2.0F, y - rect.y - rect.h / 2.0F) * scale);
}

bool ui_target_open(ui_target *target, float w, float h, float scale, uint8_t *pixels) {
    memset(target, 0, sizeof *target);
    const int columns = ui_pixels_of(w, scale);
    const int rows = ui_pixels_of(h, scale);
    if (columns == 0 || rows == 0 || pixels == NULL) {
        return false;
    }
    target->w = w;
    target->h = h;
    target->scale = scale;
    target->columns = columns;
    target->rows = rows;
    target->open = (ui_cells){.right = columns, .bottom = rows};
    target->pixels = (uint32_t *)(void *)pixels;
    memset(pixels, 0, (size_t)columns * (size_t)rows * UI_PIXEL_BYTES);
    target->surface = plutovg_surface_create_for_data(pixels, columns, rows, columns * (int)UI_PIXEL_BYTES);
    target->canvas = target->surface != NULL ? plutovg_canvas_create(target->surface) : NULL;
    if (target->canvas == NULL) {
        ui_target_close(target);
        return false;
    }
    plutovg_canvas_scale(target->canvas, scale, scale);
    return true;
}

void ui_target_close(ui_target *target) {
    plutovg_canvas_destroy(target->canvas);
    plutovg_surface_destroy(target->surface);
    target->canvas = NULL;
    target->surface = NULL;
}

/** @brief A gradient whose colors are ready for blending. */
typedef struct {
    float at[UI_MAX_STOPS];        /**< @brief Positions of the stops, which ascend. */
    ui_pixel colors[UI_MAX_STOPS]; /**< @brief Their premultiplied colors. */
    int count;                     /**< @brief Number of stops. */
    float period;                  /**< @brief Length after which it repeats, or 0. */
} ready_gradient;

/**
 * @brief Prepares a gradient, so that its colors are premultiplied only once.
 * @param gradient the gradient
 * @return the same for sample(). One without a stop becomes a single clear one
 */
static ready_gradient prepared(const ui_gradient *gradient) {
    ready_gradient ready = {.count = gradient->count > 0 ? gradient->count : 1};
    ready.period = gradient->repeats ? gradient->stops[ready.count - 1].at : 0.0F;
    for (int index = 0; index < gradient->count; index++) {
        ready.at[index] = gradient->stops[index].at;
        ready.colors[index] = ui_pixel_of(gradient->stops[index].color);
    }
    return ready;
}

/**
 * @brief Color of a gradient at a position.
 * @param gradient the gradient
 * @param at       the position in points
 * @return the premultiplied color
 */
static inline ui_pixel sample(const ready_gradient *gradient, float at) {
    if (gradient->period > 0.0F) {
        at -= floorf(at / gradient->period) * gradient->period;
    }
    if (at <= gradient->at[0]) {
        return gradient->colors[0];
    }
    for (int index = 1; index < gradient->count; index++) {
        if (at < gradient->at[index]) {
            return gradient->colors[index - 1] +
                   (gradient->colors[index] - gradient->colors[index - 1]) *
                       ((at - gradient->at[index - 1]) / (gradient->at[index] - gradient->at[index - 1]));
        }
    }
    return gradient->colors[gradient->count - 1];
}

ui_cells ui_cells_of(ui_rect rect, float scale, int columns, int rows) {
    const int left = ui_cell_from(rect.x, scale);
    const int right = ui_cell_from(rect.x + rect.w, scale);
    const int top = ui_cell_from(rect.y, scale);
    const int bottom = ui_cell_from(rect.y + rect.h, scale);
    return (ui_cells){left < 0 ? 0 : left, right > columns ? columns : right, top < 0 ? 0 : top, bottom > rows ? rows : bottom};
}

ui_cells ui_target_cells(const ui_target *target, ui_rect rect) {
    const ui_cells cells = ui_cells_of(rect, target->scale, target->columns, target->rows);
    const ui_cells open = target->open;
    return (ui_cells){cells.left > open.left ? cells.left : open.left, cells.right < open.right ? cells.right : open.right,
                      cells.top, cells.bottom};
}

void ui_target_confine(ui_target *target, float from, float to) {
    target->open = ui_target_cells(target, (ui_rect){from, 0.0F, to - from, target->h});
    plutovg_canvas_save(target->canvas);
    plutovg_canvas_clip_rect(target->canvas, (float)target->open.left / target->scale, 0.0F,
                             (float)(target->open.right - target->open.left) / target->scale, target->h);
}

void ui_target_release(ui_target *target) {
    plutovg_canvas_restore(target->canvas);
    target->open = (ui_cells){.right = target->columns, .bottom = target->rows};
}

ui_rect ui_target_area(const ui_target *target) { return (ui_rect){0.0F, 0.0F, target->w, target->h}; }

ui_rect ui_rect_grown(ui_rect rect, float by) {
    return (ui_rect){rect.x - by, rect.y - by, rect.w + 2.0F * by, rect.h + 2.0F * by};
}

ui_rect ui_rect_moved(ui_rect rect, float across, float down) {
    return (ui_rect){rect.x + across, rect.y + down, rect.w, rect.h};
}

bool ui_rect_contains(ui_rect rect, float x, float y) {
    return x >= rect.x && x < rect.x + rect.w && y >= rect.y && y < rect.y + rect.h;
}

float ui_rect_share(ui_rect rect, float radius, float x, float y, float scale) {
    return share_within(rect, fitting_radius(rect, radius), x, y, scale);
}

void ui_draw_turned(ui_target *target, float x, float y, float degrees) {
    const double angle = ui_exact_radians(degrees);
    const float cosine = (float)ui_exact_cosine(angle);
    const float sine = (float)ui_exact_sine(angle);
    const plutovg_matrix_t matrix = {cosine, sine, -sine, cosine, x - x * cosine + y * sine, y - x * sine - y * cosine};
    plutovg_canvas_transform(target->canvas, &matrix);
}

void ui_draw_path(ui_target *target, ui_color color) {
    plutovg_canvas_set_rgba(target->canvas, color.r, color.g, color.b, color.a);
    plutovg_canvas_fill(target->canvas);
}

void ui_draw_outline(ui_target *target, float width, ui_color color) {
    plutovg_canvas_set_rgba(target->canvas, color.r, color.g, color.b, color.a);
    plutovg_canvas_set_line_width(target->canvas, width);
    plutovg_canvas_stroke(target->canvas);
}

void ui_draw_rect(ui_target *target, ui_rect rect, ui_color color) {
    plutovg_canvas_rect(target->canvas, rect.x, rect.y, rect.w, rect.h);
    ui_draw_path(target, color);
}

void ui_draw_round_rect(ui_target *target, ui_rect rect, float radius, ui_color color) {
    const float round = fitting_radius(rect, radius);
    plutovg_canvas_round_rect(target->canvas, rect.x, rect.y, rect.w, rect.h, round, round);
    ui_draw_path(target, color);
}

/**
 * @brief Makes a gradient from a plain list of stops.
 * @param stops the stops
 * @param count their number, 1 to #UI_MAX_STOPS
 * @return the gradient, which does not repeat
 */
static ui_gradient gradient_of(const ui_stop *stops, int count) {
    ui_gradient gradient = {.count = 0, .repeats = false};
    for (int index = 0; index < count; index++) {
        ui_gradient_add(&gradient, stops[index].at, stops[index].color);
    }
    return gradient;
}

void ui_draw_ramp(ui_target *target, ui_rect rect, float degrees, const ui_stop *stops, int count) {
    const ui_gradient gradient = gradient_of(stops, count);
    ui_draw_gradient(target, rect, degrees, &gradient);
}

float ui_gradient_length(ui_rect rect, float degrees) {
    const double angle = ui_exact_radians(degrees);
    return fabsf(rect.w * (float)ui_exact_sine(angle)) + fabsf(rect.h * (float)ui_exact_cosine(angle));
}

/**
 * @brief Fills pixels with a gradient that runs to the side. Every row is the same, so each column needs its color only once.
 * @param target   the target
 * @param cells    the pixels
 * @param gradient the gradient
 * @param base     position on the gradient at the left edge of the target
 * @param step     how far the gradient goes on per point
 */
static void fill_columns(ui_target *target, ui_cells cells, const ready_gradient *gradient, float base, float step) {
    ui_pixel row[BLOCK];
    for (int left = cells.left; left < cells.right; left += BLOCK) {
        const int count = cells.right - left < BLOCK ? cells.right - left : BLOCK;
        for (int index = 0; index < count; index++) {
            row[index] = sample(gradient, base + ui_cell_center(left + index, target->scale) * step);
        }
        for (int y = cells.top; y < cells.bottom; y++) {
            for (int index = 0; index < count; index++) {
                ui_pixel_blend(ui_target_pixel(target, left + index, y), row[index]);
            }
        }
    }
}

void ui_draw_gradient(ui_target *target, ui_rect rect, float degrees, const ui_gradient *gradient) {
    const ui_cells cells = ui_target_cells(target, rect);
    const bool straight = ui_exact_is_straight(degrees);
    const double angle = ui_exact_radians(degrees);
    const float sine = (float)ui_exact_sine(angle);
    const float cosine = -(float)ui_exact_cosine(angle);
    const float step_x = straight ? roundf(sine) : sine;
    const float step_y = straight ? roundf(cosine) : cosine;
    const float base =
        ui_gradient_length(rect, degrees) / 2.0F - (rect.x + rect.w / 2.0F) * step_x - (rect.y + rect.h / 2.0F) * step_y;
    const ready_gradient ready = prepared(gradient);
    if (straight && fabsf(step_x) > 0.5F) {
        fill_columns(target, cells, &ready, base, step_x);
        return;
    }
    for (int y = cells.top; y < cells.bottom; y++) {
        const float along = base + ui_cell_center(y, target->scale) * step_y;
        const ui_pixel color = sample(&ready, along);
        for (int x = cells.left; x < cells.right && !(straight && color.w < UI_PIXEL_CLEAR); x++) {
            ui_pixel_blend(ui_target_pixel(target, x, y),
                           straight ? color : sample(&ready, along + ui_cell_center(x, target->scale) * step_x));
        }
    }
}

void ui_draw_round_ramp(ui_target *target, ui_rect rect, float radius, const ui_stop *stops, int count) {
    const ui_gradient gradient = gradient_of(stops, count);
    const ready_gradient ready = prepared(&gradient);
    const float round = fitting_radius(rect, radius);
    const ui_cells cells = ui_target_cells(target, ui_rect_grown(rect, 1.0F));
    for (int y = cells.top; y < cells.bottom; y++) {
        const float down = ui_cell_center(y, target->scale);
        const ui_pixel color = sample(&ready, down - rect.y);
        const columns_between deep = deep_columns(rect, round, 1.0F / target->scale, down, target->scale, cells);
        for (int x = cells.left; x < cells.right; x++) {
            const bool whole = x >= deep.first && x < deep.end;
            ui_pixel_blend(ui_target_pixel(target, x, y),
                           whole ? color
                                 : color * share_within(rect, round, ui_cell_center(x, target->scale), down, target->scale));
        }
    }
}

void ui_draw_tiles(ui_target *target, ui_rect rect, const ui_tile *tile, const ui_gradient *gradient) {
    const ui_cells cells = ui_target_cells(target, rect);
    const float reach = gradient->stops[gradient->count - 1].at;
    const ready_gradient ready = prepared(gradient);
    for (int y = cells.top; y < cells.bottom; y++) {
        float down = ui_cell_center(y, target->scale) - rect.y - tile->y;
        down = (down - floorf(down / tile->h) * tile->h - tile->h / 2.0F) * (tile->stretched ? tile->w / tile->h : 1.0F);
        for (int x = cells.left; fabsf(down) < reach && x < cells.right; x++) {
            float across = ui_cell_center(x, target->scale) - rect.x - tile->x;
            across -= floorf(across / tile->w) * tile->w + tile->w / 2.0F;
            const float square = across * across + down * down;
            if (square < reach * reach) {
                ui_pixel_blend(ui_target_pixel(target, x, y), sample(&ready, sqrtf(square)));
            }
        }
    }
}

void ui_draw_round_light(ui_target *target, ui_rect rect, float radius, float x, float y, const ui_stop *stops, int count) {
    const ui_gradient gradient = gradient_of(stops, count);
    const ready_gradient ready = prepared(&gradient);
    const float round = fitting_radius(rect, radius);
    const ui_cells cells = ui_target_cells(target, ui_rect_grown(rect, 1.0F));
    for (int row = cells.top; row < cells.bottom; row++) {
        for (int column = cells.left; column < cells.right; column++) {
            const float px = ui_cell_center(column, target->scale);
            const float py = ui_cell_center(row, target->scale);
            const float across = px - x;
            const float down = py - y;
            ui_pixel_blend(ui_target_pixel(target, column, row), sample(&ready, sqrtf(across * across + down * down)) *
                                                                     share_within(rect, round, px, py, target->scale));
        }
    }
}

/**
 * @brief Share of a blurred edge, from an approximation of the normal distribution.
 * @param distance distance from the edge in standard deviations, negative outside
 * @return 0 far outside to 1 far inside
 */
static float soft(float distance) {
    const float factor = 1.0F / (1.0F + 0.33267F * fabsf(distance));
    const float tail = 0.39894228F * (float)ui_exact_decay((double)(-distance * distance / 2.0F)) * factor *
                       (0.4361836F + factor * (-0.1201676F + factor * 0.937298F));
    return distance > 0.0F ? 1.0F - tail : tail;
}

/**
 * @brief Share of a blurred strip.
 * @param from     distance to its beginning, in standard deviations
 * @param to       distance to its end, not below `from`
 * @return 0 far away from it to 1 in the middle of a wide one
 */
static float soft_strip(float from, float to) { return soft(to) - soft(from); }

/**
 * @brief Share of a blurred rectangle with round corners. Where two edges meet, both take from it.
 * @param rect   the rectangle, of which only the size is read
 * @param round  radius of its corners, from fitting_radius()
 * @param across distance from its middle to the right
 * @param down   distance from its middle downwards
 * @param sigma  standard deviation of the blur in points, above 0
 * @return 0 far outside to 1 far inside
 */
static float soft_share(ui_rect rect, float round, float across, float down, float sigma) {
    const float half = rect.w / 2.0F;
    const float straight = rect.h / 2.0F - round;
    const float right = fabsf(across);
    const float below = fabsf(down);
    const float whole = soft_strip((-half - right) / sigma, (half - right) / sigma);
    if (right < half - round - SOFT_REACH * sigma || below < straight - SOFT_REACH * sigma) {
        return whole * soft_strip((-straight - round - below) / sigma, (straight + round - below) / sigma);
    }
    float share = whole * soft_strip((-straight - below) / sigma, (straight - below) / sigma);
    const int slices = (int)fmaxf((float)CORNER_SLICES, ceilf(round / (THICKEST_SLICE * sigma)));
    const float height = round / (float)slices;
    for (int slice = 0; slice < slices; slice++) {
        const float near = (float)slice * height;
        const float middle = near + height / 2.0F;
        const float wide = half - round + sqrtf(round * round - middle * middle);
        // The slice at the end the pixel lies at, and the one at the other end
        const float rows = soft_strip((straight + near - below) / sigma, (straight + near + height - below) / sigma) +
                           soft_strip((-straight - near - height - below) / sigma, (-straight - near - below) / sigma);
        share += rows * soft_strip((-wide - right) / sigma, (wide - right) / sigma);
    }
    return share;
}

void ui_draw_shadow(ui_target *target, ui_rect rect, float radius, float degrees, float blur, ui_color color) {
    const float sigma = fmaxf(blur / 2.0F, 0.01F);
    const float round = fitting_radius(rect, radius);
    const double angle = ui_exact_radians(degrees);
    const float cosine = (float)ui_exact_cosine(angle);
    const float sine = (float)ui_exact_sine(angle);
    const float middle_x = rect.x + rect.w / 2.0F;
    const float middle_y = rect.y + rect.h / 2.0F;
    const float reach = sqrtf(rect.w * rect.w + rect.h * rect.h) / 2.0F + SOFT_REACH * sigma;
    const ui_cells cells = ui_target_cells(target, (ui_rect){middle_x - reach, middle_y - reach, 2.0F * reach, 2.0F * reach});
    for (int y = cells.top; y < cells.bottom; y++) {
        for (int x = cells.left; x < cells.right; x++) {
            const float px = ui_cell_center(x, target->scale) - middle_x;
            const float py = ui_cell_center(y, target->scale) - middle_y;
            const float across = px * cosine + py * sine;
            const float down = py * cosine - px * sine;
            if (edge_distance(rect, round, across, down) < SOFT_REACH * sigma) {
                const float share = soft_share(rect, round, across, down, sigma);
                ui_pixel_blend(ui_target_pixel(target, x, y), ui_pixel_of(ui_color_faded(color, color.a * share)));
            }
        }
    }
}

void ui_draw_rim(ui_target *target, ui_rect inside, ui_rect beyond, float radius, float blur, ui_color color) {
    const float sigma = blur / 2.0F;
    const float round = fitting_radius(inside, radius);
    const float round_out = fitting_radius(beyond, radius);
    const ui_cells cells = ui_target_cells(target, ui_rect_grown(inside, 1.0F));
    for (int y = cells.top; y < cells.bottom; y++) {
        const float py = ui_cell_center(y, target->scale);
        const columns_between deep = deep_columns(beyond, round_out, SOFT_REACH * sigma + 1.0F, py, target->scale, cells);
        for (int x = cells.left; x < cells.right; x = x + 1 == deep.first ? deep.end : x + 1) {
            const float px = ui_cell_center(x, target->scale);
            const float across = px - beyond.x - beyond.w / 2.0F;
            const float down = py - beyond.y - beyond.h / 2.0F;
            const float far = edge_distance(beyond, round_out, across, down);
            if (far < -SOFT_REACH * sigma - 1.0F) {
                continue;
            }
            const float share_inside = share_within(inside, round, px, py, target->scale);
            const float share_beyond = sigma > 0.0F ? 1.0F - soft_share(beyond, round_out, across, down, sigma)
                                                    : ui_number_share(0.5F + far * target->scale);
            ui_pixel_blend(ui_target_pixel(target, x, y),
                           ui_pixel_of(ui_color_faded(color, color.a * share_inside * share_beyond)));
        }
    }
}

/**
 * @brief Takes away what was painted on one side of the outline of a rectangle with round corners.
 * @param target the target
 * @param rect   the rectangle
 * @param radius radius of its corners as in ui_draw_round_rect()
 * @param cells  the pixels to look at
 * @param within true to clear the rectangle, false to clear what lies around it
 */
static void clear_beside(ui_target *target, ui_rect rect, float radius, ui_cells cells, bool within) {
    const float round = fitting_radius(rect, radius);
    for (int y = cells.top; y < cells.bottom; y++) {
        const float down = ui_cell_center(y, target->scale);
        const columns_between deep = deep_columns(rect, round, 1.0F / target->scale, down, target->scale, cells);
        for (int x = cells.left; x < cells.right; x++) {
            uint32_t *const pixel = ui_target_pixel(target, x, y);
            if (x >= deep.first && x < deep.end) {
                *pixel = within ? 0U : *pixel;
                continue;
            }
            const float share = share_within(rect, round, ui_cell_center(x, target->scale), down, target->scale);
            ui_pixel_store(pixel, ui_pixel_load(pixel) * (within ? 1.0F - share : share));
        }
    }
}

void ui_draw_hole(ui_target *target, ui_rect rect, float radius) {
    clear_beside(target, rect, radius, ui_target_cells(target, ui_rect_grown(rect, 1.0F)), true);
}

void ui_draw_corners(ui_target *target, float radius) {
    const ui_rect area = ui_target_area(target);
    clear_beside(target, area, radius, ui_target_cells(target, area), false);
}

/**
 * @brief Length of the dashes of a line. The gaps are as long.
 * @param length what lies between the two ends
 * @param width  thickness of the line
 * @param dotted true for squares, false for dashes
 * @return the length in points
 */
static float dash_length(float length, float width, bool dotted) {
    return dotted ? width : fminf(3.0F * width, fmaxf(width, length / 3.0F));
}

/**
 * @brief Adds a dotted or dashed line from edge to edge. Both ends are marked, and the dashes between them lie
 * evenly.
 * @param canvas receives the dashes in its current path
 * @param x      left end of the line
 * @param y      upper end of the line
 * @param across true for a horizontal line, false for a vertical one
 * @param length length of the line
 * @param width  its thickness
 * @param dotted true for squares, false for dashes
 */
static void dashes(plutovg_canvas_t *canvas, float x, float y, bool across, float length, float width, bool dotted) {
    const float room = length - 2.0F * width;
    const float dash = dash_length(room, width, dotted);
    if (room <= 0.0F) {
        return;
    }
    const float rest = room - floorf(room / dash) * dash;
    // An odd number of dashes and gaps begins with a gap, an even one with half a dash
    const bool odd = (int)(room / dash) % 2 == 1;
    const float first = width + (odd ? dash + rest / 2.0F : (dash + rest) / 2.0F);
    const float skip = odd ? 0.0F : dash;
    plutovg_canvas_rect(canvas, x, y, width, width);
    plutovg_canvas_rect(canvas, across ? x + length - width : x, across ? y : y + length - width, width, width);
    const float start = first + skip - 2.0F * dash;
    const int count = ui_number_steps((double)start, (double)(width + room), 2.0 * (double)dash);
    for (int index = 0; index < count; index++) {
        const float at = start + 2.0F * dash * (float)index;
        const float from = fmaxf(at, width);
        const float size = fminf(at + dash, width + room) - from;
        if (size > 0.0F) {
            plutovg_canvas_rect(canvas, across ? x + from : x, across ? y : y + from, across ? size : width,
                                across ? width : size);
        }
    }
}

void ui_draw_line(ui_target *target, float x, float y, float length, float width, ui_line_style style, ui_color color) {
    if (style == UI_LINE_DOTTED || style == UI_LINE_DASHED) {
        dashes(target->canvas, x, y, true, length, width, style == UI_LINE_DOTTED);
        ui_draw_path(target, color);
    } else if (style == UI_LINE_DOUBLE && width >= 2.0F) {
        ui_draw_rect(target, (ui_rect){x, y, length, width / 3.0F}, color);
        ui_draw_rect(target, (ui_rect){x, y + width * 2.0F / 3.0F, length, width / 3.0F}, color);
    } else {
        ui_draw_rect(target, (ui_rect){x, y, length, width}, color);
    }
}

/**
 * @brief Draws a dotted or dashed frame with round corners: one line all the way around, its dashes spread evenly.
 * @param target the target
 * @param rect   the outer edge of the frame
 * @param radius radius of the corners, more than half of the thickness
 * @param width  thickness of the line
 * @param dotted true for squares, false for dashes
 * @param color  the color
 */
static void dashes_around(ui_target *target, ui_rect rect, float radius, float width, bool dotted, ui_color color) {
    const float in = width / 2.0F;
    const float bend = radius - in;
    const float way = 2.0F * (rect.w + rect.h - 4.0F * radius) + 2.0F * (float)UI_PI * bend;
    const float dash = dotted ? width : 3.0F * width;
    const float pairs = fmaxf(2.0F, floorf(way / (2.0F * dash)));
    const float pattern[] = {dash, way / pairs - dash};
    plutovg_canvas_round_rect(target->canvas, rect.x + in, rect.y + in, rect.w - width, rect.h - width, bend, bend);
    plutovg_canvas_set_dash(target->canvas, 0.0F, pattern, UI_COUNT(pattern));
    ui_draw_outline(target, width, color);
    plutovg_canvas_set_dash(target->canvas, 0.0F, NULL, 0);
}

/**
 * @brief Moves a color towards white or black, as browsers shade the sides of a ridge.
 * @param color the color
 * @param by    how far, from -1 for black to 1 for white
 * @return the new color, and a dark gray for black
 */
static ui_color shaded(ui_color color, float by) {
    const float most = fmaxf(color.r, fmaxf(color.g, color.b));
    if (most <= 0.0F) {
        return (ui_color){0.33F, 0.33F, 0.33F, color.a};
    }
    const float factor = ui_number_share(most + by) / most;
    return (ui_color){color.r * factor, color.g * factor, color.b * factor, color.a};
}

/**
 * @brief Draws a raised frame: light from above on an outer and an inner half.
 * @param target the target
 * @param rect   the outer edge of the frame
 * @param width  thickness of both halves together
 * @param color  the color between light and shadow
 */
static void ridge(ui_target *target, ui_rect rect, float width, ui_color color) {
    const float half = width / 2.0F;
    const float step = 0.33F;
    // A color too dark for a darker side gets two lighter ones instead
    const bool black = color.r * color.r + color.g * color.g + color.b * color.b < 0.047F;
    const ui_color shade = shaded(color, black ? step : -step);
    const ui_color shine = shaded(black ? shade : color, step);
    for (int index = 0; index < 2; index++) {
        const ui_rect half_rect = ui_rect_grown(rect, -half * (float)index);
        plutovg_canvas_t *canvas = target->canvas;
        for (int far = 0; far < 2; far++) {
            const float x = far == 1 ? half_rect.x + half_rect.w : half_rect.x;
            const float y = far == 1 ? half_rect.y + half_rect.h : half_rect.y;
            const float inwards = far == 1 ? -half : half;
            // The upper or the lower side, cut slantwise at both ends
            plutovg_canvas_move_to(canvas, half_rect.x, y);
            plutovg_canvas_line_to(canvas, half_rect.x + half_rect.w, y);
            plutovg_canvas_line_to(canvas, half_rect.x + half_rect.w - half, y + inwards);
            plutovg_canvas_line_to(canvas, half_rect.x + half, y + inwards);
            plutovg_canvas_close_path(canvas);
            ui_draw_path(target, index == far ? shine : shade);
            // The left or the right side, neither lit nor shaded
            plutovg_canvas_move_to(canvas, x, half_rect.y);
            plutovg_canvas_line_to(canvas, x + inwards, half_rect.y + half);
            plutovg_canvas_line_to(canvas, x + inwards, half_rect.y + half_rect.h - half);
            plutovg_canvas_line_to(canvas, x, half_rect.y + half_rect.h);
            plutovg_canvas_close_path(canvas);
            ui_draw_path(target, black ? shade : color);
        }
    }
}

/**
 * @brief Adds the ring between a rectangle and the same one made smaller on all sides.
 * @param canvas receives the ring in its current path
 * @param rect   the rectangle
 * @param radius radius of its corners
 * @param width  thickness of the ring
 */
static void ring(plutovg_canvas_t *canvas, ui_rect rect, float radius, float width) {
    const float inner = fmaxf(0.0F, radius - width);
    plutovg_canvas_round_rect(canvas, rect.x, rect.y, rect.w, rect.h, radius, radius);
    plutovg_canvas_round_rect(canvas, rect.x + width, rect.y + width, rect.w - 2.0F * width, rect.h - 2.0F * width, inner, inner);
}

void ui_draw_frame(ui_target *target, ui_rect rect, float radius, float width, ui_line_style style, ui_color color) {
    if (rect.w <= 2.0F * width || rect.h <= 2.0F * width) {
        return;
    }
    plutovg_canvas_t *canvas = target->canvas;
    const float round = fitting_radius(rect, radius);
    const bool dotted = style == UI_LINE_DOTTED;
    if (style == UI_LINE_RIDGE) {
        ridge(target, rect, width, color);
        return;
    }
    if ((dotted || style == UI_LINE_DASHED) && round > width / 2.0F) {
        dashes_around(target, rect, round, width, dotted, color);
        return;
    }
    if (dotted || style == UI_LINE_DASHED) {
        dashes(canvas, rect.x, rect.y, true, rect.w, width, dotted);
        dashes(canvas, rect.x, rect.y + rect.h - width, true, rect.w, width, dotted);
        dashes(canvas, rect.x, rect.y, false, rect.h, width, dotted);
        dashes(canvas, rect.x + rect.w - width, rect.y, false, rect.h, width, dotted);
        ui_draw_path(target, color);
        return;
    }
    plutovg_canvas_set_fill_rule(canvas, PLUTOVG_FILL_RULE_EVEN_ODD);
    if (style == UI_LINE_DOUBLE && width >= 2.0F) {
        const float third = width / 3.0F;
        ring(canvas, rect, round, third);
        ring(canvas, ui_rect_grown(rect, -2.0F * third), fmaxf(0.0F, round - 2.0F * third), third);
    } else {
        ring(canvas, rect, round, width);
    }
    ui_draw_path(target, color);
    plutovg_canvas_set_fill_rule(canvas, PLUTOVG_FILL_RULE_NON_ZERO);
}
