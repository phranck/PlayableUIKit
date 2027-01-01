/**
 * @file head.h
 * @brief The dark head above a row of a field: the name of what lies below it, and the word of each column right above it.
 */
#ifndef HEAD_H
#define HEAD_H

#include <compounds/block.h>
#include <kit/members.h>

/** @brief A head. */
typedef struct {
    control_metal metal;           /**< @brief The metal of the field. */
    const compound_raster *raster; /**< @brief The columns of the field. */
    const char *name;              /**< @brief The name. NULL or an empty one for none. */
    control_type name_type;        /**< @brief How the name is set. */
    const char *const *words;      /**< @brief The words, or NULL when no column has one. Each may be NULL or empty. */
    control_type word_type;        /**< @brief How the words are set. */
    int from;                      /**< @brief The column of the first word, from 0. */
    int count;                     /**< @brief Number of words. */
} compound_head;

/** @brief The numbers of the members of a head. */
typedef struct {
    uint32_t tile;  /**< @brief Number of its ::control_tile. */
    uint32_t name;  /**< @brief Number of the ::control_label with its name. */
    uint32_t words; /**< @brief Number of the ::control_label with its first word. The others follow. */
} compound_head_numbers;

/**
 * @brief Whether a key of a row has a word in the head.
 * @param keys  the keys
 * @param count number of them
 * @return true when at least one has
 */
bool compound_is_worded(const compound_block_key *keys, int count);

/**
 * @brief How high a head is.
 * @param name   its name, or NULL
 * @param worded whether it has words
 * @return the height in points, 0 for one that has neither and is therefore not there
 */
float compound_head_height(const char *name, bool worded);

/**
 * @brief How far below the beginning of a head its row begins.
 * @param height height of the head in points
 * @return the points with the seam below the head, 0 for a head that is not there
 */
float compound_below_head(float height);

/**
 * @brief Adds a head in front of all members so far.
 *
 * It lies at the upper edge of its row, or at the upper edge of the opening once its row has scrolled past that. There it stays
 * until the end of the row pushes it away, because the words of the keys below stand in it.
 *
 * @param gathering the arrangement
 * @param head      the head, with a name, words or both
 * @param numbers   the numbers of its members
 * @param top       where its row begins in points
 * @param bottom    where its row ends
 * @param covered   where the opening begins, on the surface of the component
 */
void compound_add_head(ui_gathering *gathering, const compound_head *head, compound_head_numbers numbers, float top, float bottom,
                       float covered);

#endif
