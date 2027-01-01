/**
 * @file number.h
 * @brief Small helpers for numbers that several parts of the kit need.
 */
#ifndef KIT_NUMBER_H
#define KIT_NUMBER_H

#include <math.h>
#include <stdint.h>

/** @brief Number of elements of an array whose size the compiler knows. */
#define UI_COUNT(array) ((int)(sizeof(array) / sizeof((array)[0])))

/**
 * @brief The smaller one of two numbers, for what is computed for every pixel. In a browser fminf() is a call of a function,
 * and this one is a single instruction.
 * @param one   a number. When it is NaN, the other one is the result
 * @param other a number, not NaN
 * @return the smaller one
 */
static inline float ui_number_least(float one, float other) { return one < other ? one : other; }

/**
 * @brief The larger one of two numbers, for what is computed for every pixel as ui_number_least().
 * @param one   a number. When it is NaN, the other one is the result
 * @param other a number, not NaN
 * @return the larger one
 */
static inline float ui_number_most(float one, float other) { return one > other ? one : other; }

/**
 * @brief Keeps a number between 0 and an upper limit.
 * @param value any number
 * @param most  the upper limit. The result is 0 when it is negative
 * @return the number, not above `most` and not below 0
 */
static inline float ui_number_within(float value, float most) { return ui_number_most(ui_number_least(value, most), 0.0F); }

/**
 * @brief Keeps a number within the limits of a share.
 * @param value any number
 * @return the number, not below 0 and not above 1
 */
static inline float ui_number_share(float value) { return ui_number_within(value, 1.0F); }

/**
 * @brief How often something repeats in a room. Loops count with it, because a sum of fractions is no safe counter.
 * @param from start of the room
 * @param to   its end, which is not part of it
 * @param step distance between two repetitions, above 0
 * @return the number of places `from + index * step` before `to`, 0 when there is no room
 */
static inline int ui_number_steps(double from, double to, double step) { return to > from ? (int)ceil((to - from) / step) : 0; }

/** @brief Start of the random numbers of a picture that is the same for everything, unlike the binding of a book. */
#define UI_NUMBER_START 0x4E58U

/**
 * @brief The random number that follows another one. The same start always leads to the same ones, so a picture never changes.
 * @param number the number before it, or the start, which is not 0
 * @return the next number
 */
static inline uint32_t ui_number_after(uint32_t number) { return (number ^ number >> 11U) * 2654435761U; }

/**
 * @brief A random number as a share. Its lowest eight bits, which are the least random ones, are left out.
 * @param number a number of ui_number_after()
 * @return from 0 to below 1
 */
static inline float ui_number_as_share(uint32_t number) { return (float)(number >> 8U) / 16777216.0F; }

#endif
