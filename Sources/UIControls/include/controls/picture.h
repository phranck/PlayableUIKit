/**
 * @file picture.h
 * @brief A picture of the host with round corners, such as the sign of another project beside its name.
 *
 * The kind control_picture_kind() takes a ::control_picture as its state. The surface is exactly as large as the picture, or has
 * #CONTROL_PICTURE_ROOM on every side when the picture is let into a cap. Nobody can operate it. A picture that is a key is a
 * ::control_key of the shape #CONTROL_PICTURE_KEY.
 */
#ifndef CONTROLS_PICTURE_H
#define CONTROLS_PICTURE_H

#include <controls/metal.h>
#include <stdbool.h>
#include <ui/picture.h>
#include <ui/view.h>

/** @brief Points around a picture that is let in, for its edge and the light below it. */
#define CONTROL_PICTURE_ROOM 1.0F

/** @brief The part of a picture. */
enum {
    CONTROL_PICTURE_FACE = 1 /**< @brief The picture itself. */
};

/** @brief State of a picture. */
typedef struct {
    const ui_picture *picture; /**< @brief The picture, which stays open as long as the view. What sticks out of the proportions
                                  of the surface is cut on both sides alike. */
    float width;               /**< @brief Width in points, above 0. */
    float height;              /**< @brief Height in points, above 0. */
    float corner;              /**< @brief Radius of its corners in points, 0, the default, or more. */
    bool dimmed;               /**< @brief True for a control that cannot be operated. False by default. */
    bool let_in;               /**< @brief True for a picture that lies hollow in a cap, with a shade from the upper edge of its
                                  hole. False by default. */
    control_metal metal;       /**< @brief The metal around that cap. Not read for a picture that is not let in. */
} control_picture;

/**
 * @brief The kind of a picture.
 * @return the kind for ui_view_open()
 */
const ui_kind *control_picture_kind(void);

#endif
