/**
 * @file permanent.c
 * @brief The permanent ID of a podcast that names none itself.
 */
#include <books/book.h>
#include <string.h>

/** @brief State of a running SHA-1. The algorithm is prescribed by UUID version 5; nothing here is a secret. */
typedef struct {
    uint32_t sum[5];   /**< @brief The hash over all blocks worked off so far. */
    uint8_t block[64]; /**< @brief The block being filled. */
    size_t used;       /**< @brief Bytes in it. */
} hash_state;

/**
 * @brief Rotates bits to the left.
 * @param value the bits
 * @param count how far, 1 to 31
 * @return the rotated bits
 */
static uint32_t rotated(uint32_t value, uint32_t count) { return value << count | value >> (32U - count); }

/**
 * @brief The function f of a step with its constant K. The names are those of FIPS 180-4.
 * @param step the step, 0 to 79
 * @param b    the second working variable
 * @param c    the third one
 * @param d    the fourth one
 * @return the sum of both
 */
static uint32_t function_of(size_t step, uint32_t b, uint32_t c, uint32_t d) {
    if (step < 20U) {
        return ((b & c) | (~b & d)) + 0x5A827999U;
    }
    if (step < 40U) {
        return (b ^ c ^ d) + 0x6ED9EBA1U;
    }
    if (step < 60U) {
        return ((b & c) | (b & d) | (c & d)) + 0x8F1BBCDCU;
    }
    return (b ^ c ^ d) + 0xCA62C1D6U;
}

/**
 * @brief Works off a full block.
 * @param state the running hash
 */
static void work(hash_state *state) {
    uint32_t words[80];
    for (size_t index = 0U; index < 16U; index++) {
        const uint8_t *bytes = &state->block[index * 4U];
        words[index] = (uint32_t)bytes[0] << 24U | (uint32_t)bytes[1] << 16U | (uint32_t)bytes[2] << 8U | (uint32_t)bytes[3];
    }
    for (size_t index = 16U; index < 80U; index++) {
        words[index] = rotated(words[index - 3U] ^ words[index - 8U] ^ words[index - 14U] ^ words[index - 16U], 1U);
    }
    // a to e are the names of FIPS 180-4
    uint32_t a = state->sum[0];
    uint32_t b = state->sum[1];
    uint32_t c = state->sum[2];
    uint32_t d = state->sum[3];
    uint32_t e = state->sum[4];
    for (size_t index = 0U; index < 80U; index++) {
        const uint32_t next = rotated(a, 5U) + function_of(index, b, c, d) + e + words[index];
        e = d;
        d = c;
        c = rotated(b, 30U);
        b = a;
        a = next;
    }
    state->sum[0] += a;
    state->sum[1] += b;
    state->sum[2] += c;
    state->sum[3] += d;
    state->sum[4] += e;
    state->used = 0U;
}

/**
 * @brief Adds one byte.
 * @param state the running hash
 * @param byte  the byte
 */
static void add(hash_state *state, uint8_t byte) {
    state->block[state->used++] = byte;
    if (state->used == sizeof state->block) {
        work(state);
    }
}

/**
 * @brief Closes the message and works off the last block.
 * @param state the running hash
 * @param bytes length of the whole message
 */
static void finish(hash_state *state, uint64_t bytes) {
    add(state, 0x80U);
    while (state->used != 56U) {
        add(state, 0U);
    }
    for (uint32_t index = 0U; index < 8U; index++) {
        add(state, (uint8_t)(bytes * 8U >> (56U - index * 8U)));
    }
}

bool book_permanent_id(const char *address, char id[BOOK_ID_BYTES]) {
    // Namespace for podcasts: ead4c236-bf58-58c6-a2c6-a6b28d128cb6
    static const uint8_t space[16] = {0xEA, 0xD4, 0xC2, 0x36, 0xBF, 0x58, 0x58, 0xC6,
                                      0xA2, 0xC6, 0xA6, 0xB2, 0x8D, 0x12, 0x8C, 0xB6};
    static const char hex[] = "0123456789abcdef";
    if (address == NULL || id == NULL) {
        return false;
    }
    const char *scheme = strstr(address, "://");
    const char *from = scheme != NULL && scheme == address + strcspn(address, ":/?#") ? scheme + 3 : address;
    size_t length = strlen(from);
    while (length > 0U && from[length - 1U] == '/') {
        length--;
    }
    if (length == 0U) {
        return false;
    }
    hash_state state = {.sum = {0x67452301U, 0xEFCDAB89U, 0x98BADCFEU, 0x10325476U, 0xC3D2E1F0U}, .used = 0U};
    for (size_t index = 0U; index < sizeof space; index++) {
        add(&state, space[index]);
    }
    for (size_t index = 0U; index < length; index++) {
        add(&state, (uint8_t)from[index]);
    }
    finish(&state, (uint64_t)sizeof space + (uint64_t)length);
    char *out = id;
    for (uint32_t index = 0U; index < 16U; index++) {
        uint32_t byte = state.sum[index / 4U] >> (24U - index % 4U * 8U) & 255U;
        if (index == 6U) {
            byte = (byte & 0x0FU) | 0x50U; // Version 5
        } else if (index == 8U) {
            byte = (byte & 0x3FU) | 0x80U; // The variant of RFC 9562
        }
        if (index == 4U || index == 6U || index == 8U || index == 10U) {
            *out++ = '-';
        }
        *out++ = hex[byte >> 4U];
        *out++ = hex[byte & 15U];
    }
    *out = '\0';
    return true;
}
