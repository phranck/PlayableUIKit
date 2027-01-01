/**
 * @file shades.h
 * @brief How much light the parts in the metal keep on each of the three metals, and the shades of the keys.
 */
#ifndef SHADES_H
#define SHADES_H

#include <controls/ink.h>
#include <kit/color.h>
#include <stdbool.h>

/** @brief The red of what is painted and not lit, as 0xRRGGBB: the dot of a fader and the seam around the field in use. */
#define PAINT_RED 0xE51917U
/** @brief How far the light on the lower edge of whatever lies in the metal falls below that edge, in points. */
#define LIGHT_FALL 1.0F
/** @brief Opacity of words, signs and pictures on what cannot be operated. */
#define DIMMED_SHARE 0.4F

/** @brief The shades of a round or square cap. */
typedef struct {
    ui_color face_top; /**< @brief Upper shade of its face. */
    ui_color face_low; /**< @brief Lower shade of its face. */
    ui_color edge_top; /**< @brief Its upper edge, which lies in the light. */
    ui_color edge_low; /**< @brief Its lower edge. */
} control_cap_shades;

/** @brief The shades of a tile of the metal. */
typedef struct {
    ui_color top;   /**< @brief Its upper shade. */
    ui_color low;   /**< @brief Its lower shade. */
    ui_color light; /**< @brief The light on its upper edge, white with its opacity. */
} control_tile_shades;

/**
 * @brief Whether a number of a host names a metal.
 * @param metal the number
 * @return true for one of the three
 */
bool control_is_metal(control_metal metal);

/**
 * @brief Whether a number of a host names the color of a key.
 * @param color the number
 * @return true for one of them
 */
bool control_is_cap_color(control_cap_color color);

/**
 * @brief Color of the seam around what is let into the metal.
 * @param metal how bright the metal is
 * @return the color as 0xRRGGBB
 */
uint32_t control_seam_color(control_metal metal);

/**
 * @brief Color of a lamp without its light in a round or square cap.
 * @param metal how bright the metal is
 * @return the color as 0xRRGGBB
 */
uint32_t control_cap_lamp_color(control_metal metal);

/**
 * @brief Color of a lamp without its light in a tile.
 * @param metal how bright the metal is
 * @return the color as 0xRRGGBB
 */
uint32_t control_tile_lamp_color(control_metal metal);

/**
 * @brief How much light the plate keeps.
 * @param metal how bright it is
 * @return 1 for the light metal and less for the others
 */
float control_plate_share(control_metal metal);

/**
 * @brief How much light a raised key of the player keeps. It stays bright on every metal but the dark one.
 * @param metal how bright the metal is
 * @return 1, or less on the dark metal
 */
float control_key_share(control_metal metal);

/**
 * @brief How much light a key of the toolbar keeps, with everything in it. Nothing else lies on the metal there, so the key
 * follows it.
 * @param metal how bright the metal is
 * @return 1 for the light metal and less for the others
 */
float control_tool_share(control_metal metal);

/**
 * @brief The light on the lower edge of a seam, and below a lamp in a tile.
 * @param metal how bright the metal is
 * @return white with its opacity
 */
ui_color control_seam_light(control_metal metal);

/**
 * @brief The light on the lower edge of what lies hollow in a cap: the cap itself while it is down, and a lamp in it.
 * @param metal how bright the metal is
 * @return white with its opacity
 */
ui_color control_low_light(control_metal metal);

/**
 * @brief The shades of a tile.
 * @param metal how bright the metal is
 * @return the shades
 */
control_tile_shades control_shades_of_tile(control_metal metal);

/**
 * @brief The shades of a head. It is dark but follows the metal.
 * @param metal how bright the metal is
 * @return the shades. Its upper edge has no light
 */
control_tile_shades control_shades_of_head(control_metal metal);

/**
 * @brief The light on the upper edge of a flat key.
 * @param metal how bright the metal is
 * @return white with its opacity
 */
ui_color control_key_light(control_metal metal);

/**
 * @brief The light on the lower edge of a flat key that is down.
 * @param metal how bright the metal is
 * @return white with its opacity
 */
ui_color control_soft_light(control_metal metal);

/**
 * @brief Whether a number of a host names an ink.
 * @param ink the number
 * @return true for one of them
 */
bool control_is_ink(control_ink ink);

/**
 * @brief The color of words and signs.
 * @param ink    what they stand on
 * @param cap    color of the key they stand on, only read for #CONTROL_CAP_INK
 * @param metal  the metal around them
 * @param dimmed true for a control that cannot be operated
 * @return the color
 */
ui_color control_ink_color(control_ink ink, control_cap_color cap, control_metal metal, bool dimmed);

/**
 * @brief Whether two colors are the same, so that nothing has to be painted anew.
 * @param one   a color
 * @param other another one
 * @return true when they are
 */
bool control_same_color(ui_color one, ui_color other);

/**
 * @brief A color with less light.
 * @param hex   the color as 0xRRGGBB
 * @param share how much light it keeps, 0 to 1
 * @return the color, opaque
 */
ui_color control_dimmed(uint32_t hex, float share);

/**
 * @brief The color of a colored key as it is on light metal.
 * @param color any but #CONTROL_GRAY_CAP
 * @return the color as 0xRRGGBB
 */
uint32_t control_accent(control_cap_color color);

/**
 * @brief The shades of a round or square cap. The colors are deeper on darker metal.
 * @param color its color
 * @param metal the metal it lies in
 * @return the shades, all opaque
 */
control_cap_shades control_shades_of_cap(control_cap_color color, control_metal metal);

#endif
