/**
 * @file host-line.c
 * @brief Asks the host for a line in dots and brings its dots onto the pixels of a picture.
 */
#include "host-line.h"
#include "lettering.h"
#include <kit/number.h>

ui_letters_line control_host_line(const control_type *type, const char *text, size_t length) {
    const ui_lettering lettering = control_lettering(type);
    const int rows = (int)ceilf(type->line * (float)CONTROL_DOTS_PER_POINT);
    const float base = roundf(ui_text_base(&lettering, type->line, 0.0F) * (float)CONTROL_DOTS_PER_POINT);
    return (ui_letters_line){.text = text,
                             .length = length,
                             .size = type->size * (float)CONTROL_DOTS_PER_POINT,
                             .rows = rows,
                             .baseline = (int)ui_number_most(1.0F, ui_number_least(base, (float)rows))};
}

/**
 * @brief How much of a place is covered by dots, evenly between the four around it.
 * @param dots the dots
 * @param x    the place in dots
 * @param y    the same downwards
 * @return 0 to 1
 */
static float covered(const ui_dots *dots, float x, float y) {
    const float left = floorf(x - 0.5F);
    const float top = floorf(y - 0.5F);
    float sum = 0.0F;
    for (int index = 0; index < 4; index++) {
        const int column = (int)left + index % 2;
        const int row = (int)top + index / 2;
        if (column >= 0 && column < dots->columns && row >= 0 && row < dots->rows) {
            const float across = 1.0F - fabsf(x - 0.5F - (float)column);
            const float down = 1.0F - fabsf(y - 0.5F - (float)row);
            sum += across * down * (float)dots->coverage[(size_t)row * (size_t)dots->columns + (size_t)column];
        }
    }
    return sum / (float)UINT8_MAX;
}

void control_draw_dots(ui_target *target, const ui_dots *dots, float start, ui_color ink) {
    const ui_pixel full = ui_pixel_of(ink);
    const ui_cells cells = ui_target_cells(target, ui_target_area(target));
    for (int row = cells.top; row < cells.bottom; row++) {
        const float y = ui_cell_center(row, target->scale) * (float)CONTROL_DOTS_PER_POINT;
        for (int column = cells.left; column < cells.right; column++) {
            const float x = (ui_cell_center(column, target->scale) - start) * (float)CONTROL_DOTS_PER_POINT;
            ui_pixel_blend(ui_target_pixel(target, column, row), full * covered(dots, x, y));
        }
    }
}
