/**
 * @file fader.h
 * @brief A motor fader: a cap in a track, and beside it the lamps that show its level.
 *
 * The kind control_fader_kind() takes a ::control_fader as its state. The surface is ::control_fader::width by
 * #CONTROL_FADER_HEIGHT with #CONTROL_FADER_ROOM on every side for shadow, glow and ring.
 *
 * A fader says with #CONTROL_FADER_MOVED which level a hand, a key or an aid wants. The host takes it into the next state. While
 * a hand holds the cap, only the hand moves it, and every other level waits until the hand lets go.
 */
#ifndef CONTROLS_FADER_H
#define CONTROLS_FADER_H

#include <controls/metal.h>
#include <ui/view.h>

/** @brief Height of the area that takes the pointer, in points. It is higher than the cap, so that it is easy to take hold of. */
#define CONTROL_FADER_HEIGHT 24.0F
/** @brief Height of the track in the middle of that area, in points. */
#define CONTROL_FADER_TRACK 8.0F
/** @brief Points around a fader for the glow of its lamps, the shadow of its cap and its ring. */
#define CONTROL_FADER_ROOM 12.0F
/** @brief Narrowest fader in points. Its track is then as long as two caps. */
#define CONTROL_FADER_NARROWEST 95.0F
/** @brief Number of its lamps. */
#define CONTROL_FADER_LAMPS 5
/** @brief Steps of light all lamps have together, three each. */
#define CONTROL_FADER_STEPS (3 * CONTROL_FADER_LAMPS)

/** @brief The parts of a fader. */
enum {
    CONTROL_FADER_AREA = 1, /**< @brief The track with the area that takes the pointer. For aids it is the slider, from 0 to 1. */
    CONTROL_FADER_CAP,      /**< @brief The cap. Its course is the way of the motor. */
    CONTROL_FADER_RING,     /**< @brief The ring around the area, only while it is focused. */
    CONTROL_FADER_BULB,     /**< @brief The first lamp without its light. The others follow, #CONTROL_FADER_LAMPS in all. */
    CONTROL_FADER_LIGHT = CONTROL_FADER_BULB + CONTROL_FADER_LAMPS /**< @brief Light of the first lamp. The others follow. */
};

/** @brief The actions of a fader. */
enum {
    CONTROL_FADER_MOVED = 1 /**< @brief Somebody wants the level in ui_action::value, from 0 to 1. It also comes once more when a
                                 hand lets go, because what came from elsewhere meanwhile gives way to the hand. */
};

/** @brief State of a fader. */
typedef struct {
    control_metal metal; /**< @brief The metal it lies in. #CONTROL_LIGHT by default. */
    float width;         /**< @brief Width of track and lamps together in points, #CONTROL_FADER_NARROWEST or more. */
    float level;         /**< @brief Where its cap stands, from 0, the default, to 1. */
    bool by_hand;        /**< @brief True when the cap goes to a new level at once, false when its motor drives it there, the
                              default. */
    bool snaps;   /**< @brief True while a hand moves it from one step of light to the next, false for hundredths, the default.
                       When it becomes true in the hand, the host reports #UI_PRESS_MOVED at the same place, so that the cap
                       goes to its step at once. */
    bool still;   /**< @brief True for whoever wants less motion. The motor then moves nothing visibly. False by default. */
    bool locked;  /**< @brief True while it cannot be operated. False by default. */
    bool focused; /**< @brief True while the keyboard operates it, which a ring shows. False by default. */
} control_fader;

/**
 * @brief The kind of a fader.
 * @return the kind for ui_view_open()
 */
const ui_kind *control_fader_kind(void);

#endif
