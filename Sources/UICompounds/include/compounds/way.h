/**
 * @file way.h
 * @brief A way to another page: one tile across a field, with a name, what is set there, and an arrow or a lamp at its end.
 *
 * The kind compound_way_kind() takes a ::compound_way as its state. The surface is as wide as ::compound_way::width and as high
 * as compound_way_height() tells, and the whole of it takes the press. At the left is the picture, where there is one, then the
 * name with a second line below it, and at the right the note and what the way ends in. A name and a note that do not fit
 * together end in an ellipsis, and the note keeps a third of the room.
 *
 * A way whose page opens beside the list ends in a lamp, which shines while that page is open. Every other one ends in a sign.
 *
 * The way answers with #CONTROL_KEY_PRESSED.
 */
#ifndef COMPOUNDS_WAY_H
#define COMPOUNDS_WAY_H

#include <compounds/lamp.h>
#include <controls/label.h>
#include <controls/sign.h>

/** @brief The members of a way, as ui_member_number() tells them. */
enum {
    COMPOUND_WAY_TILE = 1, /**< @brief The ::control_key, a #CONTROL_TILE_KEY, which has the place for aids. */
    COMPOUND_WAY_PICTURE,  /**< @brief The ::control_picture. */
    COMPOUND_WAY_NAME,     /**< @brief The ::control_label with the name. */
    COMPOUND_WAY_LINE,     /**< @brief The ::control_label below it. */
    COMPOUND_WAY_NOTE,     /**< @brief The ::control_label with the note. */
    COMPOUND_WAY_LAMP,     /**< @brief The ::control_lamp. */
    COMPOUND_WAY_SIGN      /**< @brief The ::control_drawing. */
};

/** @brief State of a way. Every text is UTF-8 and only read during ui_view_update(). */
typedef struct {
    control_metal metal;       /**< @brief The metal of its tile. #CONTROL_LIGHT by default. */
    float width;               /**< @brief Width in points, that of all columns of the field. */
    const ui_picture *picture; /**< @brief The picture before the name, or NULL for none, the default. It stays open as long as
                                  the view. */
    const char *name;          /**< @brief Where the way leads. */
    control_type name_type;    /**< @brief How the name is set. */
    const char *line;          /**< @brief A second line below the name, or NULL for none, the default. */
    control_type line_type;    /**< @brief How that line is set. Not read without one. */
    const char *note;          /**< @brief What is set on that page, or NULL for none, the default. */
    control_type note_type;    /**< @brief How the note is set. Not read without one. */
    compound_lamp lamp;        /**< @brief The lamp at the end. None by default. */
    control_outline sign;      /**< @brief The sign at the end, only without a lamp. None without a ::control_outline::path, the
                                    default. */
    bool open;    /**< @brief True while its page is open beside it. Only aids read it, because the lamp shows it. Not
                       read without one. False by default. */
    bool locked;  /**< @brief True while nobody can go there. False by default. */
    bool focused; /**< @brief True while the keyboard operates it. False by default. */
} compound_way;

/**
 * @brief The kind of a way.
 * @return the kind for ui_view_open()
 */
const ui_kind *compound_way_kind(void);

/**
 * @brief How high a way is.
 * @param state its state, which can be shown
 * @return the height in points, more than #COMPOUND_WAY_HEIGHT with a picture or a second line
 */
float compound_way_height(const compound_way *state);

#endif
