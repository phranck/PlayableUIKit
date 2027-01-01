/**
 * @file module.h
 * @brief A module: a display with two lines, and where they are asked for a key with its lamp and a motor fader, such as one for
 * each speaker.
 *
 * The kind compound_module_kind() takes a ::compound_module as its state. The surface is ::compound_module::width by
 * #COMPOUND_MODULE_HEIGHT with #COMPOUND_MODULE_ROOM on every side. The height ends at the line the caption of the key stands on,
 * and the fader reaches a little below it.
 *
 * Without a key the display fills the whole module. With one it ends beside it, at the same line as the slot of the key.
 *
 * The module answers with #COMPOUND_MODULE_PRESSED and #COMPOUND_MODULE_MOVED. The host takes both into the next state.
 */
#ifndef COMPOUNDS_MODULE_H
#define COMPOUNDS_MODULE_H

#include <compounds/lamp.h>
#include <controls/fader.h>
#include <controls/key.h>
#include <displays/display.h>
#include <ui/font.h>

/** @brief Usual width of a module in points, from the recess of its display to the slot of its key. */
#define COMPOUND_MODULE_WIDTH 288.0F
/** @brief Height of a module in points. */
#define COMPOUND_MODULE_HEIGHT 71.0F
/** @brief Points around a module for the glow of its lamps, the shadow of its fader and the rings. */
#define COMPOUND_MODULE_ROOM 20.0F
/** @brief How wide the wall of the recess around the display shows, in points. The glass begins that far within the module. */
#define COMPOUND_MODULE_WALL 1.0F
/** @brief Points of metal between the recess of the display and the slot of the key. */
#define COMPOUND_MODULE_GAP 12.0F

/** @brief The members of a module, as ui_member_number() tells them. */
enum {
    COMPOUND_MODULE_RECESS = 1, /**< @brief The ::control_recess around the display. */
    COMPOUND_MODULE_SCREEN,     /**< @brief The ::display_screen, which has the place for aids. */
    COMPOUND_MODULE_SLOT,       /**< @brief The ::control_recess the key lies in. */
    COMPOUND_MODULE_KEY,        /**< @brief The ::control_key. */
    COMPOUND_MODULE_LAMP,       /**< @brief The ::control_lamp above the key. */
    COMPOUND_MODULE_CAPTION,    /**< @brief The ::control_caption below the key. */
    COMPOUND_MODULE_FADER       /**< @brief The ::control_fader. */
};

/** @brief The actions of a module. */
enum {
    COMPOUND_MODULE_PRESSED = 1, /**< @brief The key was pressed. It has no value. */
    COMPOUND_MODULE_MOVED /**< @brief The fader is wanted at the level in ui_action::value, as #CONTROL_FADER_MOVED says. */
};

/** @brief State of a module. Every text is UTF-8 and only read during ui_view_update(). */
typedef struct {
    control_metal metal;       /**< @brief The metal it lies in. #CONTROL_LIGHT by default. */
    display_phosphor phosphor; /**< @brief Color of the light. #DISPLAY_BLUE by default. */
    float width;               /**< @brief Width in points, such as #COMPOUND_MODULE_WIDTH. */
    const char *name;          /**< @brief The first line. One that is too long runs, like the second. */
    const char *detail;        /**< @brief The second line, in smaller letters. An empty one shows nothing. */
    bool lit;                  /**< @brief True while what it stands for is on. Both lines are faint otherwise, the default. */
    bool strong;     /**< @brief True for whoever wants more contrast: faint lines have the usual light then. False by default. */
    bool still;      /**< @brief True for whoever wants less motion, in the lines, the lamp and the fader. False by default. */
    bool has_key;    /**< @brief True when there is a key. False by default. */
    control_key key; /**< @brief The key. The module makes it a #CONTROL_DISH and gives it its metal and its size. */
    compound_lamp lamp;  /**< @brief The lamp above the key. Its ::compound_lamp::still is not read. */
    const char *caption; /**< @brief The word printed below the key, or NULL for none, the default. */
    const ui_font *font; /**< @brief The font of that word, which stays open as long as the view. Not read without one. */
    bool has_fader;      /**< @brief True when there is a fader, which needs a key beside it. False by default. */
    control_fader fader; /**< @brief The fader. The module gives it its metal, its width and its ::control_fader::still. */
} compound_module;

/**
 * @brief The kind of a module.
 * @return the kind for ui_view_open()
 */
const ui_kind *compound_module_kind(void);

/**
 * @brief Height of the display beside a key. It begins #COMPOUND_MODULE_WALL below the upper edge of the module.
 * @return the height of its glass in points
 */
float compound_module_glass_height(void);

#endif
