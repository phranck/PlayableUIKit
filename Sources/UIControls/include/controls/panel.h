/**
 * @file panel.h
 * @brief A smooth plate that lies on the metal or floats above a page and holds other components: a card, or the ground of an
 * alert.
 *
 * The kind control_panel_kind() takes a ::control_panel as its state. The surface is as large as the panel with
 * #CONTROL_PANEL_ROOM on every side for its shadow. The host shows what the panel holds in front of it. A panel keeps every press
 * from what lies behind it.
 */
#ifndef CONTROLS_PANEL_H
#define CONTROLS_PANEL_H

#include <controls/metal.h>
#include <ui/view.h>

/** @brief Points around a panel for its shadow. */
#define CONTROL_PANEL_ROOM 60.0F
/** @brief Radius of its corners in points. */
#define CONTROL_PANEL_CORNER 14.0F
/** @brief Points between the edges of a card and what lies on it. */
#define CONTROL_CARD_MARGIN 16.0F

/** @brief The parts of a panel. */
enum {
    CONTROL_PANEL_SHADOW = 1, /**< @brief Its shadow with the dark line around it. */
    CONTROL_PANEL_FACE        /**< @brief The panel itself with its foot. */
};

/** @brief State of a panel. */
typedef struct {
    control_metal metal; /**< @brief The metal it is made of. #CONTROL_LIGHT by default. */
    float width;         /**< @brief Width in points, above 0. */
    float height;        /**< @brief Height in points, above 0. */
    float foot;  /**< @brief Height of a darker foot at its lower edge in points, for keys. 0 for none, the default, otherwise at
                      least #CONTROL_PANEL_CORNER and below ::control_panel::height. */
    bool floats; /**< @brief True for one above the whole page, with a deep shadow. False for a card, the default. */
} control_panel;

/**
 * @brief The kind of a panel.
 * @return the kind for ui_view_open()
 */
const ui_kind *control_panel_kind(void);

#endif
