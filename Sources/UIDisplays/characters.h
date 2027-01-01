/**
 * @file characters.h
 * @brief What the displays have to know about the characters of a text to write it: which ones are seen, and which belong
 * together.
 */
#ifndef DISPLAYS_CHARACTERS_H
#define DISPLAYS_CHARACTERS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/** @brief A character as a reader counts them: a sign with everything that changes its look. */
typedef struct {
    uint32_t code; /**< @brief Unicode code of its sign. Every kind of blank has that of the usual one. */
    size_t end;    /**< @brief Byte of the text behind it. */
    bool seen;     /**< @brief False for what only steers a text, such as a joiner. A blank counts as seen. */
    bool marked;   /**< @brief True when something seen is put onto the sign, so its pattern alone would be wrong. */
} display_character;

/**
 * @brief Reads a character.
 * @param text   the text
 * @param length its bytes
 * @param at     the byte the character begins with, below `length`
 * @return the character
 */
display_character display_character_at(const char *text, size_t length, size_t at);

/**
 * @brief Whether a character joins the letters around it: blanks, punctuation, and what nobody sees.
 * @param sign a character whose sign has a pattern
 * @return true when it belongs to whatever script stands on both of its sides
 */
bool display_character_is_neutral(const display_character *sign);

/**
 * @brief Whether a character is a Latin letter with a mark, as many languages have them.
 * @param sign the character
 * @return true for a letter that Unicode takes apart into another one and a mark
 */
bool display_character_is_marked_latin(const display_character *sign);

/**
 * @brief Whether a text has letters of a script that is read from the right.
 * @param text   the text
 * @param length its bytes
 * @return true for one letter already
 */
bool display_characters_run_both_ways(const char *text, size_t length);

#endif
