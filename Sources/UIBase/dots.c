/**
 * @file dots.c
 * @brief Letters in dots, drawn by the host.
 */
#include <kit/kind.h>
#include <stdlib.h>

bool ui_dots_open(ui_dots *dots, const ui_letters *letters, const ui_letters_line *line) {
    *dots = (ui_dots){NULL, 0, 0};
    const bool stands = line->baseline >= 1 && line->baseline <= line->rows && line->rows <= UI_DOTS_WIDEST;
    if (letters->draw == NULL || line->length == 0U || !(line->size > 0.0F) || !stands) {
        return false;
    }
    const int columns = letters->draw(letters->host, line, 0, NULL);
    if (columns < 1 || columns > UI_DOTS_WIDEST) {
        return false;
    }
    uint8_t *coverage = calloc((size_t)line->rows, (size_t)columns);
    if (coverage == NULL || letters->draw(letters->host, line, columns, coverage) != columns) {
        free(coverage);
        return false;
    }
    *dots = (ui_dots){coverage, columns, line->rows};
    return true;
}

void ui_dots_close(ui_dots *dots) {
    free(dots->coverage);
    *dots = (ui_dots){NULL, 0, 0};
}
