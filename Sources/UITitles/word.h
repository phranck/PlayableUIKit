/**
 * @file word.h
 * @brief A word of the title as it stands on the cover: where it was read, its ink, and how close each font comes to it.
 */
#ifndef TITLE_WORD_H
#define TITLE_WORD_H

#include "faces.h"
#include "ink.h"

/** @brief The most ways to write a word that are compared. */
#define TITLE_SPELLINGS 5

/** @brief A word that was read on the cover and belongs to the title. */
typedef struct {
    int from;                     /**< @brief Place of its first character in the title. */
    int behind;                   /**< @brief The place behind its last one. */
    float cost;                   /**< @brief How many of its letters were misread, see title_place(). */
    float confidence;             /**< @brief How sure the reader is. */
    float corners[TITLE_CORNERS]; /**< @brief Its corners as in title_word. */
    float height;                 /**< @brief Its height in pixels of the cover. */
    uint32_t read[TITLE_WORD];    /**< @brief The characters as they were read. */
    bool has_read;                /**< @brief Whether there are as many of them as in the title, so that they tell the case. */
} title_sight;

/** @brief The ways a word may be written on a cover. They differ in capitals and small letters only. */
typedef struct {
    uint32_t words[TITLE_SPELLINGS][TITLE_WORD]; /**< @brief The words. */
    int count;                                   /**< @brief Number of ways. */
    int length;                                  /**< @brief Characters of each. */
    float costs[TITLE_SPELLINGS];                /**< @brief What it costs to believe in each, by what the reader saw. */
} title_spellings;

/** @brief A word with its ink and what the comparison found. */
typedef struct {
    title_sight sight;                /**< @brief Where it was read. */
    title_spellings spellings;        /**< @brief How it may be written. */
    title_crop crop;                  /**< @brief The word cut out of the cover. */
    title_ink ink;                    /**< @brief Its ink. */
    float clear;                      /**< @brief How far the ink is from lettering, less being better. */
    float scores[TITLE_FONTS + 1];    /**< @brief The difference to each font. */
    int spelling_of[TITLE_FONTS + 1]; /**< @brief The way of writing that fits each font best. */
} title_record;

/**
 * @brief Whether a character of a title is a letter or a digit.
 * @param text  the title
 * @param place place of the character
 * @return false for spaces and signs
 */
bool title_is_letter(const title_text *text, int place);

/**
 * @brief Whether a part of a title begins or ends in the middle of a word.
 * @param text   the title
 * @param from   place of the first character of the part
 * @param behind place behind its last one
 * @return true when a word is cut
 */
bool title_cuts_word(const title_text *text, int from, int behind);

/**
 * @brief Cuts a word out of the cover and finds its ink.
 * @param record  receives the word. title_record_close() releases it, whatever the result is
 * @param text    the title
 * @param picture the cover
 * @param sight   where the word was read
 * @param fonts   the fonts, whose guides tell which ink looks like letters
 * @return false when no lettering was found
 */
bool title_record_open(title_record *record, const title_text *text, const title_picture *picture, const title_sight *sight,
                       title_fonts *fonts);

/**
 * @brief Releases a word.
 * @param record the word
 */
void title_record_close(title_record *record);

/**
 * @brief Compares a word with fonts.
 * @param record the word. It receives the scores
 * @param fonts  the fonts
 * @param grade  how exactly
 * @param wanted for each number whether its font is compared. The others get #TITLE_FAR
 */
void title_record_compare(title_record *record, title_fonts *fonts, title_grade grade, const bool wanted[TITLE_FONTS + 1]);

/**
 * @brief The font that comes closest to a word.
 * @param record the word
 * @return its number
 */
int title_record_best(const title_record *record);

/**
 * @brief How unevenly the letters of a word follow each other. A typewriter gives all of them the same width, and nothing else on
 * a cover does.
 * @param record the word with its scores
 * @param fonts  the fonts, of which the closest one tells where the letters are
 * @return how far the letters are from their places in an even row, as a multiple of how far they would be in a usual font. It is
 *         about 0 for a typewriter and 1 for other lettering, and #TITLE_FAR for a word whose letters are about equally wide
 * anyway
 */
float title_record_unevenness(const title_record *record, title_fonts *fonts);

/**
 * @brief Takes the color of every letter of a word from the cover.
 * @param record the word
 * @param fonts  the fonts, of which the closest one tells where the letters are
 * @param colors receives a color for each character
 * @param known  receives whether that character has one
 */
void title_record_colors(const title_record *record, title_fonts *fonts, ui_lab colors[TITLE_WORD], bool known[TITLE_WORD]);

#endif
