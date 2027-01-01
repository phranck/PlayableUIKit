/**
 * @file openings.h
 * @brief What is cut into the metal: the groove around an oval, in which a slider runs as well.
 */
#ifndef OPENINGS_H
#define OPENINGS_H

#include <controls/metal.h>
#include <kit/draw.h>

/**
 * @brief Paints a groove with round ends. Its lower edge catches light, half a point below it.
 * @param target the target
 * @param track  the groove
 * @param metal  the metal it is cut into
 */
void control_draw_track(ui_target *target, ui_rect track, control_metal metal);

#endif
