/**
 * @file caption.h
 * @brief What is printed on the metal below a key: a word in a font of the host, or a plus or minus sign.
 *
 * The kind control_caption_kind() takes a ::control_caption as its state. The surface is as wide as the print, which
 * ui_part::place of its only part tells, and #CONTROL_CAPTION_HEIGHT high. The letters stand #CONTROL_CAPTION_BASE below its
 * upper edge. The width is always an odd number of whole points like that of a key, so a caption begins on a whole point below
 * one.
 *
 * Aids pass a caption over, because the key above it has the same name already.
 */
#ifndef CONTROLS_CAPTION_H
#define CONTROLS_CAPTION_H

#include <controls/metal.h>
#include <ui/font.h>
#include <ui/view.h>

/** @brief Height of a caption in points. */
#define CONTROL_CAPTION_HEIGHT 15.0F
/** @brief Distance from its upper edge to the line its letters stand on, in points. */
#define CONTROL_CAPTION_BASE 11.0F
/** @brief Points from the slot of a key down to the line the caption below it stands on. */
#define CONTROL_CAPTION_DROP 15.0F
/** @brief The most bytes of a caption in UTF-8, with a closing zero. A longer one ends after the last whole character. */
#define CONTROL_CAPTION_BYTES 96

/** @brief The part of a caption. */
enum {
    CONTROL_CAPTION_PRINT = 1 /**< @brief The print itself. */
};

/** @brief A sign instead of a word. */
typedef enum {
    CONTROL_NO_SIGN,    /**< @brief The caption is a word. The default. */
    CONTROL_MINUS_SIGN, /**< @brief A minus, as high as the middle of the capital letters. */
    CONTROL_PLUS_SIGN   /**< @brief A plus at the same place. */
} control_sign;

/** @brief State of a caption. */
typedef struct {
    control_metal metal; /**< @brief The metal it is printed on. #CONTROL_LIGHT by default. */
    control_sign sign;   /**< @brief Which sign it is. #CONTROL_NO_SIGN by default. */
    const ui_font *font; /**< @brief The font of a word, which stays open as long as the view. Not read for a sign. */
    const char *text;    /**< @brief The word in UTF-8, only read during ui_view_update(). It needs a character the font has. Not
                              read for a sign. */
} control_caption;

/**
 * @brief The kind of a caption.
 * @return the kind for ui_view_open()
 */
const ui_kind *control_caption_kind(void);

/**
 * @brief How wide a caption is, for whoever centers it below a key.
 * @param state its state
 * @return an odd number of whole points, 0 where there is nothing to print
 */
float control_caption_width(const control_caption *state);

#endif
