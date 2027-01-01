/**
 * @file ring.c
 * @brief The ring around the control the keyboard operates.
 */
#include "ring.h"

void control_draw_ring(ui_target *target, control_metal metal, float corner) {
    ui_draw_frame(target, ui_target_area(target), corner + CONTROL_RING_ROOM, CONTROL_RING_WIDTH, UI_LINE_SOLID,
                  ui_color_rgb(control_print_color(metal), 1.0F));
}
