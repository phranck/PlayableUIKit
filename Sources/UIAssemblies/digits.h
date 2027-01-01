/**
 * @file digits.h
 * @brief Decimal digits for times, chapter numbers and listener counts without locale or system formatting.
 */
#ifndef ASSEMBLIES_DIGITS_H
#define ASSEMBLIES_DIGITS_H

#include <stdint.h>

/** @brief Base of the numbers on the display. */
#define ASSEMBLY_DECIMAL 10U

/**
 * @brief Writes an unsigned number, with a leading zero if two digits are needed.
 * @param out caller's space for the digits. No closing zero is written
 * @param number value to write, at most twenty digits
 * @param least one or two for the positions in a clock reading
 * @return the first byte after the digits in `out`
 */
static inline char *assembly_digits(char *out, uint64_t number, int least) {
    char *end = out;
    do {
        *end++ = (char)('0' + number % ASSEMBLY_DECIMAL);
        number /= ASSEMBLY_DECIMAL;
    } while (number > 0U || end - out < least);
    for (char *last = end - 1; out < last; out++, last--) {
        const char digit = *out;
        *out = *last;
        *last = digit;
    }
    return end;
}

#endif
