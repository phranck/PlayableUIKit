/**
 * @file sign.h
 * @brief A sign in one tone from an outline of the host, such as an arrow on a key.
 *
 * The kind control_sign_kind() takes a ::control_drawing as its state. The surface is exactly as large as the sign.
 */
#ifndef CONTROLS_SIGN_H
#define CONTROLS_SIGN_H

#include <controls/ink.h>
#include <ui/view.h>

/** @brief The part of a sign. */
enum {
    CONTROL_SIGN_SHAPE = 1 /**< @brief The sign itself. */
};

/** @brief An outline the host brings. */
typedef struct {
    const char *path; /**< @brief The outline as the attribute `d` of a path in SVG, only read during ui_view_update(). */
    float width;      /**< @brief Width of the area its numbers lie in, from 0, above 0. */
    float height;     /**< @brief Height of that area, above 0. */
} control_outline;

/** @brief State of a sign. */
typedef struct {
    control_metal metal;     /**< @brief The metal it belongs to. #CONTROL_LIGHT by default. */
    control_ink ink;         /**< @brief What it stands on. #CONTROL_PRINT_INK by default. */
    control_cap_color cap;   /**< @brief Color of the key below a #CONTROL_CAP_INK. #CONTROL_GRAY_CAP by default. */
    control_outline outline; /**< @brief Its outline, which lies in the middle of the surface as large as it fits. */
    float width;             /**< @brief Width in points, above 0. */
    float height;            /**< @brief Height in points, above 0. */
    bool dimmed;             /**< @brief True for a control that cannot be operated. False by default. */
} control_drawing;

/**
 * @brief The kind of a sign.
 * @return the kind for ui_view_open()
 */
const ui_kind *control_sign_kind(void);

#endif
