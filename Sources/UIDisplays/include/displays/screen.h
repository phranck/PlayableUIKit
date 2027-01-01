/**
 * @file screen.h
 * @brief A finished display with texts: they stand still, break into several lines, or run when they are too long.
 *
 * The kind display_screen_kind() takes a ::display_screen as its state. The surface is as large as its ::display_pane. Nobody can
 * operate a screen, and every press passes.
 *
 * A text that runs is a part of its own, so a step of it only changes a small picture. ui_view_next() tells when the next step
 * comes. A host that shows less motion sets display_line::still, and the text then ends in an ellipsis.
 *
 * Whatever has no component of its own yet, such as a scale, is drawn by the host with the commands of `displays/display.h` and
 * handed over as display_screen::drawing.
 */
#ifndef DISPLAYS_SCREEN_H
#define DISPLAYS_SCREEN_H

#include <displays/pane.h>

/** @brief The most texts of a screen. */
#define DISPLAY_SCREEN_TEXTS 16
/** @brief The most lines a text breaks into. */
#define DISPLAY_SCREEN_LINES 16
/** @brief Empty rows between two lines of one text. */
#define DISPLAY_LINE_GAP 1

/** @brief The parts of a screen besides those of its pane. */
enum {
    DISPLAY_SCREEN_TEXT = 4 /**< @brief The first text while it runs. Those behind it follow in their order. */
};

/** @brief A text on a screen. */
typedef struct {
    const char *text;            /**< @brief The text in UTF-8, only read during ui_view_update(). An empty one shows nothing. One
                                      that display_open_line() cannot run through a display ends in an ellipsis. */
    int column;                  /**< @brief First column of its line, from -#DISPLAY_LONGEST to #DISPLAY_LONGEST. */
    int row;                     /**< @brief Upper row of its line, likewise. */
    display_line line;           /**< @brief The room it has, and where it stands there. */
    display_lettering lettering; /**< @brief How it looks. display_lettering::size is not read, because every line has size 1. */
    int lines; /**< @brief The most lines it breaks into, up to #DISPLAY_SCREEN_LINES. 0 and 1, the default, keep it on one line.
                    With more of them it breaks at its blanks, never runs, and ends in an ellipsis when there are not enough. A
                    line that runs down has only one. */
} display_text;

/** @brief State of a screen. */
typedef struct {
    display_pane pane;         /**< @brief Its glass. */
    const display_text *texts; /**< @brief Its texts, only read during ui_view_update(). */
    int count;                 /**< @brief Their number, up to #DISPLAY_SCREEN_TEXTS. 0 by default. */
    const display *drawing;    /**< @brief What else it shows, below the texts and from the upper left dot. Only read during
                                    ui_view_update(). NULL for nothing, the default. */
    bool spoken;               /**< @brief True when aids read the screen, as #UI_AID_TEXT. False by default. */
} display_screen;

/**
 * @brief The kind of a screen.
 * @return the kind for ui_view_open()
 */
const ui_kind *display_screen_kind(void);

#endif
