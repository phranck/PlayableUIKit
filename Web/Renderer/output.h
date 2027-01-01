/**
 * @file output.h
 * @brief How the program of `values.c` writes the values of the kit as JavaScript.
 */
#ifndef OUTPUT_H
#define OUTPUT_H

#include <stddef.h>

/** @brief A name in JavaScript with its number. */
typedef struct {
    const char *name; /**< @brief The name. */
    int value;        /**< @brief The number. */
} named;

/** @brief A field of a structure, as JavaScript reads and writes it. */
typedef struct {
    const char *name; /**< @brief Its name in JavaScript. */
    size_t offset;    /**< @brief Bytes before it. */
    const char *type; /**< @brief What the `DataView` of JavaScript calls its type, behind `get` and `set`. */
} field;

/** @brief What `DataView` calls the type of a field. An enumeration, an address and a whole number have four bytes. */
#define TYPE_OF(structure, member)                                                                                               \
    _Generic(((const structure *)NULL)->member,                                                                                  \
        float: "Float32",                                                                                                        \
        double: "Float64",                                                                                                       \
        bool: "Uint8",                                                                                                           \
        int: "Int32",                                                                                                            \
        default: "Uint32")
/** @brief Describes a field of a structure under its name in JavaScript. */
#define FIELD(name, structure, member) {name, offsetof(structure, member), TYPE_OF(structure, member)}

/**
 * @brief Writes a number.
 * @param name    its name in JavaScript
 * @param value   the number
 * @param meaning what it means, as a sentence
 */
void write_number(const char *name, double value, const char *meaning);

/**
 * @brief Writes names with their numbers as one object.
 * @param name    name of the object in JavaScript
 * @param names   the names
 * @param count   number of names
 * @param meaning what it means, as a sentence
 */
void write_names(const char *name, const named *names, int count, const char *meaning);

/**
 * @brief Writes how a structure lies in memory.
 * @param name    name of the object in JavaScript
 * @param size    bytes of the structure
 * @param fields  its fields
 * @param count   number of fields
 * @param meaning what it is, as a sentence
 */
void write_structure(const char *name, size_t size, const field *fields, int count, const char *meaning);

/** @brief Writes the values of the controls, which make up `control-values.js`. */
void write_controls(void);

#endif
