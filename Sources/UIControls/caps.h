/**
 * @file caps.h
 * @brief How the keys look, each in one picture.
 */
#ifndef CAPS_H
#define CAPS_H

#include <controls/key.h>
#include <kit/draw.h>

/**
 * @brief How far the picture of a key reaches beyond the key.
 * @param shape how the key is made
 * @return points on every side, for the groove of an oval or the seam of a round or square cap, or 0
 */
float control_cap_room(control_key_shape shape);

/**
 * @brief Radius of the corners of a key, the larger one where its ends are not equally round.
 * @param state the key
 * @return the radius in points
 */
float control_cap_corner(const control_key *state);

/**
 * @brief Paints a key.
 * @param target the target
 * @param cap    where the key lies, without control_cap_room()
 * @param state  its state
 * @param down   true for a key that is down, for whatever reason
 */
void control_draw_cap(ui_target *target, ui_rect cap, const control_key *state, bool down);

/**
 * @brief Paints the round cap of a fader in the material of the gray keys, with a red dot. It stands above the plate and throws a
 * soft shadow downwards.
 * @param target the target, with 10 points around the cap for its shadow
 * @param cap    where the cap lies
 */
void control_draw_fader_cap(ui_target *target, ui_rect cap);

/**
 * @brief Paints the slider of a scroll bar: a flat piece in the material of the gray keys with ridges across its middle.
 * @param target the target
 * @param slider where the slider lies
 */
void control_draw_slider(ui_target *target, ui_rect slider);

#endif
