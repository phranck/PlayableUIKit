/**
 * @file glass.h
 * @brief The glass over a cover, with a sign that offers to make a player larger or smaller.
 *
 * The kind control_glass_kind() takes a ::control_glass as its state. The surface is exactly as large as the picture below it.
 * Nobody can operate it. Whoever wants the sign to do something lays a ::control_area over it.
 */
#ifndef CONTROLS_GLASS_H
#define CONTROLS_GLASS_H

#include <stdbool.h>
#include <ui/view.h>

/** @brief Seconds the sign takes to come and to go. */
#define CONTROL_GLASS_SECONDS 0.15

/** @brief The parts of a glass. */
enum {
    CONTROL_GLASS_SHINE = 1, /**< @brief The reflection in it, and the shade of the slot on it. */
    CONTROL_GLASS_SIGN       /**< @brief The sign, once a pointer was on the glass. */
};

/** @brief What the arrows of the sign do. */
typedef enum {
    CONTROL_GLASS_LARGER, /**< @brief They point outward. The default. */
    CONTROL_GLASS_SMALLER /**< @brief They point inward. */
} control_glass_arrows;

/** @brief State of a glass. */
typedef struct {
    float width;                 /**< @brief Width in points, above 0. */
    float height;                /**< @brief Height in points, above 0. */
    float corner;                /**< @brief Radius of its corners in points, 0, the default, or more. */
    control_glass_arrows arrows; /**< @brief What the sign offers. It changes at once. */
    bool pointed; /**< @brief True while a pointer or the keyboard is on it, which shows the sign. False by default. */
    bool still;   /**< @brief True for whoever wants less motion. The sign then comes at once. False by default. */
} control_glass;

/**
 * @brief The kind of a glass.
 * @return the kind for ui_view_open()
 */
const ui_kind *control_glass_kind(void);

#endif
