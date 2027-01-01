/**
 * @file key-parts.h
 * @brief How a key and the parts that go along with it are named.
 */
#ifndef ASSEMBLY_KEY_PARTS_H
#define ASSEMBLY_KEY_PARTS_H

#include <assemblies/keys.h>

/** @brief Members after the keys. Each key keeps its numbers even when it is the only one in sight. */
enum {
    SLOTS = ASSEMBLY_WHITE,                       /**< @brief Add the number of the first key in a slot. */
    WORDS = SLOTS + ASSEMBLY_WHITE,               /**< @brief Add the number of the key above a word. */
    LIGHTS = WORDS + ASSEMBLY_WHITE,              /**< @brief Add the number of the key below a lamp. */
    TEMPO = LIGHTS + ASSEMBLY_WHITE,              /**< @brief Add the number of a speed lamp from one. */
    LIVE_WORD = TEMPO + ASSEMBLY_SPEED_LAMPS + 1, /**< @brief The word LIVE. */
    LIVE_LIGHT = LIVE_WORD + 1                    /**< @brief The red lamp above LIVE. */
};

#endif
