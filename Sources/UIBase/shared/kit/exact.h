/**
 * @file exact.h
 * @brief Functions of the math library that round differently from system to system, built from basic arithmetic only.
 *
 * IEEE 754 fixes the result of plus, minus, times, divided and square root, but not of sine or the exponential function. A
 * picture has to consist of the same pixels on every system and in every browser, so the drawing uses these instead.
 */
#ifndef KIT_EXACT_H
#define KIT_EXACT_H

#include <math.h>
#include <stdbool.h>

/** @brief The number pi. */
#define UI_PI 3.14159265358979323846

/**
 * @brief Turns degrees into radians.
 * @param degrees an angle in degrees
 * @return the angle in radians
 */
static inline double ui_exact_radians(float degrees) { return (double)degrees * UI_PI / 180.0; }

/**
 * @brief Tells whether a direction runs along the pixels, so that edges in it need no softening.
 * @param degrees an angle in degrees
 * @return true for multiples of a right angle, except for rounding
 */
static inline bool ui_exact_is_straight(float degrees) {
    const float turns = degrees / 90.0F;
    return fabsf(turns - roundf(turns)) < 1e-4F;
}

/**
 * @brief Sine.
 * @param angle an angle in radians
 * @return its sine
 */
double ui_exact_sine(double angle);

/**
 * @brief Cosine.
 * @param angle an angle in radians
 * @return its cosine
 */
double ui_exact_cosine(double angle);

/**
 * @brief Direction of a point as seen from the origin.
 * @param y second coordinate of the point
 * @param x first coordinate of the point
 * @return the angle in radians, from -pi to pi, and 0 for the origin itself
 */
double ui_exact_angle(double y, double x);

/**
 * @brief Exponential function for a decay.
 * @param exponent an exponent up to 0
 * @return e to that power, and 0 for exponents up to -40 and for NaN
 */
double ui_exact_decay(double exponent);

/**
 * @brief Power of a share.
 * @param base     0 to 1
 * @param exponent any number above 0
 * @return `base` to that power, 0 to 1
 */
double ui_exact_power(double base, double exponent);

#endif
