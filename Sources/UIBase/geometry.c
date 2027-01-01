/**
 * @file geometry.c
 * @brief Sizes in pixels.
 */
#include <math.h>
#include <stdbool.h>
#include <ui/geometry.h>

int ui_pixels_of(float points, float scale) {
    const bool valid = points >= 1.0F && points <= UI_LONGEST && scale >= UI_COARSEST && scale <= UI_FINEST;
    return valid ? (int)lroundf(points * scale) : 0;
}
