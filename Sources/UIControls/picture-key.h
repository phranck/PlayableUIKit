/**
 * @file picture-key.h
 * @brief How a picture that is a key looks: it lies in a dark hole, and its upper right corner is cut off for a lamp beside it.
 */
#ifndef PICTURE_KEY_H
#define PICTURE_KEY_H

#include <controls/key.h>
#include <kit/draw.h>

/** @brief Points around such a key for the light below it. */
#define PICTURE_KEY_ROOM 1.0F
/** @brief Radius of its corners in points. */
#define PICTURE_KEY_CORNER 8.0F

/**
 * @brief Paints a picture that is a key.
 * @param target the target, with #PICTURE_KEY_ROOM around the key
 * @param cap    where it lies
 * @param state  its state, with its picture
 * @param down   whether it is down
 */
void control_draw_picture_key(ui_target *target, ui_rect cap, const control_key *state, bool down);

#endif
