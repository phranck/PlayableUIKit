/**
 * @file lamp.h
 * @brief A lamp in the metal: round beside a key, or long within one.
 *
 * The kind control_lamp_kind() takes a ::control_lamp as its state. The surface is as large as the lamp with #CONTROL_LAMP_ROOM
 * on every side for its glow, so a host puts the middle of the surface where the lamp belongs. Nobody can operate a lamp.
 */
#ifndef CONTROLS_LAMP_H
#define CONTROLS_LAMP_H

#include <controls/metal.h>
#include <ui/view.h>

/** @brief White light as 0xRRGGBB. */
#define CONTROL_WHITE_LIGHT 0xF1F4FFU
/** @brief Green light as 0xRRGGBB. */
#define CONTROL_GREEN_LIGHT 0x86F562U
/** @brief Yellow light as 0xRRGGBB. */
#define CONTROL_YELLOW_LIGHT 0xFEE702U
/** @brief Amber light as 0xRRGGBB. */
#define CONTROL_AMBER_LIGHT 0xFFAF01U
/** @brief Red light as 0xRRGGBB. */
#define CONTROL_RED_LIGHT 0xFF4239U
/** @brief Blue light as 0xRRGGBB. */
#define CONTROL_BLUE_LIGHT 0x3A91FFU

/** @brief Diameter of a round lamp in points. */
#define CONTROL_LAMP_SIZE 8.0F
/** @brief Diameter of a round lamp in the face of a cap, in points. */
#define CONTROL_CAP_LAMP_SIZE 10.0F
/** @brief Width of the long lamp above a wide cap in points. */
#define CONTROL_LONG_LAMP_WIDTH 24.0F
/** @brief Height of that lamp in points. */
#define CONTROL_LONG_LAMP_HEIGHT 6.0F
/** @brief Points from the slot of a key up to the middle of the round lamp above it. */
#define CONTROL_LAMP_RISE 7.0F
/** @brief Points around a lamp for its glow. */
#define CONTROL_LAMP_ROOM 12.0F

/** @brief The parts of a lamp. */
enum {
    CONTROL_LAMP_BULB = 1, /**< @brief The lamp without its light. */
    CONTROL_LAMP_LIGHT     /**< @brief Its light. The course says how much of it is seen. */
};

/** @brief What a lamp lies in. */
typedef enum {
    CONTROL_LAMP_IN_PLATE, /**< @brief The plate of the player. The default. */
    CONTROL_LAMP_IN_OVAL,  /**< @brief A key of the toolbar, which has a hole for it. */
    CONTROL_LAMP_IN_CAP,   /**< @brief The face of a round or square cap. The lamp is a small hole in it. */
    CONTROL_LAMP_IN_TILE   /**< @brief A tile around a cap, with the same kind of hole. */
} control_lamp_bed;

/** @brief State of a lamp. */
typedef struct {
    control_metal metal;  /**< @brief The metal it lies in. #CONTROL_LIGHT by default. */
    float width;          /**< @brief Width in points, above 0. A round one has #CONTROL_LAMP_SIZE. */
    float height;         /**< @brief Height in points, above 0. The shorter side decides how round the ends are. */
    uint32_t color;       /**< @brief Its light as 0xRRGGBB, such as #CONTROL_GREEN_LIGHT. */
    float strength;       /**< @brief How strongly it shines, from 0 for a lamp that is out, the default, to 1. */
    control_lamp_bed bed; /**< @brief What it lies in, whose shade it follows. #CONTROL_LAMP_IN_PLATE by default. */
    bool blinks;          /**< @brief True when it goes out and on again once a second while it shines. False by default. */
    bool calm;  /**< @brief True for a blinking lamp that comes and goes softly, once in three seconds. False by default. */
    bool still; /**< @brief True for whoever wants less motion: the lamp shines instead of blinking and changes faster. False by
                     default. */
} control_lamp;

/**
 * @brief The kind of a lamp.
 * @return the kind for ui_view_open()
 */
const ui_kind *control_lamp_kind(void);

#endif
