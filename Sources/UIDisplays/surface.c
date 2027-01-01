/**
 * @file surface.c
 * @brief The dots of a display, their colors, and the commands that light them one by one.
 */
#include "surface.h"
#include <kit/color.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

/** @brief Bits of a color channel in a pixel. */
#define CHANNEL_BITS 8U
/** @brief Bits of the three channels of a color. */
#define COLOR_BITS 24U
/** @brief Greatest value of a channel. */
#define CHANNEL_MOST 0xFFU
/** @brief The channel of opacity at its greatest value. */
#define OPAQUE 0xFF000000U

/** @brief How far #DISPLAY_FAINT lies on the way from an unlit dot to #DISPLAY_NORMAL. */
#define FAINT_SHARE 0.5
/** @brief How far #DISPLAY_DIM lies on the same way. */
#define DIM_SHARE 0.75
/** @brief How far #DISPLAY_PEAK lies on the way from #DISPLAY_BRIGHT to white. */
#define PEAK_SHARE 0.6

/** @brief The colors a phosphor is made of, as 0xRRGGBB. */
typedef struct {
    uint32_t ghost;  /**< @brief An unlit dot. */
    uint32_t normal; /**< @brief The usual light. */
    uint32_t bright; /**< @brief The bright one. */
} shades;

/** @brief The colors of each ::display_phosphor. */
static const shades SHADES[] = {
    [DISPLAY_BLUE] = {0x213338U, UI_BLUE_DOT, 0x96E8FDU},
    [DISPLAY_WHITE] = {0x2A2E38U, UI_WHITE_DOT, 0xF4F8FFU},
    [DISPLAY_AMBER] = {0x372B12U, UI_AMBER_DOT, 0xF7D178U},
};

/**
 * @brief Mixes two colors channel by channel.
 * @param from  the first one as 0xRRGGBB
 * @param to    the second one
 * @param share how much of the second one, 0 to 1
 * @return the mixture
 */
static uint32_t mixed(uint32_t from, uint32_t to, double share) {
    uint32_t mixture = 0U;
    for (unsigned shift = 0U; shift < COLOR_BITS; shift += CHANNEL_BITS) {
        const double first = (double)(from >> shift & CHANNEL_MOST);
        const double second = (double)(to >> shift & CHANNEL_MOST);
        mixture |= (uint32_t)round(first * (1.0 - share) + second * share) << shift;
    }
    return mixture;
}

uint32_t display_color(display_phosphor phosphor, display_tone tone) {
    const shades *const colors = &SHADES[phosphor];
    switch (tone) {
    case DISPLAY_GHOST:
        break;
    case DISPLAY_FAINT:
        return mixed(colors->ghost, colors->normal, FAINT_SHARE);
    case DISPLAY_DIM:
        return mixed(colors->ghost, colors->normal, DIM_SHARE);
    case DISPLAY_NORMAL:
        return colors->normal;
    case DISPLAY_BRIGHT:
        return colors->bright;
    case DISPLAY_PEAK:
        return mixed(colors->bright, UI_WHITE, PEAK_SHARE);
    }
    return colors->ghost;
}

uint32_t display_pixel(display_phosphor phosphor, display_tone tone, double strength) {
    return OPAQUE | mixed(display_color(phosphor, DISPLAY_GHOST), display_color(phosphor, tone), strength);
}

display *display_open(int columns, int rows, display_phosphor phosphor) {
    const bool fits = columns >= 1 && rows >= 1 && columns <= DISPLAY_LONGEST && rows <= DISPLAY_LONGEST;
    if (!fits || rows > DISPLAY_MOST_DOTS / columns) {
        return NULL;
    }
    display *shown = malloc(sizeof *shown);
    uint32_t *dots = calloc((size_t)columns * (size_t)rows, sizeof *dots);
    if (shown == NULL || dots == NULL) {
        free(dots);
        free(shown);
        return NULL;
    }
    *shown = (display){dots, columns, rows, phosphor};
    return shown;
}

void display_close(display *shown) {
    if (shown != NULL) {
        free(shown->dots);
        free(shown);
    }
}

int display_columns(const display *shown) { return shown->columns; }

int display_rows(const display *shown) { return shown->rows; }

const uint8_t *display_dots(const display *shown) { return (const uint8_t *)shown->dots; }

void display_clear(display *shown) { memset(shown->dots, 0, (size_t)shown->columns * (size_t)shown->rows * sizeof *shown->dots); }

/**
 * @brief The end of a stretch of dots within a display.
 * @param first  its first column or row
 * @param length its length
 * @param most   the columns or rows of the display
 * @return the column or row behind its last one, at most `most`
 */
static int end_of(int first, int length, int most) {
    const int64_t end = (int64_t)first + length;
    if (end < 0) {
        return 0;
    }
    return end < most ? (int)end : most;
}

display_area display_area_within(display_area area, int columns, int rows) {
    const int left = area.column > 0 ? area.column : 0;
    const int top = area.row > 0 ? area.row : 0;
    return (display_area){left, top, end_of(area.column, area.columns, columns) - left, end_of(area.row, area.rows, rows) - top};
}

void display_fill(display *shown, display_area area, uint32_t pixel) {
    const display_area within = display_area_within(area, shown->columns, shown->rows);
    for (int row = within.row; row < within.row + within.rows; row++) {
        uint32_t *const dots = &shown->dots[(size_t)row * (size_t)shown->columns];
        for (int column = within.column; column < within.column + within.columns; column++) {
            dots[column] = pixel;
        }
    }
}

void display_light(display *shown, display_area area, display_tone tone, double strength) {
    display_fill(shown, area, display_pixel(shown->phosphor, tone, strength));
}

void display_draw_line(display *shown, int from_column, int from_row, int to_column, int to_row, display_tone tone) {
    const uint32_t pixel = display_pixel(shown->phosphor, tone, 1.0);
    const int64_t across = (int64_t)to_column - from_column;
    const int64_t down = (int64_t)to_row - from_row;
    const int64_t steps = llabs(across) > llabs(down) ? llabs(across) : llabs(down);
    for (int64_t step = 0; step <= steps; step++) {
        // Halves go to the right and downwards from whichever end the line begins, so it has the same dots both ways
        const double share = steps > 0 ? (double)step / (double)steps : 0.0;
        const int column = (int)floor((double)from_column + (double)across * share + 0.5);
        const int row = (int)floor((double)from_row + (double)down * share + 0.5);
        display_fill(shown, (display_area){column, row, 1, 1}, pixel);
    }
}

void display_draw_picture(display *shown, display_area area, const uint8_t *coverage, display_tone tone) {
    for (int row = 0; row < area.rows; row++) {
        for (int column = 0; column < area.columns; column++) {
            const uint8_t covered = coverage[(size_t)row * (size_t)area.columns + (size_t)column];
            if (covered != 0U) {
                display_light(shown, (display_area){area.column + column, area.row + row, 1, 1}, tone,
                              (double)covered / (double)UINT8_MAX);
            }
        }
    }
}

void display_show(display *shown, display_area area, const display *source, int column, int row) {
    const int right = end_of(area.column, area.columns, shown->columns);
    const int bottom = end_of(area.row, area.rows, shown->rows);
    for (int to_row = area.row > 0 ? area.row : 0; to_row < bottom; to_row++) {
        const int64_t from_row = (int64_t)to_row - area.row - row;
        if (from_row < 0 || from_row >= source->rows) {
            continue;
        }
        for (int to_column = area.column > 0 ? area.column : 0; to_column < right; to_column++) {
            const int64_t from_column = (int64_t)to_column - area.column - column;
            if (from_column < 0 || from_column >= source->columns) {
                continue;
            }
            const uint32_t pixel = source->dots[(size_t)from_row * (size_t)source->columns + (size_t)from_column];
            if (pixel != 0U) {
                shown->dots[(size_t)to_row * (size_t)shown->columns + (size_t)to_column] = pixel;
            }
        }
    }
}

bool display_turn(display *shown) {
    const int columns = shown->rows;
    const int rows = shown->columns;
    uint32_t *turned = calloc((size_t)columns * (size_t)rows, sizeof *turned);
    if (turned == NULL) {
        return false;
    }
    for (int row = 0; row < rows; row++) {
        for (int column = 0; column < columns; column++) {
            turned[(size_t)row * (size_t)columns + (size_t)column] =
                shown->dots[(size_t)(columns - 1 - column) * (size_t)shown->columns + (size_t)row];
        }
    }
    free(shown->dots);
    *shown = (display){turned, columns, rows, shown->phosphor};
    return true;
}
