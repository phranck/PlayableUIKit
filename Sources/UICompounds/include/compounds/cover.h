/**
 * @file cover.h
 * @brief The cover of a podcast in the metal: its picture or its initial, in a slot and under glass.
 *
 * The kind compound_cover_kind() takes a ::compound_cover as its state. The surface has #COMPOUND_COVER_ROOM on every side for
 * the wall of the slot. Nobody can operate it, as the glass over it says.
 */
#ifndef COMPOUNDS_COVER_H
#define COMPOUNDS_COVER_H

#include <controls/glass.h>
#include <controls/metal.h>
#include <controls/recess.h>
#include <displays/initial.h>
#include <ui/picture.h>

/** @brief Points around the picture. */
#define COMPOUND_COVER_ROOM CONTROL_RECESS_ROOM

/** @brief The members of a cover, whose parts `ui/member.h` names. */
enum {
    COMPOUND_COVER_SLOT = 1, /**< @brief The ::control_recess. */
    COMPOUND_COVER_PICTURE,  /**< @brief The ::control_picture, where there is a picture. */
    COMPOUND_COVER_INITIAL,  /**< @brief The ::display_initial, where there is none. */
    COMPOUND_COVER_GLASS     /**< @brief The ::control_glass. */
};

/** @brief State of a cover. */
typedef struct {
    control_metal metal;         /**< @brief The metal it lies in. #CONTROL_LIGHT by default. */
    const ui_picture *picture;   /**< @brief The picture, which stays open as long as the view, or NULL for the initial. */
    const char *initial;         /**< @brief The letter without a picture, as ::display_initial has it. Not read with one. */
    display_phosphor phosphor;   /**< @brief Color of the initial. #DISPLAY_BLUE by default. */
    float side;                  /**< @brief Width and height of the picture in points, above 0. */
    float corner;                /**< @brief Radius of its corners in points, 0, the default, or more. */
    control_glass_arrows arrows; /**< @brief What the sign on it offers. #CONTROL_GLASS_LARGER by default. */
    bool pointed; /**< @brief True while a pointer or the keyboard is on it, which shows the sign. False by default. */
    bool still;   /**< @brief True for whoever wants less motion. False by default. */
} compound_cover;

/**
 * @brief The kind of a cover.
 * @return the kind for ui_view_open()
 */
const ui_kind *compound_cover_kind(void);

#endif
