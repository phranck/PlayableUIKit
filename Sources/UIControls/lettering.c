/**
 * @file lettering.c
 * @brief Checks, compares and hands on how words are set.
 */
#include "lettering.h"
#include <kit/kind.h>

bool control_is_type(const control_type *type) {
    return type->font != NULL && ui_side_fits(type->size, 0.0F) && ui_side_fits(type->line, 0.0F) &&
           type->line >= CONTROL_LEAST_LINE && fabsf(type->spacing) <= UI_LONGEST;
}

bool control_same_type(const control_type *one, const control_type *other) {
    return one->font == other->font && !(fabsf(one->size - other->size) > 0.0F) && !(fabsf(one->line - other->line) > 0.0F) &&
           !(fabsf(one->spacing - other->spacing) > 0.0F);
}

ui_lettering control_lettering(const control_type *type) { return ui_lettering_of(type->font, type->size, type->spacing); }
