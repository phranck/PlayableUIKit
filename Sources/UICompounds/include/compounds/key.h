/**
 * @file key.h
 * @brief A finished key: with a lamp, a sign or a word on it, and with the tile it lies in.
 *
 * The kind compound_key_kind() takes a ::compound_key as its state. What is on the key lies side by side in its middle: first the
 * lamp, then the sign, then the small picture, then the word. With a tile the surface is exactly as large as the tile, the key
 * lies in its middle, and the whole tile takes the press. Without one the surface is that of the ::control_key. A word that is
 * too long ends in an ellipsis, and a key without any room for its word cannot be shown.
 *
 * In a tile the lamp can lie in the metal at the upper right instead of on the key, so that a small picture such as a flag has
 * the cap for itself.
 *
 * A #CONTROL_PICTURE_KEY has no sign, no small picture and no word. Its lamp lies in the metal at the upper right, where its
 * corner is cut off.
 *
 * The key answers with #CONTROL_KEY_PRESSED. The host changes ::control_key::on and ::compound_lamp::strength at once, but the
 * lamp goes out only when the key comes up again.
 */
#ifndef COMPOUNDS_KEY_H
#define COMPOUNDS_KEY_H

#include <compounds/lamp.h>
#include <controls/key.h>
#include <controls/label.h>
#include <controls/sign.h>

/** @brief Width of a small picture on a key in points. */
#define COMPOUND_FLAG_WIDTH 24.0F
/** @brief Its height in points. */
#define COMPOUND_FLAG_HEIGHT 17.0F

/** @brief The members of a key, as ui_member_number() tells them. */
enum {
    COMPOUND_KEY_TILE = 1, /**< @brief The ::control_tile it lies in. */
    COMPOUND_KEY_CAP,      /**< @brief The ::control_key itself, which has the place for aids. */
    COMPOUND_KEY_LAMP,     /**< @brief The ::control_lamp. */
    COMPOUND_KEY_SIGN,     /**< @brief The ::control_drawing. */
    COMPOUND_KEY_WORD,     /**< @brief The ::control_label. */
    COMPOUND_KEY_FLAG      /**< @brief The small ::control_picture. */
};

/** @brief State of a finished key. */
typedef struct {
    control_key key;        /**< @brief The key itself. Its ::control_key::reach is that of the tile and not read. */
    float tile_width;       /**< @brief Width of the tile it lies in, in points. 0 for none, the default. */
    float tile_height;      /**< @brief Height of that tile. */
    compound_lamp lamp;     /**< @brief The lamp on it. None by default. */
    bool lamp_in_corner;    /**< @brief True for a lamp at the upper right of the tile instead of on the key. Only with a tile. A
                                 #CONTROL_PICTURE_KEY does not read it. False by default. */
    const ui_picture *flag; /**< @brief A small picture let into the cap, such as a flag, which stays open as long as the view.
                                 NULL for none, the default. */
    control_outline sign;   /**< @brief The sign on it. None without a ::control_outline::path, the default. */
    const char *word;       /**< @brief The word on it in UTF-8, only read during ui_view_update(). NULL, the default, or an empty
                                 one for none. */
    control_type type;      /**< @brief How the word is set. Not read without a word. */
} compound_key;

/**
 * @brief The kind of a finished key.
 * @return the kind for ui_view_open()
 */
const ui_kind *compound_key_kind(void);

#endif
