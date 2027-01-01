/**
 * @file lettering.h
 * @brief What everything that is set in a ::control_type asks about it.
 */
#ifndef LETTERING_H
#define LETTERING_H

#include <controls/label.h>
#include <kit/text.h>

/**
 * @brief Whether something can be set.
 * @param type how it is set
 * @return false when the font is missing or a number is out of range
 */
bool control_is_type(const control_type *type);

/**
 * @brief Whether two texts are set in the same way.
 * @param one   how the one is set
 * @param other the same for the other one
 * @return true when a text looks the same in both
 */
bool control_same_type(const control_type *one, const control_type *other);

/**
 * @brief The lettering of something that is set.
 * @param type how it is set
 * @return the lettering
 */
ui_lettering control_lettering(const control_type *type);

#endif
