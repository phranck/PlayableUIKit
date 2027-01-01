/**
 * @file scroll-bar.h
 * @brief A scroll bar beside a list: a slider in a dark upright track.
 *
 * The kind control_scroll_bar_kind() takes a ::control_scroll_bar as its state. The surface is #CONTROL_SCROLL_BAR_WIDTH by
 * ::control_scroll_bar::height with #CONTROL_SCROLL_BAR_ROOM on every side for the reach of a hand and the ring.
 *
 * A scroll bar only tells what a hand, a key or an aid wants. The list goes there, and its new position comes back in the next
 * state. Aids turn whole pages, so a host reports what they do with #UI_PRESS_RAISED_FAR and #UI_PRESS_LOWERED_FAR.
 */
#ifndef CONTROLS_SCROLL_BAR_H
#define CONTROLS_SCROLL_BAR_H

#include <controls/metal.h>
#include <ui/view.h>

/** @brief Width of the track in points. */
#define CONTROL_SCROLL_BAR_WIDTH 17.0F
/** @brief Shortest track in points. The shortest slider fills it. */
#define CONTROL_SCROLL_BAR_SHORTEST 48.0F
/** @brief Points around the track: a hand reaches it 4 points beside it, and the ring lies around that. */
#define CONTROL_SCROLL_BAR_ROOM 10.0F
/** @brief How far beside the track a hand still reaches it, in points. */
#define CONTROL_SCROLL_BAR_REACH 4.0F

/** @brief The parts of a scroll bar. */
enum {
    CONTROL_SCROLL_BAR_AREA = 1, /**< @brief The track with the area that takes the pointer. For aids it is the slider, whose
                                    value is the position. */
    CONTROL_SCROLL_BAR_SLIDER,   /**< @brief The slider in the track. */
    CONTROL_SCROLL_BAR_RING      /**< @brief The ring around the area, only while it is focused. */
};

/** @brief The actions of a scroll bar. */
enum {
    CONTROL_SCROLL_BAR_DRAGGED = 1, /**< @brief The hand wants the position in ui_action::value, with a fraction. */
    CONTROL_SCROLL_BAR_SETTLED,     /**< @brief The hand let go, so the list settles on whole rows. It has no value. */
    CONTROL_SCROLL_BAR_TURNED /**< @brief The list goes on by the rows in ui_action::value, backwards for a negative one. There
                                   may be fewer. */
};

/** @brief State of a scroll bar. */
typedef struct {
    control_metal metal; /**< @brief The metal it lies in. #CONTROL_LIGHT by default. */
    float height;        /**< @brief Length of the track in points, #CONTROL_SCROLL_BAR_SHORTEST or more. */
    int rows;            /**< @brief All rows of the list that move, 1 or more. */
    int seen;            /**< @brief How many of them are in sight at once, which is a page, 1 or more. */
    float position;      /**< @brief How many rows are above the first one in sight, with a fraction while a hand moves them. 0 by
                              default. */
    double seconds;      /**< @brief How long the slider takes to a new position, like the list beside it. 0, the default, for at
                              once. One in the hand is always there at once. */
    bool locked;         /**< @brief True while it cannot be operated. False by default. */
    bool focused;        /**< @brief True while the keyboard operates it, which a ring shows. False by default. */
} control_scroll_bar;

/**
 * @brief The kind of a scroll bar.
 * @return the kind for ui_view_open()
 */
const ui_kind *control_scroll_bar_kind(void);

/**
 * @brief Gives a list the distance its slider travels from the first row to the last.
 * @param state borrowed state of a scroll bar, read only during this call
 * @return points of travel, zero for NULL, an invalid state or a slider that fills the track
 */
float control_scroll_bar_travel(const control_scroll_bar *state);

#endif
