/**
 * @file key.h
 * @brief A key in the metal: square with a round dish, an oval of the toolbar, a round or square cap with a flat face, a flat key
 * in a row, a whole tile, or a picture.
 *
 * The kind control_key_kind() takes a ::control_key as its state. The surface is as large as the key with #CONTROL_KEY_ROOM on
 * every side for its ring, so a host puts the middle of the surface where the key belongs. A key says what it asks for with
 * #CONTROL_KEY_PRESSED and never changes ::control_key::down itself.
 */
#ifndef CONTROLS_KEY_H
#define CONTROLS_KEY_H

#include <controls/metal.h>
#include <ui/picture.h>
#include <ui/view.h>

/** @brief Width and height of a key with a dish in points. */
#define CONTROL_DISH_SIDE 41.0F
/** @brief Radius of the corners of a key with a dish in points. The slot around it has the same as ::control_recess::corner. */
#define CONTROL_DISH_CORNER 4.756F
/** @brief Width of a key of the toolbar in points. */
#define CONTROL_OVAL_WIDTH 72.0F
/** @brief Height of a key of the toolbar in points. */
#define CONTROL_OVAL_HEIGHT 32.0F
/** @brief Width of the hole for a lamp in the middle of an oval, in points. The lamp itself is a part of its own. */
#define CONTROL_OVAL_LAMP_WIDTH 32.0F
/** @brief Height of that hole in points. */
#define CONTROL_OVAL_LAMP_HEIGHT 6.0F
/** @brief Width and height of a round or square cap in points. A wide one is a square one with a size of its own. */
#define CONTROL_CAP_SIDE 48.0F
/** @brief Height of a flat key in points. */
#define CONTROL_FLAT_HEIGHT 44.0F
/** @brief Height of a small flat key in points. One that is not higher slopes less. */
#define CONTROL_SMALL_FLAT_HEIGHT 32.0F
/** @brief Points around a key for its ring. */
#define CONTROL_KEY_ROOM 6.0F

/** @brief The parts of a key. */
enum {
    CONTROL_KEY_CAP = 1, /**< @brief The key itself. It takes the press unless there is a #CONTROL_KEY_REACH. */
    CONTROL_KEY_RING,    /**< @brief The ring around it, only while it is focused. */
    CONTROL_KEY_REACH /**< @brief The area ::control_key::reach, only where it has a width. It has no picture, takes the press and
                           may lie beyond the surface. */
};

/** @brief The actions of a key. */
enum {
    CONTROL_KEY_PRESSED = 1 /**< @brief The host does what the key is for. It has no value. */
};

/** @brief How a key is made. */
typedef enum {
    CONTROL_DISH,       /**< @brief Square with a round dish for the finger. The default. */
    CONTROL_OVAL,       /**< @brief Round at both ends and bulged, with a groove around it and a hole for a long lamp. */
    CONTROL_ROUND,      /**< @brief Round with a flat face, let into the metal with a seam around it. */
    CONTROL_SQUARE,     /**< @brief The same with four corners. It may be wider than high. */
    CONTROL_FLAT,       /**< @brief Low and wide with a narrow slope above and below, in one row with others. */
    CONTROL_TILE_KEY,   /**< @brief A whole tile, see `controls/tile.h`. It is always of the metal. */
    CONTROL_PICTURE_KEY /**< @brief ::control_key::picture in a hole, such as an app icon. Its upper right corner is cut off, so
                             that a lamp has room there. */
} control_key_shape;

/** @brief Color of a key. */
typedef enum {
    CONTROL_GRAY_CAP,          /**< @brief Gray like the metal, but lighter. The default. */
    CONTROL_YELLOW_CAP,        /**< @brief Yellow. */
    CONTROL_RED_CAP,           /**< @brief Red. */
    CONTROL_GREEN_CAP,         /**< @brief Green. */
    CONTROL_AMBER_DISPLAY_CAP, /**< @brief The color of the amber display. */
    CONTROL_BLUE_DISPLAY_CAP,  /**< @brief The color of the blue display. */
    CONTROL_WHITE_DISPLAY_CAP, /**< @brief The color of the white display. */
    CONTROL_ALARM_CAP          /**< @brief A deeper red with white words, for what cannot be undone. */
} control_cap_color;

/** @brief What a key is for. */
typedef enum {
    CONTROL_ACTS,     /**< @brief It does something. The default. */
    CONTROL_SWITCHES, /**< @brief It switches something on and off. */
    CONTROL_CHOOSES   /**< @brief It chooses one of several things, and the keys beside it choose the others. */
} control_key_use;

/** @brief State of a key. */
typedef struct {
    control_metal metal;       /**< @brief The metal it lies in. #CONTROL_LIGHT by default. */
    control_key_shape shape;   /**< @brief How it is made. #CONTROL_DISH by default. */
    control_cap_color color;   /**< @brief Its color. An oval and a tile are always gray, and a picture has its own.
                                  #CONTROL_GRAY_CAP by default. */
    const ui_picture *picture; /**< @brief What a #CONTROL_PICTURE_KEY shows, which needs one. It is only read and stays with the
                                  host for as long as the view shows it. NULL, the default, for every other shape. */
    float width;               /**< @brief Width in points, above 0, such as #CONTROL_DISH_SIDE. */
    float height;              /**< @brief Height in points, above 0. */
    float left_corner;   /**< @brief Radius of both corners at the left end of a #CONTROL_FLAT or #CONTROL_TILE_KEY in points, 0,
                              the default, or more. Every other shape has its own. */
    float right_corner;  /**< @brief The same at the right end. */
    ui_rect reach;       /**< @brief Where a press still belongs to it, such as its whole tile, from the upper left corner of the
                              key. Without a width, the default, only the key itself takes presses. */
    control_key_use use; /**< @brief What it is for, which aids tell. #CONTROL_ACTS by default. */
    bool on;             /**< @brief True while what it switches or chooses is on. Only aids read it, because a lamp or the key
                              itself shows it. False by default. */
    bool down;           /**< @brief True while it stays down by itself, latched or sunk. A press shows it down as well. False by
                              default. */
    bool at_once;        /**< @brief True when it acts as soon as it goes down, false when it is let go, the default. */
    bool locked;         /**< @brief True while it cannot be operated. False by default. */
    bool focused;        /**< @brief True while the keyboard operates it, which a ring shows. False by default. */
} control_key;

/**
 * @brief The kind of a key.
 * @return the kind for ui_view_open()
 */
const ui_kind *control_key_kind(void);

#endif
