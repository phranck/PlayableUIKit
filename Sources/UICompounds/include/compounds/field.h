/**
 * @file field.h
 * @brief The field of tiles a page consists of: blocks of keys, ways to other pages and forms, one below the other.
 *
 * The kind compound_field_kind() takes a ::compound_field as its state. The surface is as wide as all columns of the raster and
 * as high as compound_field_height() tells, which may be higher than the screen. The host then shows a piece of it in an opening
 * and scrolls the surface with the means of its system. It says in ::compound_field::covered how far that went, so the heads of
 * the rows stay at the top of the opening.
 *
 * Behind the opening the host puts one #CONTROL_SEAMED_RECESS of the size of the opening. It does not scroll, and its dark ground
 * shows between the tiles.
 *
 * A longer text is no tile. It lies alone on its page, as a ::control_prose in a #CONTROL_READING_RECESS.
 *
 * The number of a member is the place of its item plus 1. The name of an action holds the same number, so ui_member_number()
 * tells the item and ui_member_part() the action, as the header of the item names it.
 */
#ifndef COMPOUNDS_FIELD_H
#define COMPOUNDS_FIELD_H

#include <compounds/block.h>
#include <compounds/form.h>
#include <compounds/way.h>
#include <ui/geometry.h>
#include <ui/member.h>

/** @brief The most items of a field. */
#define COMPOUND_FIELD_ITEMS 40
/** @brief The most parts of all items together, which is enough for four of the largest blocks. A field with more is refused. */
#define COMPOUND_FIELD_PARTS 1600

/** @brief One item of a field. Exactly one of its pointers is set. What they point to is only read during ui_view_update(). */
typedef struct {
    const compound_block *block; /**< @brief A block of keys. The field gives it its metal, its raster and what is covered. */
    const compound_way *way;     /**< @brief A way to another page. The field gives it its metal and its width. */
    const compound_form *form;   /**< @brief A form. The field gives it the same as a block. */
} compound_field_item;

/** @brief State of a field. */
typedef struct {
    control_metal metal;              /**< @brief The metal of all tiles. #CONTROL_LIGHT by default. */
    compound_raster raster;           /**< @brief Its columns. */
    const compound_field_item *items; /**< @brief The items from the top, only read during ui_view_update(). */
    int count;                        /**< @brief Number of items, 1 to #COMPOUND_FIELD_ITEMS. */
    float covered; /**< @brief Points of the field that have scrolled out above the opening. 0 by default, and below
                        while the field is pulled down. */
} compound_field;

/**
 * @brief The kind of a field.
 * @return the kind for ui_view_open()
 */
const ui_kind *compound_field_kind(void);

/**
 * @brief How high a field is.
 * @param state its state, which can be shown
 * @return the height in points
 */
float compound_field_height(const compound_field *state);

/**
 * @brief Where an item begins, for a host that scrolls to it.
 * @param state the state, which can be shown
 * @param index place of the item, 0 to below ::compound_field::count
 * @return its upper edge on the surface in points
 */
float compound_field_top(const compound_field *state, int index);

/**
 * @brief Where a host puts a view of its own that shows what the keys of a block change.
 * @param state the state, which can be shown
 * @param index place of the block among the items
 * @return the place on the surface, all 0 for an item without such a place
 */
ui_rect compound_field_preview(const compound_field *state, int index);

#endif
