/**
 * @file slabs.h
 * @brief How the flat pieces of the settings look, which lie side by side with only a seam between them: tiles and flat keys.
 */
#ifndef SLABS_H
#define SLABS_H

#include <controls/key.h>
#include <controls/tile.h>
#include <kit/draw.h>

/** @brief Radius of the corners at both ends of a flat piece. It is large only where the piece ends its row. */
typedef struct {
    float left;  /**< @brief Radius of both corners at the left end in points. */
    float right; /**< @brief The same at the right end. */
} control_corners;

/**
 * @brief Paints a tile.
 * @param target  the target
 * @param tile    where it lies
 * @param corners how round it is
 * @param metal   the metal it is made of
 * @param form    how it is made
 */
void control_draw_tile(ui_target *target, ui_rect tile, control_corners corners, control_metal metal, control_tile_form form);

/**
 * @brief Paints a tile that is a key, up or down.
 * @param target the target
 * @param tile   where it lies
 * @param state  its state
 * @param down   true for one that is down, for whatever reason
 */
void control_draw_tile_key(ui_target *target, ui_rect tile, const control_key *state, bool down);

/**
 * @brief Paints a flat key, up or down.
 * @param target the target
 * @param cap    where it lies
 * @param state  its state
 * @param down   true for one that is down, for whatever reason
 */
void control_draw_flat_key(ui_target *target, ui_rect cap, const control_key *state, bool down);

#endif
