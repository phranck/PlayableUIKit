/**
 * @file ring.h
 * @brief Paints the ring that shows which control the keyboard operates.
 */
#ifndef RING_H
#define RING_H

#include <controls/metal.h>
#include <controls/ring.h>
#include <kit/draw.h>

/**
 * @brief Paints the ring along the edge of its picture.
 * @param target the target, #CONTROL_RING_ROOM larger than the area of the control on every side
 * @param metal  the metal around it, whose print has the same color
 * @param corner radius of the corners of that area, in points
 */
void control_draw_ring(ui_target *target, control_metal metal, float corner);

#endif
