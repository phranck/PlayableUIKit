/**
 * @file mask.h
 * @brief Pictures of ink, and words cut out of a cover.
 */
#ifndef TITLE_MASK_H
#define TITLE_MASK_H

#include <kit/color.h>
#include <titles/titles.h>

/** @brief Height a word is brought to, from the upper to the lower edge of its place. */
#define TITLE_HIGH 96
/** @brief From this value on a pixel of a mask counts as ink. */
#define TITLE_INK 111

/** @brief A part of a picture in pixels. */
typedef struct {
    int left;   /**< @brief First column. */
    int top;    /**< @brief First row. */
    int right;  /**< @brief The column behind the last one. */
    int bottom; /**< @brief The row behind the last one. */
} title_box;

/** @brief A picture that says how much of each pixel is ink. */
typedef struct {
    uint8_t *ink; /**< @brief 0 for the ground to 255 for ink, row by row, or NULL. */
    int width;    /**< @brief Pixels in a row. */
    int height;   /**< @brief Number of rows. */
} title_mask;

/** @brief A word cut out of a cover, standing upright, with some room around it. */
typedef struct {
    ui_lab *colors; /**< @brief Its colors, row by row. */
    int width;      /**< @brief Pixels in a row. */
    int height;     /**< @brief Number of rows. */
    title_box word; /**< @brief Where the reader saw the word. */
} title_crop;

/**
 * @brief Makes an empty mask.
 * @param mask   receives the mask
 * @param width  pixels in a row, at least 1
 * @param height number of rows, at least 1
 * @return false when memory runs out. The mask has no ink then
 */
bool title_mask_open(title_mask *mask, int width, int height);

/**
 * @brief Releases a mask.
 * @param mask the mask, which has no ink afterwards
 */
void title_mask_close(title_mask *mask);

/**
 * @brief Copies the ink of a part of a mask, without the empty edges around it.
 * @param mask the mask
 * @param box  the part. It receives where the copy lies in `mask`
 * @param part receives the copy
 * @return false when there is too little ink for a word or memory runs out. `part` has no ink then
 */
bool title_mask_trim(const title_mask *mask, title_box *box, title_mask *part);

/**
 * @brief Turns a mask around its middle and removes the empty edges.
 * @param mask    the mask
 * @param degrees the angle, against the clock
 * @param turned  receives the turned copy
 * @return false as in title_mask_trim()
 */
bool title_mask_turn(const title_mask *mask, float degrees, title_mask *turned);

/**
 * @brief Cuts a word out of a cover.
 * @param crop    receives the word
 * @param picture the cover
 * @param corners the corners of the word as in title_word
 * @return false when the word is too small or too long, its corners make no quadrangle, or memory runs out
 */
bool title_crop_open(title_crop *crop, const title_picture *picture, const float corners[TITLE_CORNERS]);

/**
 * @brief Releases a word.
 * @param crop the word, which has no colors afterwards
 */
void title_crop_close(title_crop *crop);

/**
 * @brief Height of a word on its cover.
 * @param picture the cover
 * @param corners the corners of the word
 * @return the height in pixels
 */
float title_word_height(const title_picture *picture, const float corners[TITLE_CORNERS]);

#endif
