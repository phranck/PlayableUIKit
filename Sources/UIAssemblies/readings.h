/**
 * @file readings.h
 * @brief How the displays of a player share lines, screens and the placement of dots behind their glass.
 */
#ifndef ASSEMBLIES_READINGS_H
#define ASSEMBLIES_READINGS_H

#include <assemblies/arrangement.h>
#include <displays/screen.h>
#include <ui/member.h>

/** @brief Columns on either side of the text and bar in the upper display. */
#define INSET 5
/** @brief The picture of the bar, the area and its focus ring. */
#define SEEK_PARTS 3

/**
 * @brief A line on a player display, standing at its left edge unless changed afterwards.
 * @param text UTF-8 text or NULL for none
 * @param column first column
 * @param row first row
 * @param width columns reserved for it
 * @param face the lettering
 * @param tone the light
 * @param still whether to shorten a long line
 * @return the line with the borrowed text
 */
static inline display_text assembly_line(const char *text, int column, int row, int width, display_face face, display_tone tone,
                                         bool still) {
    return (display_text){.text = text != NULL ? text : "",
                          .column = column,
                          .row = row,
                          .line = {.length = width, .still = still},
                          .lettering = {.face = face, .tone = tone}};
}

/**
 * @brief A screen behind the glass of a player.
 * @param place its glass and the place of the first dot
 * @param phosphor its light
 * @param columns dots across
 * @param rows dots down
 * @return the grid for display_screen_grid_kind(), without any content
 */
static inline display_screen_grid assembly_grid(assembly_display place, display_phosphor phosphor, int columns, int rows) {
    return (display_screen_grid){.screen = {.pane = {phosphor, place.glass.w, place.glass.h}},
                                 .columns = columns,
                                 .rows = rows,
                                 .left = place.dots.x - place.glass.x,
                                 .top = place.dots.y - place.glass.y};
}

/**
 * @brief Puts the first picture after a screen under its shade. The area and focus ring above it stay where they are.
 * @param parts parts of the assembled display
 * @param count how many, or a negative number on failure
 * @param screen member number of the screen
 */
static inline void assembly_under_shade(ui_part *parts, int count, uint32_t screen) {
    for (int index = 1; index < count; index++) {
        if (parts[index - 1].name == ui_member_name(screen, DISPLAY_PANE_SHADE)) {
            const ui_part shade = parts[index - 1];
            parts[index - 1] = parts[index];
            parts[index] = shade;
            break;
        }
    }
}

/**
 * @brief Where the words and time stand on a sample page that shares free rows equally between lines and edges.
 * @param rows rows of dots available, at least as many as the lines need
 * @return the lines, including any remaining rows below the bar
 */
assembly_lines assembly_sample_lines(int rows);

#endif
