/**
 * @file form.h
 * @brief A form in a field: a dark head, one tile with labels and the lines somebody writes below them, and the keys that end it.
 *
 * The kind compound_form_kind() takes a ::compound_form as its state. The surface is as wide as all columns of the raster and as
 * high as compound_form_height() tells. The keys stand at the right, one column each, as high as the tile, with their words above
 * them in the head. The labels begin where the round corners of the fields end.
 *
 * The host puts its text fields of the system at the places of the parts #CONTROL_WRITING_FIELD, as `controls/writing.h` says. A
 * line with ::control_writing::active has a red seam.
 */
#ifndef COMPOUNDS_FORM_H
#define COMPOUNDS_FORM_H

#include <compounds/block.h>
#include <controls/writing.h>

/** @brief The most fields of a form. */
#define COMPOUND_FORM_FIELDS 8
/** @brief The most keys that end a form. */
#define COMPOUND_FORM_KEYS 3

/** @brief The members of a form, as ui_member_number() tells them. */
enum {
    COMPOUND_FORM_TILE = 1,                                             /**< @brief The ::control_tile below the fields. */
    COMPOUND_FORM_HEAD,                                                 /**< @brief The head, a ::control_tile. */
    COMPOUND_FORM_NAME,                                                 /**< @brief The name in it, a ::control_label. */
    COMPOUND_FORM_KEY,                                                  /**< @brief The first ::compound_key. Others follow. */
    COMPOUND_FORM_WORD = COMPOUND_FORM_KEY + COMPOUND_FORM_KEYS,        /**< @brief The word of the first key. Others follow. */
    COMPOUND_FORM_LABEL = COMPOUND_FORM_WORD + COMPOUND_FORM_KEYS,      /**< @brief The first label. Others follow. */
    COMPOUND_FORM_RECESS = COMPOUND_FORM_LABEL + COMPOUND_FORM_FIELDS,  /**< @brief The ::control_recess of the first field. */
    COMPOUND_FORM_WRITING = COMPOUND_FORM_RECESS + COMPOUND_FORM_FIELDS /**< @brief The ::control_writing of the first field. */
};

/** @brief The actions of a form. Those of a field begin with the one named here, and its place among the fields is added. */
enum {
    COMPOUND_FORM_PRESSED = 1, /**< @brief A key was pressed. The value is its place among ::compound_form::keys, from 0. */
    COMPOUND_FORM_PLACED,      /**< @brief As #CONTROL_WRITING_PLACED in the first field. */
    COMPOUND_FORM_EXTENDED = COMPOUND_FORM_PLACED + COMPOUND_FORM_FIELDS /**< @brief As #CONTROL_WRITING_EXTENDED there. */
};

/** @brief One field of a form. */
typedef struct {
    const char *label;       /**< @brief What to write in it, in UTF-8 as it is printed, only read during ui_view_update(). */
    control_writing writing; /**< @brief The line. The form gives it its metal and its size. */
} compound_form_field;

/** @brief State of a form. */
typedef struct {
    control_metal metal;    /**< @brief The metal of its tiles. #CONTROL_LIGHT by default. */
    compound_raster raster; /**< @brief The columns of the field. */
    const char *name;       /**< @brief The name in the head in UTF-8 as it is printed, only read during ui_view_update().
                                 NULL, the default, or an empty one for none. */
    control_type name_type; /**< @brief How the name is set. Not read without one. */
    control_type word_type; /**< @brief How the words of the keys and the labels are set. */
    const compound_form_field *fields; /**< @brief The fields from the top, only read during ui_view_update(). */
    int field_count;                   /**< @brief Number of fields, 1 to #COMPOUND_FORM_FIELDS. */
    const compound_block_key *keys;    /**< @brief The keys that end it, only read during ui_view_update(). None is a display, so
                                            ::compound_block_key::shown is not read. */
    int key_count;                     /**< @brief Number of keys, 1 to #COMPOUND_FORM_KEYS. */
    float covered;                     /**< @brief As ::compound_block::covered. */
} compound_form;

/**
 * @brief The kind of a form.
 * @return the kind for ui_view_open()
 */
const ui_kind *compound_form_kind(void);

/**
 * @brief How high a form is.
 * @param state its state, which can be shown
 * @return the height in points
 */
float compound_form_height(const compound_form *state);

#endif
