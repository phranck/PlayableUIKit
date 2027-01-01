/**
 * @file display.h
 * @brief A display made of glowing dots. A host talks to it like to a graphics display: it has a size in dots and takes commands.
 *
 * Columns count from the left and rows from the top, both from 0. What a command would light outside of the display is left out.
 *
 * All texts are UTF-8 in the composed form (NFC), where a letter and its mark are one character. Letters without a pattern come
 * from the host through ::ui_letters. Every function that takes `letters` accepts NULL for a host that draws none, and such
 * letters then take no room.
 */
#ifndef DISPLAYS_DISPLAY_H
#define DISPLAYS_DISPLAY_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <ui/view.h>

/** @brief The most columns or rows of a display, enough for the longest text that runs through one. */
#define DISPLAY_LONGEST 65536
/** @brief The most dots of a display. */
#define DISPLAY_MOST_DOTS 16777216

/** @brief Color of the light. */
typedef enum {
    DISPLAY_BLUE,  /**< @brief The default. */
    DISPLAY_WHITE, /**< @brief A cool white. */
    DISPLAY_AMBER  /**< @brief A warm yellow. */
} display_phosphor;

/** @brief How bright a dot is, from the unlit one to the brightest. */
typedef enum {
    DISPLAY_GHOST,  /**< @brief An unlit dot, which shines a little as well. The default. */
    DISPLAY_FAINT,  /**< @brief Halfway to #DISPLAY_NORMAL. */
    DISPLAY_DIM,    /**< @brief Three quarters of the way to #DISPLAY_NORMAL. */
    DISPLAY_NORMAL, /**< @brief The usual light of a text. */
    DISPLAY_BRIGHT, /**< @brief For what stands out. */
    DISPLAY_PEAK    /**< @brief Close to white. */
} display_tone;

/** @brief The letterings. */
typedef enum {
    DISPLAY_SMALL,  /**< @brief 5 by 7 dots for every letter, in lines of 9 rows. The default. */
    DISPLAY_NAME,   /**< @brief Large letters for a name, in lines of 20 rows. */
    DISPLAY_NUMBER, /**< @brief Digits of seven segments, 14 rows tall. It knows digits, the colon and the minus. */
    DISPLAY_TINY    /**< @brief Narrow letters, whose capitals are 6 rows tall, in lines of 9 rows. */
} display_face;

/** @brief How a text looks. */
typedef struct {
    display_face face; /**< @brief Its lettering. */
    display_tone tone; /**< @brief Its brightness. Measuring does not read it. */
    int size; /**< @brief Dots of the display for each dot of a letter, both ways. Only #DISPLAY_SMALL has other sizes than 1.
                   Every number below 1 counts as 1. */
} display_lettering;

/** @brief A rectangle of dots. */
typedef struct {
    int column;  /**< @brief Its first column. */
    int row;     /**< @brief Its first row. */
    int columns; /**< @brief Its width. Without one it is empty. */
    int rows;    /**< @brief Its height. Without one it is empty. */
} display_area;

/** @brief A display with its dots. */
typedef struct display display;

/**
 * @brief Makes a display without a lit dot.
 * @param columns  width in dots, 1 to #DISPLAY_LONGEST
 * @param rows     height in dots, 1 to #DISPLAY_LONGEST, and together at most #DISPLAY_MOST_DOTS
 * @param phosphor color of its light
 * @return the display, which display_close() releases, or NULL when a size is out of range or memory runs out
 */
display *display_open(int columns, int rows, display_phosphor phosphor);

/**
 * @brief Releases a display.
 * @param shown the display, or NULL, which does nothing
 */
void display_close(display *shown);

/**
 * @brief Width of a display.
 * @param shown the display
 * @return its columns
 */
int display_columns(const display *shown);

/**
 * @brief Height of a display.
 * @param shown the display
 * @return its rows
 */
int display_rows(const display *shown);

/**
 * @brief The dots of a display as a picture of one pixel for each dot.
 * @param shown the display
 * @return BGRA, #UI_PIXEL_BYTES for each dot, row by row without padding. A dot no command has lit is transparent, every other
 * one opaque. Valid until display_close()
 */
const uint8_t *display_dots(const display *shown);

/**
 * @brief The color of a tone, for what a host draws around the dots.
 * @param phosphor the color of the light
 * @param tone     the brightness
 * @return the color as 0xRRGGBB
 */
uint32_t display_color(display_phosphor phosphor, display_tone tone);

/**
 * @brief Takes the light from all dots.
 * @param shown the display
 */
void display_clear(display *shown);

/**
 * @brief Lights a rectangle of dots.
 * @param shown    the display
 * @param area     the rectangle
 * @param tone     its brightness
 * @param strength how much of the tone it has over that of an unlit dot, 0 to 1
 */
void display_light(display *shown, display_area area, display_tone tone, double strength);

/**
 * @brief Lights a line from one dot to another one, both included.
 * @param shown       the display
 * @param from_column column of the first dot
 * @param from_row    row of the first dot
 * @param to_column   column of the last dot
 * @param to_row      row of the last dot
 * @param tone        its brightness
 */
void display_draw_line(display *shown, int from_column, int from_row, int to_column, int to_row, display_tone tone);

/**
 * @brief Lights the dots of a picture, each as much as the picture says.
 * @param shown    the display
 * @param area     where the picture lies and how large it is
 * @param coverage a byte for each dot, row by row, from 0, which leaves the dot as it is, to 255 for the whole tone
 * @param tone     the brightness
 */
void display_draw_picture(display *shown, display_area area, const uint8_t *coverage, display_tone tone);

/**
 * @brief Shows a part of another display, and only within an area. What is transparent there stays as it is.
 * @param shown  the display
 * @param area   the area
 * @param source the other display
 * @param column where its first column lies, counted from that of the area. It may lie outside
 * @param row    where its first row lies, counted from that of the area
 */
void display_show(display *shown, display_area area, const display *source, int column, int row);

/**
 * @brief Writes a text on one line.
 * @param shown     the display
 * @param text      the text
 * @param column    its first column
 * @param row       the upper row of its line
 * @param lettering how it looks
 * @param letters   help of the host with letters, or NULL
 */
void display_write(display *shown, const char *text, int column, int row, display_lettering lettering, const ui_letters *letters);

/**
 * @brief Height of a line in dots, at size 1.
 * @param face the lettering
 * @return the rows
 */
int display_face_rows(display_face face);

/**
 * @brief Width of a text, without the empty columns behind its last letter.
 * @param text      the text
 * @param lettering how it looks
 * @param letters   help of the host with letters, or NULL
 * @return the columns, 0 for a text without a letter
 */
int display_text_columns(const char *text, display_lettering lettering, const ui_letters *letters);

/** @brief Bytes a shortened text may be longer than the whole one: those of the ellipsis. */
#define DISPLAY_ELLIPSIS_BYTES 3

/**
 * @brief Shortens a text to a width. A text that is too long loses its end and gets an ellipsis. Numbers are never shortened.
 * @param text      the text
 * @param columns   the width
 * @param lettering how it looks
 * @param letters   help of the host with letters, or NULL
 * @param cut       receives the text with a closing zero
 * @param room      bytes of `cut`, the length of the text and #DISPLAY_ELLIPSIS_BYTES and one more
 * @return false when `room` is too small, and `cut` is then left as it was
 */
bool display_text_cut(const char *text, int columns, display_lettering lettering, const ui_letters *letters, char *cut,
                      size_t room);

/**
 * @brief Whether a text is read from the right, because its first letter belongs to such a script.
 * @param text the text
 * @return true for Hebrew, Arabic and the like
 */
bool display_text_from_the_right(const char *text);

/** @brief Where a text stands in a line that is longer. */
typedef enum {
    DISPLAY_LEFT,   /**< @brief At its beginning. The default. */
    DISPLAY_CENTER, /**< @brief In its middle. */
    DISPLAY_RIGHT   /**< @brief At its end. */
} display_alignment;

/** @brief A line of a display that shows one text. */
typedef struct {
    int length;                  /**< @brief Its length in dots, at least 1. */
    display_alignment alignment; /**< @brief Where a text stands that is shorter. */
    bool still;                  /**< @brief True when a text that is longer ends in an ellipsis instead of running. */
    bool down; /**< @brief True when the lettering is turned by a quarter to the right, so the line runs down. */
} display_line;

/**
 * @brief How the picture of a line moves through it. It moves in whole dots only, because the lines between the dots would cut
 * its letters otherwise.
 *
 * The picture rests at `start`, then goes on by one dot at each step, and rests again after the last one.
 */
typedef struct {
    int start;   /**< @brief Where the picture begins, in dots from the beginning of the line. */
    int steps;   /**< @brief Number of steps until everything begins again, or 0 for a picture that rests. */
    int forward; /**< @brief Dots of each step: -1 for a text that is read from the left, 1 for the others. */
} display_run;

/**
 * @brief Makes the picture of a line. A text that is too long stands in it twice, so that it comes again behind its own end. One
 * that does not fit twice into #DISPLAY_LONGEST columns ends in an ellipsis and rests.
 * @param text      the text
 * @param line      the line
 * @param lettering how the text looks, at size 1
 * @param phosphor  color of the light
 * @param letters   help of the host with letters, or NULL
 * @param run       receives how the picture moves
 * @return the picture, as high as the lettering, or as wide for a line that runs down. display_close() releases it. NULL when a
 *         number, which has no ellipsis, is too long for any display, or when memory runs out
 */
display *display_open_line(const char *text, const display_line *line, display_lettering lettering, display_phosphor phosphor,
                           const ui_letters *letters, display_run *run);

/**
 * @brief When a picture that runs takes a step.
 * @param step the step, from 0, which is the beginning, to one more than display_run::steps, which is when all begins again
 * @return seconds since the beginning
 */
double display_run_time(int step);

/**
 * @brief Where a picture that runs is.
 * @param run     how it moves
 * @param seconds the time since it began, at least 0
 * @return its place in dots from the beginning of the line
 */
int display_run_place(display_run run, double seconds);

#endif
