/**
 * @file label.h
 * @brief Words in a font of the host, in one line that ends in an ellipsis or in as many lines as they need.
 *
 * The kind control_label_kind() takes a ::control_label as its state. The surface is as wide as ::control_label::width and as
 * high as control_label_height() tells. A label has a clear ground, so it lies on whatever is behind it.
 *
 * Characters that the font lacks come from the host through ::ui_letters, as long as the label has one line. In more lines they
 * are left out.
 */
#ifndef CONTROLS_LABEL_H
#define CONTROLS_LABEL_H

#include <controls/ink.h>
#include <ui/font.h>
#include <ui/view.h>

/** @brief The part of a label. */
enum {
    CONTROL_LABEL_WORDS = 1 /**< @brief The words themselves. */
};

/** @brief Where the lines of a label stand. */
typedef enum {
    CONTROL_LEFT,   /**< @brief At the left edge. The default. */
    CONTROL_CENTER, /**< @brief In the middle. */
    CONTROL_RIGHT   /**< @brief At the right edge. Only for a label with one line. */
} control_side;

/** @brief The lowest line of words in points. */
#define CONTROL_LEAST_LINE 1.0F

/** @brief Font, size and spacing of words. */
typedef struct {
    const ui_font *font; /**< @brief The font, which stays open as long as the view. */
    float size;          /**< @brief Size of the letters in points, above 0. */
    float line;          /**< @brief Height of a line in points, #CONTROL_LEAST_LINE or more. */
    float spacing;       /**< @brief Additional room between two letters in points. 0 by default. */
} control_type;

/** @brief State of a label. */
typedef struct {
    control_metal metal;   /**< @brief The metal it belongs to. #CONTROL_LIGHT by default. */
    control_ink ink;       /**< @brief What it stands on. #CONTROL_PRINT_INK by default. */
    control_cap_color cap; /**< @brief Color of the key below a #CONTROL_CAP_INK. #CONTROL_GRAY_CAP by default. */
    control_type type;     /**< @brief How it is set. */
    const char *text;      /**< @brief The words in UTF-8, only read during ui_view_update(). At least one character. */
    float width;           /**< @brief Room for a line in points, above 0. */
    control_side side;     /**< @brief Where its lines stand. #CONTROL_LEFT by default. */
    bool wraps;            /**< @brief True for as many lines as it needs, false for one that ends in an ellipsis, the default. */
    bool dimmed;           /**< @brief True for a control that cannot be operated. False by default. */
    bool spoken;           /**< @brief True when aids read it. False by default, because the key beside it has the same name. */
} control_label;

/**
 * @brief The kind of a label.
 * @return the kind for ui_view_open()
 */
const ui_kind *control_label_kind(void);

/**
 * @brief How high a label is.
 * @param state its state
 * @return the height in points, #CONTROL_LEAST_LINE without a font or a text
 */
float control_label_height(const control_label *state);

/**
 * @brief How wide its words are in one line, for whoever puts something beside them. ::control_label::width is not read.
 *
 * Nobody knows the width of characters the font lacks before the host draws them. Words with such ones take all the room they
 * get.
 *
 * @param state its state
 * @return the width in whole points, at least 1, which also comes back without a font or a text, and #UI_LONGEST when the font
 *         lacks a character
 */
float control_label_width(const control_label *state);

#endif
