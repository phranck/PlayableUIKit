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
 * The bars of a sound are a ::display_analyzer. They change with every picture of the screen, so each of their dots is only one
 * pixel, which the host enlarges. See ui_view_density().
 *
 * Whatever has no component of its own yet, such as a scale, is drawn by the host with the commands of `displays/display.h` and
 * handed over as display_screen::drawing.
 */
#ifndef DISPLAYS_SCREEN_H
#define DISPLAYS_SCREEN_H

#include <displays/levels.h>
#include <displays/pane.h>

/** @brief The most texts of a screen. */
#define DISPLAY_SCREEN_TEXTS 16
/** @brief The most lines a text breaks into. */
#define DISPLAY_SCREEN_LINES 16
/** @brief Empty rows between two lines of one text. */
#define DISPLAY_LINE_GAP 1

/** @brief The parts of a screen besides those of its pane. */
enum {
    DISPLAY_SCREEN_TEXT = 4, /**< @brief The first text while it runs. Those behind it follow in their order. */
    /** @brief The unlit dots behind the bars of the analyzer. */
    DISPLAY_SCREEN_ANALYZER_FIELD = DISPLAY_SCREEN_TEXT + DISPLAY_SCREEN_TEXTS,
    DISPLAY_SCREEN_ANALYZER_BARS,   /**< @brief Its bars, with a pixel for each dot. Only they change with the sound. */
    DISPLAY_SCREEN_ANALYZER_LATTICE /**< @brief The lines between its dots. */
};

/** @brief The bars of a sound on a screen. */
typedef struct {
    display_area area; /**< @brief Where they lie, wholly behind the glass and at least two rows high. As many bars as fit
                            stand in its middle. */
    const display_levels *levels;   /**< @brief How high they are, only read during ui_view_update(). It may be NULL with
                                         `channels`. */
    const display_levels *channels; /**< @brief The two levels of left and right, which then stand side by side instead. NULL, the
                                         default, for one row of bars. */
    bool from_middle;               /**< @brief True for bars that grow from the middle both ways. False by default. */
    bool dimmed; /**< @brief True for weak light, such as that of a sound nobody hears. It passes in #DISPLAY_GLOW_SECONDS. False
                    by default. */
    bool still;  /**< @brief True when the light changes at once instead. False by default. */
} display_analyzer;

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
    const display_analyzer *analyzer; /**< @brief The bars of a sound, which cover what lies below them. Only read during
                                           ui_view_update(). NULL for none, the default. */
    bool spoken;                      /**< @brief True when aids read the screen, as #UI_AID_TEXT. False by default. */
} display_screen;

/**
 * @brief The kind of a screen.
 * @return the kind for ui_view_open()
 */
const ui_kind *display_screen_kind(void);

/**
 * @brief A screen with an exact number of dots at a chosen position behind the glass.
 *
 * display_screen_kind() centers as many dots as fit. Use display_screen_grid_kind() where lines determine how many rows
 * there must be, or a gap beside the dots belongs on one side. The two kinds share parts, text motion and ownership.
 */
typedef struct {
    display_screen screen; /**< @brief The screen with the actual size of the glass. Its texts and drawings start at the grid. */
    int columns;           /**< @brief Width in dots, at least one. Its display_glass_length() must fit in #UI_LONGEST. */
    int rows;              /**< @brief Height in dots with the same limits. */
    float left; /**< @brief Points from the left edge of the glass to the first dot. Zero by default. All dots must fit. */
    float top;  /**< @brief Points from the upper edge to the first dot, with the same limits and default. */
} display_screen_grid;

/**
 * @brief The screen kind for an explicit ::display_screen_grid. All part positions count from the top left of the glass.
 * @return the shared kind for ui_view_open(). It stays valid and needs no release
 */
const ui_kind *display_screen_grid_kind(void);

#endif
