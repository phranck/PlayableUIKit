/**
 * @file picture.h
 * @brief What the kit does with the pictures of `ui/picture.h`, such as covers and textures: reducing, placing, repeating.
 */
#ifndef KIT_PICTURE_H
#define KIT_PICTURE_H

#include <kit/draw.h>
#include <ui/picture.h>

/** @brief Two positions between which a picture comes into sight. */
typedef struct {
    float clear; /**< @brief Where nothing of it is seen yet, in points. */
    float full;  /**< @brief Where it is seen completely. It may lie before or behind `clear`, but not at the same place. */
} ui_fade;

/** @brief How a picture comes into sight at one end of an axis and leaves it at the other. */
typedef struct {
    ui_fade begin; /**< @brief At the left or upper end. */
    ui_fade end;   /**< @brief At the right or lower end. */
} ui_run;

/**
 * @brief Proportions of a picture.
 * @param picture the picture, or NULL
 * @return its height divided by its width, and 1 for NULL
 */
float ui_picture_ratio(const ui_picture *picture);

/**
 * @brief Fills the current path of the canvas with a picture and ends it. The picture turns with the canvas.
 * @param target  the target
 * @param picture the picture. Nothing is painted for NULL
 * @param rect    rectangle the picture covers, in the coordinates of the canvas. What sticks out is cut on both sides alike.
 *                Nothing is painted for one with a side longer than #UI_PICTURE_LONGEST pixels
 * @param opacity 0 to 1
 */
void ui_picture_fill(ui_target *target, const ui_picture *picture, ui_rect rect, float opacity);

/**
 * @brief Paints a picture onto a rectangle and lets it run out upwards or downwards.
 * @param target  the target
 * @param picture the picture, or NULL for none
 * @param rect    rectangle it covers, which may stick out of the target
 * @param opacity 0 to 1
 * @param clear   height at which nothing of it is seen, in points
 * @param full    height at which it is seen completely
 */
void ui_picture_place(ui_target *target, const ui_picture *picture, ui_rect rect, float opacity, float clear, float full);

/**
 * @brief The same, running out at any of the four sides.
 * @param target  the target
 * @param picture the picture, or NULL for none
 * @param rect    rectangle it covers, which may stick out of the target
 * @param opacity 0 to 1
 * @param across  where it comes into sight and leaves it from left to right
 * @param down    the same from top to bottom
 */
void ui_picture_blend(ui_target *target, const ui_picture *picture, ui_rect rect, float opacity, ui_run across, ui_run down);

/**
 * @brief Fills the target with a blurred copy of a picture below a color, so that lettering is legible on it.
 * @param target   the target
 * @param picture  the picture, or NULL, which leaves the target as it is
 * @param ground   the color above the copy
 * @param share    how much of the color covers the copy, 0 to 1. It grows where the lettering would not be legible otherwise
 * @param ink      color of the lettering
 * @param contrast what the lettering needs everywhere, 1 to 21, as far as `ground` itself allows it
 */
void ui_picture_soften(ui_target *target, const ui_picture *picture, ui_color ground, float share, ui_color ink, float contrast);

/**
 * @brief Paints a strip of a repeating texture along the upper or lower edge of the target.
 * @param target  the target
 * @param picture one repetition of the texture, or NULL for none
 * @param offset  how far the texture is moved to the right in points. NaN and infinity count as 0
 * @param width   width of one repetition in points
 * @param height  height of the strip in points
 * @param bottom  true for the lower edge, false for the upper one
 * @param mask    true to remove from the target what the texture leaves free, false to paint the texture
 */
void ui_picture_strip(ui_target *target, const ui_picture *picture, float offset, float width, float height, bool bottom,
                      bool mask);

#endif
