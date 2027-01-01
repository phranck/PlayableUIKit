/**
 * @file picture.c
 * @brief Covers and textures: reducing, placing, repeating.
 */
#include <kit/picture.h>
#include <math.h>
#include <stdlib.h>

/** @brief Enough halvings for the largest accepted image. */
#define MAX_LEVELS 16
/** @brief Most source pixels one target pixel can gather along one axis. */
#define MAX_SHARES 16

struct ui_picture {
    plutovg_surface_t *level[MAX_LEVELS]; /**< @brief The image, then half of it, a quarter and so on. */
    int levels;                           /**< @brief Number of these images, at least 1. */
};

/**
 * @brief Address of a pixel.
 * @param surface the image
 * @param x       its column, within the image
 * @param y       its row, within the image
 * @return the address of its four bytes
 */
static uint8_t *at(const plutovg_surface_t *surface, int x, int y) {
    return &plutovg_surface_get_data(
        surface)[(size_t)y * (size_t)plutovg_surface_get_stride(surface) + (size_t)x * UI_PIXEL_BYTES];
}

/** @brief An image ready for reading many pixels. */
typedef struct {
    const uint8_t *px; /**< @brief The first pixel. */
    int w;             /**< @brief Width in pixels. */
    int h;             /**< @brief Height in pixels. */
    size_t row;        /**< @brief Bytes from one row to the next. */
} pixel_view;

/**
 * @brief Looks at an image.
 * @param surface the image, which has to stay open
 * @return the view
 */
static pixel_view view_of(const plutovg_surface_t *surface) {
    return (pixel_view){plutovg_surface_get_data(surface), plutovg_surface_get_width(surface),
                        plutovg_surface_get_height(surface), (size_t)plutovg_surface_get_stride(surface)};
}

/**
 * @brief Reduces an image to half its width and height.
 * @param surface the image, at least 2 by 2 pixels
 * @return the new image, or NULL when memory runs out
 */
static plutovg_surface_t *halved(const plutovg_surface_t *surface) {
    const int w = plutovg_surface_get_width(surface) / 2;
    const int h = plutovg_surface_get_height(surface) / 2;
    plutovg_surface_t *out = plutovg_surface_create(w, h);
    for (int y = 0; out != NULL && y < h; y++) {
        const uint8_t *upper = at(surface, 0, 2 * y);
        const uint8_t *lower = at(surface, 0, 2 * y + 1);
        uint8_t *to = at(out, 0, y);
        for (size_t byte = 0U; byte < (size_t)w * UI_PIXEL_BYTES; byte++) {
            // Two pixels become one, so the pixel begins twice as far to the right
            const size_t left = byte + byte / UI_PIXEL_BYTES * UI_PIXEL_BYTES;
            const size_t right = left + UI_PIXEL_BYTES;
            to[byte] = (uint8_t)((upper[left] + upper[right] + lower[left] + lower[right] + 2) / 4);
        }
    }
    return out;
}

/**
 * @brief Whether an image may have a size.
 * @param w width in pixels
 * @param h height in pixels
 * @return true when both are at least 1 and at most #UI_PICTURE_LONGEST, false for NaN
 */
static bool is_size(float w, float h) {
    return w >= 1.0F && w <= (float)UI_PICTURE_LONGEST && h >= 1.0F && h <= (float)UI_PICTURE_LONGEST;
}

/**
 * @brief Takes over an image and makes its reduced copies.
 * @param surface the image, or NULL. It is released even when this fails
 * @return the picture, or NULL when memory runs out, there is no image or a side is longer than #UI_PICTURE_LONGEST
 */
static ui_picture *with_copies(plutovg_surface_t *surface) {
    const bool fits =
        surface != NULL && is_size((float)plutovg_surface_get_width(surface), (float)plutovg_surface_get_height(surface));
    ui_picture *picture = fits ? calloc(1U, sizeof *picture) : NULL;
    if (picture == NULL) {
        plutovg_surface_destroy(surface);
        return NULL;
    }
    while (surface != NULL) {
        picture->level[picture->levels++] = surface;
        const bool small = plutovg_surface_get_width(surface) < 2 || plutovg_surface_get_height(surface) < 2;
        surface = small || picture->levels == MAX_LEVELS ? NULL : halved(surface);
    }
    return picture;
}

ui_picture *ui_picture_decode(const uint8_t *data, size_t size) {
    return data != NULL && size > 0U && size <= (size_t)INT32_MAX
               ? with_copies(plutovg_surface_load_from_image_data(data, (int)size))
               : NULL;
}

/**
 * @brief Copies premultiplied pixels. An alpha below its colors is raised to them, because nothing could blend such a
 * pixel.
 * @param to    receives the pixels
 * @param from  the pixels
 * @param count number of pixels
 */
static void copy_pixels(uint8_t *to, const uint8_t *from, size_t count) {
    for (size_t byte = 0U; byte < count * UI_PIXEL_BYTES; byte += UI_PIXEL_BYTES) {
        uint8_t alpha = from[byte + 3U];
        for (size_t channel = 0U; channel < 3U; channel++) {
            to[byte + channel] = from[byte + channel];
            alpha = from[byte + channel] > alpha ? from[byte + channel] : alpha;
        }
        to[byte + 3U] = alpha;
    }
}

ui_picture *ui_picture_copy(const uint8_t *pixels, int width, int height) {
    if (pixels == NULL || !is_size((float)width, (float)height)) {
        return NULL;
    }
    plutovg_surface_t *surface = plutovg_surface_create(width, height);
    const size_t row = (size_t)width;
    for (int y = 0; surface != NULL && y < height; y++) {
        copy_pixels(at(surface, 0, y), &pixels[(size_t)y * row * UI_PIXEL_BYTES], row);
    }
    return with_copies(surface);
}

void ui_picture_close(ui_picture *picture) {
    for (int level = 0; picture != NULL && level < picture->levels; level++) {
        plutovg_surface_destroy(picture->level[level]);
    }
    free(picture);
}

float ui_picture_ratio(const ui_picture *picture) {
    return picture != NULL
               ? (float)plutovg_surface_get_height(picture->level[0]) / (float)plutovg_surface_get_width(picture->level[0])
               : 1.0F;
}

/**
 * @brief Shares the source pixels have in one target pixel along one axis.
 * @param source number of source pixels on the axis
 * @param start  where the first target pixel begins, in source pixels
 * @param ratio  source pixels per target pixel
 * @param to     the target pixel
 * @param out    receives up to #MAX_SHARES shares, whose sum is 1
 * @param first  receives the source pixel of the first share
 * @return the number of shares
 */
static int shares(int source, float start, float ratio, int to, float *out, int *first) {
    const float reach = fmaxf(ratio, 1.0F);
    const float center = start + ((float)to + 0.5F) * ratio - 0.5F;
    const int from = (int)fmaxf(0.0F, ceilf(center - reach));
    float sum = 0.0F;
    int count = 0;
    *first = from < source ? from : source - 1;
    for (int index = *first; index < source && (float)index <= center + reach && count < MAX_SHARES; index++) {
        out[count] = fmaxf(0.0F, 1.0F - fabsf((float)index - center) / reach);
        sum += out[count];
        count++;
    }
    for (int index = 0; index < count; index++) {
        out[index] = sum > 0.0F ? out[index] / sum : 1.0F / (float)count;
    }
    return count;
}

/**
 * @brief Reduces or enlarges a picture by averaging areas. What sticks out of the proportions is cut on both sides
 * alike.
 * @param picture the picture, or NULL
 * @param w       width in pixels it covers as a whole
 * @param h       height in pixels it covers as a whole
 * @param area    the part of it that is computed
 * @return an image as large as the part, or NULL when there is nothing to compute or memory runs out
 */
static plutovg_surface_t *scaled(const ui_picture *picture, int w, int h, ui_pixel_area area) {
    if (picture == NULL || w < 1 || h < 1 || area.w < 1 || area.h < 1) {
        return NULL;
    }
    const plutovg_surface_t *surface = picture->level[0];
    float ratio = 0.0F;
    for (int level = 0; level < picture->levels; level++) {
        surface = picture->level[level];
        ratio =
            fminf((float)plutovg_surface_get_width(surface) / (float)w, (float)plutovg_surface_get_height(surface) / (float)h);
        if (ratio < 4.0F) {
            break;
        }
    }
    const int surface_w = plutovg_surface_get_width(surface);
    const int surface_h = plutovg_surface_get_height(surface);
    const float left = ((float)surface_w - ratio * (float)w) / 2.0F;
    const float top = ((float)surface_h - ratio * (float)h) / 2.0F;
    // Only the rows the part needs are reduced to its width
    const int first_row = (int)fmaxf(0.0F, floorf(top + (float)area.y * ratio - ratio - 2.0F));
    const int last_row = (int)fminf((float)surface_h, ceilf(top + (float)(area.y + area.h) * ratio + ratio + 2.0F));
    const size_t row = (size_t)area.w;
    ui_pixel *mid = last_row > first_row ? malloc(row * (size_t)(last_row - first_row) * sizeof *mid) : NULL;
    plutovg_surface_t *out = plutovg_surface_create(area.w, area.h);
    if (mid == NULL || out == NULL) {
        free(mid);
        plutovg_surface_destroy(out);
        return NULL;
    }
    const pixel_view from = view_of(surface);
    float part[MAX_SHARES];
    int first = 0;
    for (int x = 0; x < area.w; x++) {
        const int count = shares(surface_w, left, ratio, area.x + x, part, &first);
        for (int y = first_row; y < last_row; y++) {
            const uint8_t *px = &from.px[(size_t)y * from.row + (size_t)first * UI_PIXEL_BYTES];
            ui_pixel sum = 0.0F;
            for (int level = 0; level < count; level++) {
                sum += part[level] * ui_pixel_load(&px[(size_t)level * UI_PIXEL_BYTES]);
            }
            mid[(size_t)(y - first_row) * row + (size_t)x] = sum;
        }
    }
    for (int y = 0; y < area.h; y++) {
        const int count = shares(surface_h, top, ratio, area.y + y, part, &first);
        const ui_pixel *lines = &mid[(size_t)(first - first_row) * row];
        uint8_t *to = at(out, 0, y);
        for (size_t x = 0U; x < row; x++) {
            ui_pixel sum = 0.0F;
            for (int level = 0; level < count; level++) {
                sum += part[level] * lines[(size_t)level * row + x];
            }
            ui_pixel_store(&to[x * UI_PIXEL_BYTES], sum);
        }
    }
    free(mid);
    return out;
}

/**
 * @brief A mixture of two pixels.
 * @param one   the pixel at 0
 * @param other the pixel at 1
 * @param share how much of the other one, 0 to 1. More than 1 leads beyond it
 * @return the mixture
 */
static inline ui_pixel mixture(ui_pixel one, ui_pixel other, float share) { return one + (other - one) * share; }

/**
 * @brief Blend of the four pixels around a position. Outside of the image its edge continues.
 * @param view    the image
 * @param x       the position in pixels
 * @param y       the same downwards
 * @param opacity 0 to 1
 * @return the premultiplied color
 */
static inline ui_pixel between(const pixel_view *view, float x, float y, float opacity) {
    const float px = ui_number_within(x - 0.5F, (float)(view->w - 1));
    const float py = ui_number_within(y - 0.5F, (float)(view->h - 1));
    const int column = (int)px;
    const int row = (int)py;
    const size_t left = (size_t)column * UI_PIXEL_BYTES;
    const size_t right = column + 1 < view->w ? left + UI_PIXEL_BYTES : left;
    const uint8_t *upper = &view->px[(size_t)row * view->row];
    const uint8_t *lower = row + 1 < view->h ? &upper[view->row] : upper;
    const float across = px - (float)column;
    const ui_pixel up = mixture(ui_pixel_load(&upper[left]), ui_pixel_load(&upper[right]), across);
    const ui_pixel down = mixture(ui_pixel_load(&lower[left]), ui_pixel_load(&lower[right]), across);
    return mixture(up, down, py - (float)row) * opacity;
}

void ui_picture_fill(ui_target *target, const ui_picture *picture, ui_rect rect, float opacity) {
    const float wide = ceilf(rect.w * target->scale);
    const float high = ceilf(rect.h * target->scale);
    const int w = is_size(wide, high) ? (int)wide : 0;
    const int h = is_size(wide, high) ? (int)high : 0;
    plutovg_surface_t *fit = scaled(picture, w, h, (ui_pixel_area){0, 0, w, h});
    plutovg_surface_t *layer = plutovg_surface_create(target->columns, target->rows);
    plutovg_matrix_t matrix;
    plutovg_matrix_t back;
    plutovg_canvas_get_matrix(target->canvas, &matrix);
    if (fit != NULL && layer != NULL && plutovg_matrix_invert(&matrix, &back)) {
        // PlutoVG picks single pixels when an image is turned, so the turned image is computed here
        const plutovg_rect_t box = {rect.x, rect.y, rect.w, rect.h};
        plutovg_rect_t out;
        plutovg_matrix_map_rect(&matrix, &box, &out);
        const ui_cells cells =
            ui_cells_of(ui_rect_grown((ui_rect){out.x, out.y, out.w, out.h}, 1.0F), 1.0F, target->columns, target->rows);
        const pixel_view from = view_of(fit);
        for (int y = cells.top; y < cells.bottom; y++) {
            uint32_t *to = (uint32_t *)(void *)at(layer, 0, y);
            for (int x = cells.left; x < cells.right; x++) {
                float across = 0.0F;
                float down = 0.0F;
                plutovg_matrix_map(&back, (float)x + 0.5F, (float)y + 0.5F, &across, &down);
                ui_pixel_store(
                    &to[x], between(&from, (across - rect.x) / rect.w * (float)w, (down - rect.y) / rect.h * (float)h, opacity));
            }
        }
        plutovg_canvas_set_texture(target->canvas, layer, PLUTOVG_TEXTURE_TYPE_PLAIN, 1.0F, &back);
        plutovg_canvas_fill(target->canvas);
        plutovg_canvas_set_rgb(target->canvas, 0.0F, 0.0F, 0.0F);
    } else {
        plutovg_canvas_new_path(target->canvas);
    }
    plutovg_surface_destroy(layer);
    plutovg_surface_destroy(fit);
}

/**
 * @brief How much of an image is seen at the middle of a pixel.
 * @param fade  where it comes into sight
 * @param pixel column or row of the pixel
 * @param scale pixels per point
 * @return 0 to 1
 */
static inline float share_at(ui_fade fade, int pixel, float scale) {
    return ui_number_share((ui_cell_center(pixel, scale) - fade.clear) / (fade.full - fade.clear));
}

/**
 * @brief The same where an image runs out at both ends.
 * @param run   where it comes into sight and leaves it
 * @param pixel column or row of the pixel
 * @param scale pixels per point
 * @return 0 to 1
 */
static inline float share_of(ui_run run, int pixel, float scale) {
    return fminf(share_at(run.begin, pixel, scale), share_at(run.end, pixel, scale));
}

void ui_picture_place(ui_target *target, const ui_picture *picture, ui_rect rect, float opacity, float clear, float full) {
    // Far to the left of the image, so every column is complete
    const ui_fade seen = {rect.x - 2.0F, rect.x - 1.0F};
    const ui_fade down = {clear, full};
    ui_picture_blend(target, picture, rect, opacity, (ui_run){seen, seen}, (ui_run){down, down});
}

void ui_picture_blend(ui_target *target, const ui_picture *picture, ui_rect rect, float opacity, ui_run across, ui_run down) {
    const int left = ui_cell_from(rect.x, target->scale);
    const int top = ui_cell_from(rect.y, target->scale);
    const ui_cells cells = ui_target_cells(target, rect);
    plutovg_surface_t *fit =
        scaled(picture, ui_cell_from(rect.x + rect.w, target->scale) - left, ui_cell_from(rect.y + rect.h, target->scale) - top,
               (ui_pixel_area){cells.left - left, cells.top - top, cells.right - cells.left, cells.bottom - cells.top});
    for (int y = cells.top; fit != NULL && y < cells.bottom; y++) {
        const float strength = opacity * share_of(down, y, target->scale);
        for (int x = cells.left; strength > 0.0F && x < cells.right; x++) {
            ui_pixel_blend(ui_target_pixel(target, x, y), ui_pixel_load(at(fit, x - cells.left, y - cells.top)) *
                                                              (strength * share_of(across, x, target->scale)));
        }
    }
    plutovg_surface_destroy(fit);
}

/** @brief Points that one pixel of the soft copy covers. */
#define SOFT_PIXEL 8.0F
/** @brief How far the copy reaches over the edges, in points. */
#define SOFT_BEYOND 60.0F
/** @brief How often it is averaged. */
#define SOFT_PASSES 3
/** @brief Pixels on either side of one that are averaged with it. Three times over, this is a blur of 34 points. */
#define SOFT_REACH 4
/** @brief How much stronger the colors of the copy are. */
#define SOFT_COLORS 1.15F
/** @brief Step in which the color over the copy grows. */
#define SOFT_STEP 0.02F

/**
 * @brief Averages every pixel of a line with its neighbors. The ends of the line continue.
 * @param line  the first pixel of a row or column
 * @param spare room for `count` pixels
 * @param count number of pixels
 * @param step  distance between two of them, 1 for a row and the width of the image for a column
 */
static void soften_line(ui_pixel *line, ui_pixel *spare, int count, size_t step) {
    for (int index = 0; index < count; index++) {
        ui_pixel sum = 0.0F;
        for (int offset = -SOFT_REACH; offset <= SOFT_REACH; offset++) {
            const int from = index + offset < 0 ? 0 : index + offset;
            sum += line[(size_t)(from < count ? from : count - 1) * step];
        }
        spare[index] = sum / (2.0F * (float)SOFT_REACH + 1.0F);
    }
    for (int index = 0; index < count; index++) {
        line[(size_t)index * step] = spare[index];
    }
}

/**
 * @brief The least share of a ground over soft pixels with which lettering is legible on all of them.
 * @param px       the pixels
 * @param count    number of pixels
 * @param ground   color of the ground
 * @param share    the share to begin with
 * @param ink      color of the lettering
 * @param contrast contrast the lettering needs
 * @return the share, not below the first one and at most 1
 */
static float legible_share(const ui_pixel *px, int count, ui_color ground, float share, ui_color ink, float contrast) {
    const ui_pixel tint = ui_pixel_of(ground);
    for (int index = 0; index < count && share < 1.0F; index++) {
        for (;;) {
            const ui_pixel color = mixture(px[index], tint, share) / UI_PIXEL_FULL;
            if (share >= 1.0F || ui_color_contrast(ink, (ui_color){color.z, color.y, color.x, 1.0F}) >= contrast) {
                break;
            }
            share = fminf(1.0F, share + SOFT_STEP);
        }
    }
    return share;
}

void ui_picture_soften(ui_target *target, const ui_picture *picture, ui_color ground, float share, ui_color ink, float contrast) {
    const int w = (int)ceilf((target->w + 2.0F * SOFT_BEYOND) / SOFT_PIXEL);
    const int h = (int)ceilf((target->h + 2.0F * SOFT_BEYOND) / SOFT_PIXEL);
    plutovg_surface_t *small = scaled(picture, w, h, (ui_pixel_area){0, 0, w, h});
    ui_pixel *px = malloc((size_t)w * (size_t)h * sizeof *px);
    ui_pixel *spare = malloc((size_t)(w > h ? w : h) * sizeof *spare);
    if (small != NULL && px != NULL && spare != NULL) {
        const ui_pixel tint = ui_pixel_of(ground);
        for (int index = 0; index < w * h; index++) {
            const ui_pixel color = ui_pixel_load(at(small, index % w, index / w));
            const ui_pixel full = color + tint * (1.0F - color.w / UI_PIXEL_FULL);
            const ui_pixel gray = UI_LIGHT_OF_BLUE * full.x + UI_LIGHT_OF_GREEN * full.y + UI_LIGHT_OF_RED * full.z;
            const ui_pixel strong = mixture(gray, full, SOFT_COLORS);
            px[index] = (ui_pixel){ui_number_within(strong.x, UI_PIXEL_FULL), ui_number_within(strong.y, UI_PIXEL_FULL),
                                   ui_number_within(strong.z, UI_PIXEL_FULL), UI_PIXEL_FULL};
        }
        for (int pass = 0; pass < SOFT_PASSES; pass++) {
            for (int y = 0; y < h; y++) {
                soften_line(&px[(size_t)y * (size_t)w], spare, w, 1U);
            }
            for (int x = 0; x < w; x++) {
                soften_line(&px[x], spare, h, (size_t)w);
            }
        }
        share = legible_share(px, w * h, ground, share, ink, contrast);
        for (int index = 0; index < w * h; index++) {
            px[index] = mixture(px[index], tint, share);
        }
        for (int y = 0; y < target->rows; y++) {
            const float row_at = (ui_cell_center(y, target->scale) + SOFT_BEYOND) / SOFT_PIXEL - 0.5F;
            const int row = (int)row_at;
            for (int x = 0; x < w; x++) {
                spare[x] = mixture(px[row * w + x], px[(row + 1) * w + x], row_at - (float)row);
            }
            for (int x = 0; x < target->columns; x++) {
                const float column_at = (ui_cell_center(x, target->scale) + SOFT_BEYOND) / SOFT_PIXEL - 0.5F;
                const int column = (int)column_at;
                ui_pixel_store(ui_target_pixel(target, x, y),
                               mixture(spare[column], spare[column + 1], column_at - (float)column));
            }
        }
    }
    free(spare);
    free(px);
    plutovg_surface_destroy(small);
}

void ui_picture_strip(ui_target *target, const ui_picture *picture, float offset, float width, float height, bool bottom,
                      bool mask) {
    const int w = (int)lroundf(width * target->scale);
    const int h = (int)lroundf(height * target->scale);
    plutovg_surface_t *fit = scaled(picture, w, h, (ui_pixel_area){0, 0, w, h});
    const float moved = fmodf(roundf(offset * target->scale), (float)w);
    const int shift = isfinite(moved) ? (int)moved : 0;
    const int top = bottom ? target->rows - h : 0;
    for (int y = 0; fit != NULL && y < h; y++) {
        for (int x = 0; top + y >= 0 && top + y < target->rows && x < target->columns; x++) {
            const ui_pixel pixel = ui_pixel_load(at(fit, ((x - shift) % w + w) % w, y));
            uint32_t *to = ui_target_pixel(target, x, top + y);
            if (mask) {
                ui_pixel_store(to, ui_pixel_load(to) * (pixel.w / UI_PIXEL_FULL));
            } else {
                ui_pixel_blend(to, pixel);
            }
        }
    }
    plutovg_surface_destroy(fit);
}
