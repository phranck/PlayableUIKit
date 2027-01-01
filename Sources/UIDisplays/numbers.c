/**
 * @file numbers.c
 * @brief Digits of seven segments. The ends of the segments are cut at an angle, and one dark dot parts them from each other.
 */
#include "characters.h"
#include "faces.h"
#include "surface.h"
#include <stdlib.h>
#include <string.h>

/** @brief Dots a segment is thick, and both dots of a colon are wide. */
#define STROKE 2
/** @brief Columns of a digit. */
#define DIGIT_COLUMNS 8
/** @brief Empty columns behind a sign. */
#define GAP 3
/** @brief Row in which the middle segment begins. */
#define MIDDLE ((DISPLAY_NUMBER_ROWS - STROKE) / 2)

/** @brief The upper segment. Each segment is a bit. */
#define UPPER 1U
/** @brief The upper one on the right. */
#define UPPER_RIGHT 2U
/** @brief The lower one on the right. */
#define LOWER_RIGHT 4U
/** @brief The lower segment. */
#define LOWER 8U
/** @brief The lower one on the left. */
#define LOWER_LEFT 16U
/** @brief The upper one on the left. */
#define UPPER_LEFT 32U
/** @brief The one in the middle. */
#define CENTER 64U
/** @brief Both on the right. */
#define RIGHT (UPPER_RIGHT | LOWER_RIGHT)
/** @brief Both on the left. */
#define LEFT (UPPER_LEFT | LOWER_LEFT)
/** @brief The upper and the lower one. */
#define ENDS (UPPER | LOWER)

/** @brief The segments each digit lights. */
static const unsigned DIGITS[] = {ENDS | LEFT | RIGHT,
                                  RIGHT,
                                  ENDS | UPPER_RIGHT | CENTER | LOWER_LEFT,
                                  ENDS | RIGHT | CENTER,
                                  UPPER_LEFT | RIGHT | CENTER,
                                  ENDS | UPPER_LEFT | CENTER | LOWER_RIGHT,
                                  ENDS | LEFT | CENTER | LOWER_RIGHT,
                                  UPPER | RIGHT,
                                  ENDS | LEFT | RIGHT | CENTER,
                                  ENDS | UPPER_LEFT | RIGHT | CENTER};

/** @brief A row or a column of a segment. */
typedef struct {
    unsigned segment;  /**< @brief The segment. */
    display_area area; /**< @brief Its dots, from the upper left corner of the digit. */
} stroke;

/**
 * @brief The segments a sign lights.
 * @param sign Unicode code of the sign
 * @return the segments, 0 for one that has none
 */
static unsigned segments_of(uint32_t sign) {
    if (sign == '-') {
        return CENTER;
    }
    return sign >= '0' && sign <= '9' ? DIGITS[sign - '0'] : 0U;
}

/**
 * @brief Draws a digit.
 * @param shown    the display
 * @param segments the segments it lights
 * @param column   its first column
 * @param row      its first row
 * @param pixel    the pixel of its dots
 */
static void draw_digit(display *shown, unsigned segments, int column, int row, uint32_t pixel) {
    for (int depth = 0; depth < STROKE; depth++) {
        const int inset = 1 + depth;
        const int across = DIGIT_COLUMNS - 2 * inset;
        const int upright = MIDDLE - 1 - 2 * depth;
        const int lower = DISPLAY_NUMBER_ROWS - MIDDLE + depth;
        const int right = DIGIT_COLUMNS - 1 - depth;
        // The middle segment is pointed at both ends, the others are cut on their inner side
        const int point = 2 + abs(2 * depth - STROKE + 1) / 2;
        const stroke strokes[] = {{UPPER, {inset, depth, across, 1}},
                                  {LOWER, {inset, DISPLAY_NUMBER_ROWS - 1 - depth, across, 1}},
                                  {CENTER, {point, MIDDLE + depth, DIGIT_COLUMNS - 2 * point, 1}},
                                  {UPPER_LEFT, {depth, inset, 1, upright}},
                                  {UPPER_RIGHT, {right, inset, 1, upright}},
                                  {LOWER_LEFT, {depth, lower, 1, upright}},
                                  {LOWER_RIGHT, {right, lower, 1, upright}}};
        for (size_t index = 0U; index < sizeof strokes / sizeof *strokes; index++) {
            display_area area = strokes[index].area;
            area.column += column;
            area.row += row;
            if ((segments & strokes[index].segment) != 0U) {
                display_fill(shown, area, pixel);
            }
        }
    }
}

int display_number_columns(const char *text) {
    const size_t length = strlen(text);
    int columns = 0;
    for (size_t at = 0U; at < length;) {
        const display_character sign = display_character_at(text, length, at);
        columns += (sign.code == ':' ? STROKE : DIGIT_COLUMNS) + GAP;
        at = sign.end;
    }
    return columns > 0 ? columns - GAP : 0;
}

void display_number_write(display *shown, const char *text, int column, int row, uint32_t pixel) {
    const size_t length = strlen(text);
    for (size_t at = 0U; at < length;) {
        const display_character sign = display_character_at(text, length, at);
        if (sign.code == ':') {
            display_fill(shown, (display_area){column, row + MIDDLE / 2, STROKE, STROKE}, pixel);
            display_fill(shown, (display_area){column, row + DISPLAY_NUMBER_ROWS - MIDDLE / 2 - STROKE, STROKE, STROKE}, pixel);
            column += STROKE + GAP;
        } else {
            draw_digit(shown, segments_of(sign.code), column, row, pixel);
            column += DIGIT_COLUMNS + GAP;
        }
        at = sign.end;
    }
}
