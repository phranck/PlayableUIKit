/**
 * @file titles.h
 * @brief Finds out how a title is written on a cover: the font, the case and the color of every letter.
 *
 * A host reads the words on the cover with the help of its system and passes each of them on with its place. The library cuts
 * them out, parts their ink from the ground and compares it with the same word in every font it was given.
 *
 * ```c
 * title_fonts *fonts = title_fonts_open();
 * title_fonts_add(fonts, 1, data, size, TITLE_KIND_USUAL, true);
 *
 * title_search *search = title_search_open(&text, &picture);
 * title_search_add(search, &word);
 * title_search_finish(search, fonts, letters);
 * title_search_close(search);
 * ```
 *
 * One thread at a time uses the same fonts or the same search.
 */
#ifndef TITLES_TITLES_H
#define TITLES_TITLES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/** @brief The most characters of a title that are looked at. */
#define TITLE_LETTERS 240
/** @brief The most letters and digits of a title, which can be more than its characters, because some become two. */
#define TITLE_PLAIN (2 * TITLE_LETTERS)
/** @brief The most characters of a word on a cover. */
#define TITLE_WORD 48
/** @brief The highest number of a font. */
#define TITLE_FONTS 127
/** @brief Bytes per pixel of a cover: red, green, blue and one that is not read. */
#define TITLE_PIXEL_BYTES 4
/** @brief Values of the corners of a word: x and y of each. */
#define TITLE_CORNERS 8

/** @brief What kind of font it is. */
typedef enum {
    TITLE_KIND_USUAL, /**< @brief One with separate letters. */
    TITLE_KIND_SCRIPT /**< @brief One like handwriting. Lettering of this kind differs more from one cover to the next, so such a
                           font may be further away, as long as all usual ones are even further. */
} title_kind;

/** @brief The fonts lettering is compared with. */
typedef struct title_fonts title_fonts;

/** @brief The search for one title on one cover. */
typedef struct title_search title_search;

/** @brief A title as a list of characters in UTF-32. All lists stay owned by the caller until the search is closed. */
typedef struct {
    const uint32_t *written; /**< @brief The characters of the title. */
    const uint32_t *upper;   /**< @brief Each of them as a capital, or itself where that takes more than one character. */
    const uint32_t *lower;   /**< @brief The same as a small letter. */
    int length;              /**< @brief Number of characters, at most #TITLE_LETTERS. */
    const uint32_t *plain;   /**< @brief Its letters and digits alone, small and without accents. */
    const int *places;       /**< @brief For each of those the place of its character in `written`, in rising order. */
    int plain_length;        /**< @brief Number of letters and digits, at most #TITLE_PLAIN. */
} title_text;

/** @brief A cover without padding between its rows. It stays owned by the caller until the search is closed. */
typedef struct {
    const uint8_t *pixels; /**< @brief Red, green, blue and an unused byte in sRGB, from the upper left corner. */
    int width;             /**< @brief Pixels in a row. */
    int height;            /**< @brief Number of rows. */
} title_picture;

/** @brief A word that was read on a cover. */
typedef struct {
    const uint32_t *text;         /**< @brief Its characters as they were read. */
    int length;                   /**< @brief Number of characters. */
    const uint32_t *plain;        /**< @brief Its letters and digits alone, small and without accents. */
    int plain_length;             /**< @brief Number of letters and digits. */
    float corners[TITLE_CORNERS]; /**< @brief x and y of the corners in shares of the cover: upper left, upper right, lower
                                       right and lower left, as the word reads. */
    float confidence;             /**< @brief How sure the reader is, 0 to 1. */
} title_word;

/** @brief The look of a character of the title. */
typedef struct {
    uint32_t character; /**< @brief The character in the case it has on the cover. */
    uint32_t color;     /**< @brief Its color as 0xRRGGBB, where `colored` is true. */
    int font;           /**< @brief Number of its font, 0 when none is close. */
    bool colored;       /**< @brief Whether its color is known. */
} title_letter;

/**
 * @brief Makes room for fonts.
 * @return no fonts yet, which title_fonts_close() releases, or NULL when memory runs out
 */
title_fonts *title_fonts_open(void);

/**
 * @brief Releases all fonts.
 * @param fonts the fonts, or NULL, which does nothing
 */
void title_fonts_close(title_fonts *fonts);

/**
 * @brief Adds a font.
 * @param fonts  the fonts
 * @param number its number, 1 to #TITLE_FONTS. A number that is taken is refused
 * @param data   bytes of its TrueType file, which are copied
 * @param size   number of bytes
 * @param kind   its kind
 * @param guide  true for one of the few fonts that show what is ink and what is ground. Together they should cover all kinds
 * @return false when it was not added
 */
bool title_fonts_add(title_fonts *fonts, int number, const uint8_t *data, size_t size, title_kind kind, bool guide);

/**
 * @brief Finds the place of a word in a title, although some of its letters may have been misread.
 * @param text    the title
 * @param word    the word, of which only `plain` and its length are read
 * @param from    receives the place of its first character in the title
 * @param behind  receives the place behind its last one
 * @return the number of letters that differ, where similar ones count little. Below 0 when the word is not in the title
 */
float title_place(const title_text *text, const title_word *word, int *from, int *behind);

/**
 * @brief Begins a search.
 * @param text    the title
 * @param picture the cover
 * @return the search, which title_search_close() releases, or NULL when memory runs out or a size is impossible
 */
title_search *title_search_open(const title_text *text, const title_picture *picture);

/**
 * @brief Releases a search.
 * @param search the search, or NULL, which does nothing
 */
void title_search_close(title_search *search);

/**
 * @brief Adds a word that was read on the cover. One that does not belong to the title is passed over. The same word may come
 * several times, read in different ways, and the best one is used.
 * @param search the search
 * @param word   the word, which is copied
 * @return how many letters and digits of the title were found so far
 */
int title_search_add(title_search *search, const title_word *word);

/**
 * @brief Compares the words that were found with the fonts.
 * @param search  the search
 * @param fonts   the fonts. They keep the pictures of their letters for the next search
 * @param letters receives the look of every character of the title
 * @return false when memory runs out. `letters` stays as it is then
 */
bool title_search_finish(title_search *search, title_fonts *fonts, title_letter *letters);

#endif
