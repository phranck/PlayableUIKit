/**
 * @file metal.h
 * @brief The metal of the player and the colors that follow from how bright it is.
 */
#ifndef CONTROLS_METAL_H
#define CONTROLS_METAL_H

#include <stdint.h>

/** @brief How bright the metal is. Displays and lit lamps look the same in all of them. */
typedef enum {
    CONTROL_LIGHT,  /**< @brief The light metal. The default. */
    CONTROL_MEDIUM, /**< @brief The one between both. */
    CONTROL_DARK    /**< @brief The dark metal. */
} control_metal;

/**
 * @brief Color of the plate.
 * @param metal how bright it is
 * @return the color as 0xRRGGBB
 */
uint32_t control_plate_color(control_metal metal);

/**
 * @brief Color of what is printed on the metal. The darker the metal, the more it is dimmed.
 * @param metal how bright the metal is
 * @return the color as 0xRRGGBB
 */
uint32_t control_print_color(control_metal metal);

/**
 * @brief Color of what lies in the plate without a light, such as a lamp that is out or the track of a fader.
 * @param metal how bright the metal is
 * @return a color that looks darker than the plate by the same step on every metal, as 0xRRGGBB
 */
uint32_t control_hollow_color(control_metal metal);

#endif
