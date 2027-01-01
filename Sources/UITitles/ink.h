/**
 * @file ink.h
 * @brief Parts the lettering of a word from the ground behind it.
 */
#ifndef TITLE_INK_H
#define TITLE_INK_H

#include "mask.h"

/** @brief The most colors a word is parted into. */
#define TITLE_COLORS 5
/** @brief The most of them that are ink at the same time. */
#define TITLE_INKS 2
/** @brief The most ways to part a word. */
#define TITLE_WAYS 33

/** @brief One way to part ink and ground. */
typedef struct {
    title_mask mask;         /**< @brief The ink. */
    title_box place;         /**< @brief Where the ink lies in the word that was cut out. Turning the mask does not change it. */
    ui_lab inks[TITLE_INKS]; /**< @brief The colors that count as ink. */
    int ink_count;           /**< @brief Number of these colors. */
} title_ink;

/**
 * @brief Finds the ways to part ink and ground of a word by color.
 * @param crop   the word
 * @param within whether everything above and below the place of the word is ground, which cuts the letters off from a picture of
 *               the same color that they touch
 * @param ways   receives them. title_mask_close() releases each mask
 * @return the number of ways, 0 also where memory runs out
 */
int title_ink_ways(const title_crop *crop, bool within, title_ink ways[TITLE_WAYS]);

#endif
