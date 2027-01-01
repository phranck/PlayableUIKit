/**
 * @file walls.h
 * @brief The slopes of the metal: the wall of a recess and the raised edge of a plate, from their upper to their lower end.
 */
#ifndef WALLS_H
#define WALLS_H

#include <kit/draw.h>

/** @brief The most shades of a slope. Two more stand for its middle. */
#define WALL_SHADES (UI_MAX_STOPS - 2)

/** @brief A shade of a slope at a place. */
typedef struct {
    float at;       /**< @brief Share of the way from its upper to its lower end, 0 to 1. The shades of a slope ascend. */
    uint32_t color; /**< @brief Color on the light metal as 0xRRGGBB. */
} wall_shade;

/**
 * @brief Fills a rectangle with round corners with the shades of a slope. Light and shade belong to the corners, so a high one
 * has them only near its ends, and the shade of the middle in between.
 * @param target the target
 * @param rect   the rectangle
 * @param radius radius of its corners as in ui_draw_round_rect()
 * @param shades the shades
 * @param count  their number, 2 to #WALL_SHADES
 * @param share  how much light they keep, 0 to 1
 */
void control_draw_wall(ui_target *target, ui_rect rect, float radius, const wall_shade *shades, int count, float share);

#endif
