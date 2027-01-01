/**
 * @file tile.h
 * @brief A flat piece of metal in the field of the settings, on which keys and words lie, or the dark head above them.
 *
 * The kind control_tile_kind() takes a ::control_tile as its state. The surface is as large as the tile. Tiles lie side
 * by side with #CONTROL_SEAM between them, in a recess of the form #CONTROL_SEAMED_RECESS, whose color shows there. Nobody can
 * operate a tile. A head keeps every press from what has moved below it. A tile that is a key as a whole is a ::control_key of
 * the shape #CONTROL_TILE_KEY.
 */
#ifndef CONTROLS_TILE_H
#define CONTROLS_TILE_H

#include <controls/metal.h>
#include <ui/view.h>

/** @brief Radius of the corners between two tiles or flat keys in points. */
#define CONTROL_INNER_CORNER 2.0F
/** @brief Radius of the corners of a flat key at the end of its row in points. */
#define CONTROL_OUTER_CORNER 6.5F

/** @brief The part of a tile. */
enum {
    CONTROL_TILE_FACE = 1 /**< @brief The tile itself. */
};

/** @brief How a tile is made. */
typedef enum {
    CONTROL_METAL_TILE, /**< @brief Of the metal, with light on its upper edge. The default. */
    CONTROL_HEAD_TILE   /**< @brief Darker than the metal but following it, for the name of what lies below it. */
} control_tile_form;

/** @brief State of a tile. */
typedef struct {
    control_metal metal;    /**< @brief The metal it is made of. #CONTROL_LIGHT by default. */
    control_tile_form form; /**< @brief How it is made. #CONTROL_METAL_TILE by default. */
    float width;            /**< @brief Width in points, above 0. */
    float height;           /**< @brief Height in points, above 0. */
    float left_corner;      /**< @brief Radius of its corners at the left end in points, 0, the default, or more. */
    float right_corner;     /**< @brief The same at the right end. */
    bool floats; /**< @brief True while it has left its place and other tiles pass below it. The surface is then #CONTROL_SEAM
                      higher, and the color of the seam covers it below the tile and in the corners. False by default. */
} control_tile;

/**
 * @brief The kind of a tile.
 * @return the kind for ui_view_open()
 */
const ui_kind *control_tile_kind(void);

#endif
