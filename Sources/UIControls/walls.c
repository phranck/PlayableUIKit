/**
 * @file walls.c
 * @brief Fills the slopes of the metal.
 */
#include "walls.h"
#include "shades.h"

/** @brief Height in points up to which the shades of a slope spread evenly. */
#define EVEN_HEIGHT 46.0F
/** @brief Where the middle of a slope is, as a share of it. */
#define MIDDLE 0.5F

/**
 * @brief The shade in the middle of a slope.
 * @param before the last shade above the middle
 * @param after  the first one below it
 * @param share  how much light it keeps
 * @return the color
 */
static ui_color middle_of(const wall_shade *before, const wall_shade *after, float share) {
    return ui_color_mixed(control_dimmed(after->color, share), control_dimmed(before->color, share),
                          (MIDDLE - before->at) / (after->at - before->at));
}

void control_draw_wall(ui_target *target, ui_rect rect, float radius, const wall_shade *shades, int count, float share) {
    const float even = fminf(rect.h, EVEN_HEIGHT);
    ui_gradient slope = {.count = 0};
    for (int index = 0; index < count; index++) {
        const wall_shade *const shade = &shades[index];
        const bool above = shade->at <= MIDDLE;
        ui_gradient_add(&slope, above ? shade->at * even : rect.h - (1.0F - shade->at) * even,
                        control_dimmed(shade->color, share));
        if (above && index + 1 < count && shades[index + 1].at > MIDDLE) {
            const ui_color middle = middle_of(shade, &shades[index + 1], share);
            ui_gradient_add(&slope, MIDDLE * even, middle);
            ui_gradient_add(&slope, rect.h - MIDDLE * even, middle);
        }
    }
    ui_draw_round_ramp(target, rect, radius, slope.stops, slope.count);
}
