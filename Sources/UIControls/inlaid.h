/**
 * @file inlaid.h
 * @brief How the caps of the settings look: let into the metal with a dark seam around them, and a flat face on a sloping edge.
 */
#ifndef INLAID_H
#define INLAID_H

#include <controls/key.h>
#include <controls/recess.h>
#include <kit/draw.h>

/** @brief Points around such a cap for its seam and the light below it. */
#define INLAID_ROOM 3.0F
/** @brief Radius of the corners of a square one in points. */
#define INLAID_CORNER 6.0F

/**
 * @brief Paints a round or square cap with its seam.
 * @param target the target, with #INLAID_ROOM around the cap
 * @param cap    where the cap lies
 * @param state  its state
 * @param down   true for a cap that is down, for whatever reason
 */
void control_draw_inlaid(ui_target *target, ui_rect cap, const control_key *state, bool down);

/**
 * @brief Paints the seam around what is let into the metal, and the light on its lower edge.
 * @param target the target, with #INLAID_ROOM around it
 * @param inside what lies in the metal, which covers the middle of the seam
 * @param corner radius of its corners
 * @param metal  the metal it lies in
 */
void control_draw_seam(ui_target *target, ui_rect inside, float corner, control_metal metal);

/**
 * @brief Paints the soft shade that the upper edge of a hole throws onto what is down in it.
 * @param target the target
 * @param piece  what is down
 * @param corner radius of the corners of the piece and of the hole
 * @param fall   how far the shade falls, in points
 * @param beyond how far the hole is wider than the piece, so that hardly any shade lies on its sides
 */
void control_draw_press(ui_target *target, ui_rect piece, float corner, float fall, float beyond);

#endif
