/**
 * @file lights.h
 * @brief How a lamp looks, for a lamp of its own and for those that belong to another control.
 */
#ifndef LIGHTS_H
#define LIGHTS_H

#include <controls/lamp.h>
#include <kit/draw.h>

/**
 * @brief Writes how a light gets from one strength to another, in a moment.
 * @param moments receives #CONTROL_PASSAGE_MOMENTS of them, the first one at 0
 * @param from    how strongly it shines at the beginning, 0 to 1
 * @param to      how strongly it shines at the end, 0 to 1
 * @param still   true for whoever wants less motion, which makes the change shorter
 */
void control_change_light(ui_moment *moments, float from, float to, bool still);

/**
 * @brief The surface of a lamp: the lamp with #CONTROL_LAMP_ROOM on every side.
 * @param bulb where the lamp is
 * @return the surface
 */
ui_rect control_lamp_place(ui_rect bulb);

/**
 * @brief Paints a lamp without its light, as a flat dark spot. In a cap or a tile it is a small hole with light below it.
 * @param target the target, in the size of control_lamp_place()
 * @param metal  how bright the metal is
 * @param bed    what the lamp lies in
 */
void control_draw_bulb(ui_target *target, control_metal metal, control_lamp_bed bed);

/**
 * @brief Paints the light of a lamp.
 * @param target the target, in the size of control_lamp_place()
 * @param color  the light as 0xRRGGBB
 */
void control_draw_light(ui_target *target, uint32_t color);

#endif
