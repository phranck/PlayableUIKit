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

bool display_is_phosphor(display_phosphor phosphor) {
    return phosphor == DISPLAY_BLUE || phosphor == DISPLAY_WHITE || phosphor == DISPLAY_AMBER;
}

bool display_pane_fits(const display_pane *pane) {
    return display_is_phosphor(pane->phosphor) && ui_side_fits(pane->width, 0.0F) && ui_side_fits(pane->height, 0.0F) &&
           display_pane_columns(pane) >= 1 && display_pane_rows(pane) >= 1;
}

ui_rect display_pane_place(const display_pane *pane, display_area area) {
    return (ui_rect){field_start(pane->width) + (float)area.column * DISPLAY_DOT_PITCH,
                     field_start(pane->height) + (float)area.row * DISPLAY_DOT_PITCH, display_field_length(area.columns),
                     display_field_length(area.rows)};
}

bool display_same_dots(const display *one, const display *other) {
    return one->phosphor == other->phosphor && one->columns == other->columns && one->rows == other->rows &&
           memcmp(one->dots, other->dots, (size_t)one->columns * (size_t)one->rows * sizeof *one->dots) == 0;
}

bool display_pane_resized(const display_pane *previous, const display_pane *pane) {
    return fabsf(previous->width - pane->width) > 0.0F || fabsf(previous->height - pane->height) > 0.0F;
}

bool display_pane_take(display_pane_memory *memory, const display_pane *pane, display *drawn) {
    const bool changed = memory->drawn == NULL || !display_same_dots(memory->drawn, drawn);
    memory->frame = ui_picture_number(memory->frame, display_pane_resized(&memory->shown, pane));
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

void display_pane_draw_light(ui_target *target, const display *shown, display_area area, uint32_t rest) {
    for (int row = 0; row < target->rows; row++) {
        const int down = area.row + (int)(ui_cell_center(row, target->scale) / DISPLAY_DOT_PITCH);
        const uint32_t *const dots = &shown->dots[(size_t)down * (size_t)shown->columns];
        for (int column = 0; column < target->columns; column++) {
            const uint32_t dot = dots[area.column + (int)(ui_cell_center(column, target->scale) / DISPLAY_DOT_PITCH)];
            *ui_target_pixel(target, column, row) = dot != 0U ? dot : rest;
        }
    }
}

void display_pane_draw_dots(ui_target *target, const display *shown, display_area area) {
    display_pane_draw_light(target, shown, area, display_pixel(shown->phosphor, DISPLAY_GHOST, 1.0));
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
