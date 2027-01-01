/**
 * @file output.c
 * @brief Writes numbers, names and structures as JavaScript to the standard output.
 */
#include "output.h"
#include <stdio.h>

void write_number(const char *name, double value, const char *meaning) {
    printf("/** %s */\nexport const %s = %g;\n", meaning, name, value);
}

void write_names(const char *name, const named *names, int count, const char *meaning) {
    printf("/** %s */\nexport const %s = Object.freeze({", meaning, name);
    for (int index = 0; index < count; index++) {
        printf("%s %s: %d", index > 0 ? "," : "", names[index].name, names[index].value);
    }
    puts(" });");
}

void write_structure(const char *name, size_t size, const field *fields, int count, const char *meaning) {
    printf("/** %s */\nexport const %s = Object.freeze({ size: %zu, fields: {", meaning, name, size);
    for (int index = 0; index < count; index++) {
        const field *const each = &fields[index];
        printf("%s %s: [%zu, '%s']", index > 0 ? "," : "", each->name, each->offset, each->type);
    }
    puts(" } });");
}
