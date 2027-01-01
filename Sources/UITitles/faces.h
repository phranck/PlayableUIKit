/**
 * @file faces.h
 * @brief Compares the ink of a word with the same word in a font, letter by letter.
 */
#ifndef TITLE_FACES_H
#define TITLE_FACES_H

#include "mask.h"
#include <kit/text.h>

/** @brief The difference that stands for a word that cannot be compared. */
#define TITLE_FAR 9.0F

/** @brief How exactly a word is compared. */
typedef enum {
    TITLE_COARSE, /**< @brief In small letters, about eight times as fast. It tells which fonts are worth a closer look. */
    TITLE_FINE,   /**< @brief In letters nearly as large as those of the word. */
    TITLE_GRADES  /**< @brief Number of grades. */
} title_grade;

/** @brief Pictures of the letters of a font in one size. */
typedef struct {
    uint32_t *characters; /**< @brief The characters that were asked for. */
    ui_glyph *glyphs;     /**< @brief Their pictures. */
    bool *present;        /**< @brief Whether the font has them. */
    int count;            /**< @brief Number of characters. */
    int room;             /**< @brief Number of characters there is memory for. */
} title_cache;

/** @brief A font to compare with. */
typedef struct {
    ui_font *font;                    /**< @brief The font, or NULL for a number without one. */
    title_kind kind;                  /**< @brief Its kind. */
    bool guide;                       /**< @brief Whether it helps to find the ink. */
    bool even;                        /**< @brief Whether all of its letters have the same width, as those of a typewriter. */
    title_cache caches[TITLE_GRADES]; /**< @brief Its letters in the size of each grade. */
} title_face;

struct title_fonts {
    title_face faces[TITLE_FONTS + 1]; /**< @brief The fonts by their number. The first place stays empty. */
};

/** @brief Where a letter of a word lies in its mask. */
typedef struct {
    float from;   /**< @brief Its left edge as a share of the width, a little below 0 for a letter that begins before the ink. */
    float to;     /**< @brief Its right edge. */
    bool has_ink; /**< @brief Whether it has a place at all. A space has none. */
} title_span;

/** @brief The highest word that is compared, in pixels. */
#define TITLE_HIGHEST 240

/** @brief Ink in all sizes in which it was compared. Many fonts are equally high, so each size is made once. */
typedef struct {
    const title_mask *mask;            /**< @brief The ink, which has to stay as long as this. */
    uint8_t *sizes[TITLE_HIGHEST + 1]; /**< @brief The ink by its height, or NULL where nobody asked for that. */
} title_scaled;

/**
 * @brief Prepares ink for comparisons.
 * @param mask the ink
 * @return the ink without any other size, which title_scaled_close() releases
 */
title_scaled title_scaled_open(const title_mask *mask);

/**
 * @brief Releases all sizes, but not the ink itself.
 * @param scaled the sizes
 */
void title_scaled_close(title_scaled *scaled);

/**
 * @brief Compares ink with a word in a font. How far apart the letters are and how high they are counts little, because a cover
 * may set them as it likes.
 * @param face   the font
 * @param grade  how exactly
 * @param ink    the ink, which receives the sizes it is compared in
 * @param word   the characters of the word
 * @param length their number, at most #TITLE_WORD
 * @param spans  receives the places of the letters, or NULL
 * @return 0 for the same shape, more for others, #TITLE_FAR when the font lacks a letter or the proportions are impossible
 */
float title_compare(title_face *face, title_grade grade, title_scaled *ink, const uint32_t *word, int length, title_span *spans);

/**
 * @brief Tells where the letters of a word would be in a font that is spaced to be as wide as ink.
 * @param face    the font
 * @param mask    the ink
 * @param word    the characters of the word
 * @param length  their number, at most #TITLE_WORD
 * @param middles receives the middle of each letter in pixels from the start of the word, below 0 for a character without ink
 * @return false when the font lacks a letter
 */
bool title_letter_middles(title_face *face, const title_mask *mask, const uint32_t *word, int length, float middles[TITLE_WORD]);

#endif
