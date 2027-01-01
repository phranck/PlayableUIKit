/**
 * @file pane.c
 * @brief The glass of a finished display, and its dots as a picture.
 */
#include "panes.h"
#include "surface.h"
#include <math.h>
#include <string.h>

/**
 * @brief How many dots fit behind a glass.
 * @param length a side of it in points
 * @return the dots, below 1 when none fits
 */
static int dots_within(float length) { return (int)floorf((length - 2.0F * DISPLAY_PAD) / DISPLAY_DOT_PITCH); }

/**
 * @brief Where the first dot begins.
 * @param length a side of the glass in points
 * @return whole points from its edge, so that the dots stay sharp
 */
static float field_start(float length) { return floorf((length - display_field_length(dots_within(length))) / 2.0F); }

int display_pane_columns(const display_pane *pane) { return dots_within(pane->width); }

int display_pane_rows(const display_pane *pane) { return dots_within(pane->height); }

bool display_pane_fits(const display_pane *pane) {
    const bool lit = pane->phosphor == DISPLAY_BLUE || pane->phosphor == DISPLAY_WHITE || pane->phosphor == DISPLAY_AMBER;
    return lit && ui_side_fits(pane->width, 0.0F) && ui_side_fits(pane->height, 0.0F) && display_pane_columns(pane) >= 1 &&
           display_pane_rows(pane) >= 1;
}

ui_rect display_pane_place(const display_pane *pane, display_area area) {
    return (ui_rect){field_start(pane->width) + (float)area.column * DISPLAY_DOT_PITCH,
                     field_start(pane->height) + (float)area.row * DISPLAY_DOT_PITCH, display_field_length(area.columns),
                     display_field_length(area.rows)};
}

/**
 * @brief Whether two displays show the same.
 * @param one   a display
 * @param other another one
 * @return true when every dot is the same
 */
static bool same_dots(const display *one, const display *other) {
    return one->phosphor == other->phosphor && one->columns == other->columns && one->rows == other->rows &&
           memcmp(one->dots, other->dots, (size_t)one->columns * (size_t)one->rows * sizeof *one->dots) == 0;
}

bool display_pane_take(display_pane_memory *memory, const display_pane *pane, display *drawn) {
    const bool first = memory->drawn == NULL;
    const bool resized =
        first || fabsf(memory->shown.width - pane->width) > 0.0F || fabsf(memory->shown.height - pane->height) > 0.0F;
    const bool changed = first || !same_dots(memory->drawn, drawn);
    memory->frame = ui_picture_number(memory->frame, resized);
    memory->dots = ui_picture_number(memory->dots, changed);
    memory->shown = *pane;
    display_close(memory->drawn);
    memory->drawn = drawn;
    return changed;
}

ui_part display_pane_part(const display_pane_memory *memory, uint32_t name) {
    const display_pane *const pane = &memory->shown;
    if (name == DISPLAY_PANE_DOTS) {
        const display_area all = {0, 0, display_pane_columns(pane), display_pane_rows(pane)};
        return (ui_part){.name = name, .picture = memory->dots, .place = display_pane_place(pane, all)};
    }
    return (ui_part){.name = name, .picture = memory->frame, .place = {0.0F, 0.0F, pane->width, pane->height}};
}

void display_pane_draw_dots(ui_target *target, const display *shown, display_area area) {
    const uint32_t rest = display_pixel(shown->phosphor, DISPLAY_GHOST, 1.0);
    for (int row = 0; row < target->rows; row++) {
        const int down = area.row + (int)(ui_cell_center(row, target->scale) / DISPLAY_DOT_PITCH);
        const uint32_t *const dots = &shown->dots[(size_t)down * (size_t)shown->columns];
        for (int column = 0; column < target->columns; column++) {
            const uint32_t dot = dots[area.column + (int)(ui_cell_center(column, target->scale) / DISPLAY_DOT_PITCH)];
            *ui_target_pixel(target, column, row) = dot != 0U ? dot : rest;
        }
    }
    display_draw_lattice(target, area.columns, area.rows);
}

void display_pane_paint(const display_pane_memory *memory, const ui_part *part, ui_target *target) {
    if (part->name == DISPLAY_PANE_FRAME) {
        display_draw_frame(target, DISPLAY_CORNER);
    } else if (part->name == DISPLAY_PANE_SHADE) {
        display_draw_shade(target, DISPLAY_CORNER);
    } else {
        display_pane_draw_dots(target, memory->drawn, (display_area){0, 0, memory->drawn->columns, memory->drawn->rows});
    }
}
