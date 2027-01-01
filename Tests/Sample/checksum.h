/**
 * @file checksum.h
 * @brief The checksum of all recorded pictures, FNV-1a with 64 bits.
 */
#ifndef CHECKSUM_H
#define CHECKSUM_H

#include <stddef.h>
#include <stdint.h>

/** @brief Start of a checksum. */
#define CHECKSUM_START 14695981039346656037U
/** @brief What each step multiplies with, the prime of the algorithm. */
#define CHECKSUM_FACTOR 1099511628211U

/**
 * @brief Continues a checksum.
 * @param sum   the checksum so far, #CHECKSUM_START for the first bytes
 * @param bytes the bytes that follow
 * @param count their number
 * @return the checksum after them
 */
static inline uint64_t checksum(uint64_t sum, const void *bytes, size_t count) {
    const unsigned char *const each = bytes;
    for (size_t index = 0U; index < count; index++) {
        sum = (sum ^ each[index]) * CHECKSUM_FACTOR;
    }
    return sum;
}

#endif
