/**
 * @file ink.h
 * @brief The colors of words and signs, which follow from what they stand on.
 */
#ifndef CONTROLS_INK_H
#define CONTROLS_INK_H

#include <controls/key.h>

/** @brief What a word or a sign stands on. */
typedef enum {
    CONTROL_PRINT_INK,     /**< @brief On the metal, like what is printed on the player. The default. */
    CONTROL_SOFT_INK,      /**< @brief On the metal, a little weaker, for what explains something. */
    CONTROL_HEAD_INK,      /**< @brief On a dark head. */
    CONTROL_HEAD_NAME_INK, /**< @brief The same but dimmed, for the name of what lies below the head. */
    CONTROL_CAP_INK        /**< @brief On a key. It is dark on the light ones, light on gray ones in darker metal and white on a
                                       #CONTROL_ALARM_CAP. */
} control_ink;

#endif
