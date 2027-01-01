/**
 * @file words.h
 * @brief When a text of a host counts as there.
 */
#ifndef WORDS_H
#define WORDS_H

#include <stdbool.h>
#include <stddef.h>

/**
 * @brief Whether a host gave words that may also be missing. A label without any cannot be shown, so an empty text counts as
 * none.
 * @param text the text, or NULL
 * @return true when it has at least one character
 */
static inline bool compound_has_words(const char *text) { return text != NULL && text[0] != '\0'; }

#endif
