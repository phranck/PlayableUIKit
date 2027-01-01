/**
 * @file block.h
 * @brief A block of a field: a dark head with a name and the words of its keys, and the keys in the row below it.
 *
 * The kind compound_block_kind() takes a ::compound_block as its state. The surface is as wide as all columns of the raster and
 * as high as compound_block_height() tells. Each key lies in a tile of its own, which takes the press as a whole. A row has as
 * many keys as the raster has columns, and what the last one leaves free is one blank tile. Each further row has its own head
 * with words alone. A block without a name and without words is a mere group of keys and has no head.
 *
 * Blocks lie in one #CONTROL_SEAMED_RECESS, with #CONTROL_SEAM between them. While they scroll, the head of a row stays at the
 * top of the opening as long as its keys are in sight, which is what ::compound_block::covered is for.
 *
 * One tile of a block can hold a small display instead of a key, for the value that the keys beside it change. It counts as one
 * of the keys and has a word like them, but nobody can press it.
 *
 * The block answers with #COMPOUND_BLOCK_PRESSED and the place of the key.
 */
#ifndef COMPOUNDS_BLOCK_H
#define COMPOUNDS_BLOCK_H

#include <compounds/key.h>
#include <compounds/raster.h>
#include <displays/display.h>

/** @brief The most keys of a block. */
#define COMPOUND_BLOCK_KEYS 40

/** @brief The members of a block, as ui_member_number() tells them. */
enum {
    COMPOUND_BLOCK_KEY = 1, /**< @brief The first ::compound_key. The others follow, up to #COMPOUND_BLOCK_KEYS. */
    COMPOUND_BLOCK_WORD = COMPOUND_BLOCK_KEY + COMPOUND_BLOCK_KEYS,  /**< @brief The word of the first key, a ::control_label. The
                                                                          others follow. */
    COMPOUND_BLOCK_HEAD = COMPOUND_BLOCK_WORD + COMPOUND_BLOCK_KEYS, /**< @brief The head of the first row, a ::control_tile.
                                                                        Those of the further rows follow. */
    COMPOUND_BLOCK_NAME = COMPOUND_BLOCK_HEAD +
        COMPOUND_BLOCK_KEYS / COMPOUND_LEAST_COLUMNS, /**< @brief The name, a ::control_label. */
    COMPOUND_BLOCK_FREE,                              /**< @brief The blank ::control_tile beside the last keys. */
    COMPOUND_BLOCK_PREVIEW, /**< @brief The ::control_tile below the keys with the preview, where there is no room beside them. */
    COMPOUND_BLOCK_RECESS,  /**< @brief The ::control_recess around the display. Its tile has the number of a key. */
    COMPOUND_BLOCK_SCREEN   /**< @brief The ::display_screen, which has the place for aids. */
};

/** @brief The actions of a block. */
enum {
    COMPOUND_BLOCK_PRESSED = 1 /**< @brief A key was pressed. The value is its place among ::compound_block::keys, from 0. */
};

/** @brief One key of a block. */
typedef struct {
    const char *word;  /**< @brief The word in the head above it in UTF-8 as it is printed, only read during ui_view_update().
                          NULL, the default, or an empty one for none. */
    compound_key key;  /**< @brief The key. The block gives it its metal, its size and its tile. It is a #CONTROL_PICTURE_KEY when
                          it has a ::control_key::picture and a #CONTROL_ROUND one otherwise, whatever its shape says. */
    const char *shown; /**< @brief A short text in UTF-8 on a display, which lies there instead of the key, only read during
                            ui_view_update(). One that is too long runs. NULL for the key, the default. */
} compound_block_key;

/** @brief State of a block. */
typedef struct {
    control_metal metal;            /**< @brief The metal of its tiles. #CONTROL_LIGHT by default. */
    compound_raster raster;         /**< @brief The columns of the field. */
    const char *name;               /**< @brief The name in the head in UTF-8 as it is printed, only read during ui_view_update().
                                         NULL, the default, or an empty one for none. */
    control_type name_type;         /**< @brief How the name is set. Not read without one. */
    control_type word_type;         /**< @brief How the words are set. Not read without any. */
    const compound_block_key *keys; /**< @brief The keys, only read during ui_view_update(). */
    int count; /**< @brief Number of keys, 1 to #COMPOUND_BLOCK_KEYS. Either all or none have a picture, and at most one is a
                    display. */
    display_phosphor phosphor; /**< @brief Color of the light of the display. #DISPLAY_BLUE by default. */
    bool previews;             /**< @brief True when compound_block_preview() is to have a place for what the keys change. False
                                    by default. */
    float covered;             /**< @brief Points of the block that have scrolled out above the opening. 0, the default, or below
                                    while it lies lower. */
} compound_block;

/**
 * @brief The kind of a block.
 * @return the kind for ui_view_open()
 */
const ui_kind *compound_block_kind(void);

/**
 * @brief How high a block is.
 * @param state its state, which can be shown
 * @return the height in points
 */
float compound_block_height(const compound_block *state);

/**
 * @brief Where a host puts a view of its own that shows what the keys change, in the middle of a tile without a key.
 * @param state its state, which can be shown
 * @return the place on the surface, all 0 without ::compound_block::previews
 */
ui_rect compound_block_preview(const compound_block *state);

#endif
