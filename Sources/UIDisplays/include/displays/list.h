/**
 * @file list.h
 * @brief A finished display with a list of lines, such as the chapters of an episode or the episodes that play next.
 *
 * The kind display_list_kind() takes a ::display_list as its state. The surface is as large as its ::display_pane.
 *
 * The list scrolls by whole lines and does so itself: under a finger, with a wheel, along with the chosen line, and while
 * somebody carries a line to its edge. Until then it follows the present line. A new view begins with that again.
 *
 * In a list of #DISPLAY_LIST_DOUBLE a pointer lights the line it is over, and with display_list::changes it carries lines to
 * other places and removes them.
 *
 * #DISPLAY_LIST_AREA takes pointer, finger, wheel and the keys. #UI_PRESS_RAISED means the next line and #UI_PRESS_LOWERED the
 * one before it, #UI_PRESS_MOST and #UI_PRESS_LEAST the last and the first one, and #UI_PRESS_CHOSEN uses the chosen one. Aids
 * use each line in sight by its own part.
 *
 * Action indices start at zero. For the first line, #DISPLAY_LIST_SELECTED returns 0. Set display_list::chosen to 1.
 * Both display_list::chosen and display_list::present reserve 0 for no line.
 */
#ifndef DISPLAYS_LIST_H
#define DISPLAYS_LIST_H

#include <displays/pane.h>

/** @brief The most lines of a list. The value of #DISPLAY_LIST_MOVED has room for two places of so many. */
#define DISPLAY_LIST_LINES 4096
/** @brief The most lines in sight, more than the highest pane has room for. */
#define DISPLAY_LIST_SIGHT 128

/** @brief The parts of a list besides those of its pane. */
enum {
    DISPLAY_LIST_AREA = DISPLAY_PANE_FRAME,    /**< @brief The whole list, which is the frame of its pane. */
    DISPLAY_LIST_LINE = DISPLAY_PANE_SHADE + 1 /**< @brief The place of the first line for aids, without a picture. The one with
                                                  the index 1 follows, and so on. Only those in sight are there. */
};

/** @brief What a list asks its host for. */
enum {
    DISPLAY_LIST_USED = 1,  /**< @brief Use or restore line 0 through count minus one. The first line returns 0. */
    DISPLAY_LIST_SELECTED,  /**< @brief Index 0 through count minus one. Add one for display_list::chosen. */
    DISPLAY_LIST_DISCARDED, /**< @brief Remove line 0 through count minus one. The first line returns 0. */
    DISPLAY_LIST_MOVED      /**< @brief Move a line. display_list_move_of() tells which one and where. */
};

/** @brief How the lines are made. */
typedef enum {
    DISPLAY_LIST_SINGLE, /**< @brief One text and what stands behind it. The default. Lines before the present one are dim. */
    DISPLAY_LIST_DOUBLE  /**< @brief Two texts, one above the other, a number before and something behind them. */
} display_list_form;

/** @brief One line. Its texts are UTF-8 and only read during ui_view_update(). */
typedef struct {
    const char *title;  /**< @brief Its text, which loses its end where it is too long. */
    const char *above;  /**< @brief The quieter text above it. Not read for #DISPLAY_LIST_SINGLE. NULL for none, the default. */
    const char *number; /**< @brief Its number at the left edge, only read as `above`, and never for a finger. NULL for none. */
    const char *behind; /**< @brief What stands at the right edge, such as a time, or the word that brings a removed line back.
                           NULL for nothing, the default. */
    bool removed;       /**< @brief True for a line that was removed and can come back. It has neither grip nor cross. False by
                             default, and only read as `above`. */
} display_list_line;

/** @brief State of a list. */
typedef struct {
    display_pane pane;              /**< @brief Its glass, with room for one line or more. */
    display_list_form form;         /**< @brief How its lines are made. */
    const display_list_line *lines; /**< @brief The lines, only read during ui_view_update(). */
    int count;                      /**< @brief Their number, up to #DISPLAY_LIST_LINES. 0 by default. */
    const char *empty;              /**< @brief The words in the middle of a list without a line. NULL for none. */
    int present;  /**< @brief Number of the line that is heard, from 1, or 0 for none, the default. It lies on a lit ground. */
    float heard;  /**< @brief How much of the present line was heard, 0 to 1. Its ground is brighter as far as that. */
    int chosen;   /**< @brief Number of the line the arrow keys chose, from 1, or 0 for none, the default. It has a frame. */
    bool changes; /**< @brief True when somebody may move and remove lines. Only read for #DISPLAY_LIST_DOUBLE. False by default.
                   */
    bool touched; /**< @brief True under a finger. Its grips then always show, it scrolls beside them, and one touch uses a line.
                       False, the default, for a pointer. */
    bool strong;  /**< @brief True where somebody wants more contrast. False by default. */
    double twice; /**< @brief Seconds within which two clicks belong together. A pointer then uses a line with the second one. 0,
                     the default, where one is enough. */
} display_list;

/** @brief Parts of a column in the ground of the chapter that is playing. */
#define DISPLAY_CHAPTER_QUARTERS 4

/** @brief The picture of the present chapter follows the names reserved for the lines for aids. */
#define DISPLAY_CHAPTER_CURRENT (DISPLAY_LIST_LINE + DISPLAY_LIST_LINES)

/** @brief Actions of a chapter list in addition to those of a list. */
enum {
    DISPLAY_CHAPTER_SLID = DISPLAY_LIST_MOVED + 1, /**< @brief Preview the fraction ui_action::value of the present chapter. */
    DISPLAY_CHAPTER_SET,                           /**< @brief Go to the fraction ui_action::value of that chapter on release. */
    DISPLAY_CHAPTER_LEFT                           /**< @brief End the preview without a jump. No value. */
};

/**
 * @brief A list in which the current chapter has a picture of its own.
 *
 * The host owns the lines and strings for the duration of ui_view_update(). While a hand moves the edge, keep the same
 * present line and supply the preview as the step. A change of revision or the loss of that line drops the press.
 * The host then ends the preview itself. With a revision, updates of the step alone leave every other line untouched.
 */
typedef struct {
    display_list list; /**< @brief A #DISPLAY_LIST_SINGLE. Its heard fraction stays zero. The step gives the precise edge. */
    int step;          /**< @brief Quarters heard, from zero by default through display_chapter_steps() of the pane's columns. */
    uint64_t revision; /**< @brief Change this number when the episode, list contents or host letters change. Zero by default
                           to redraw all lines on every update. */
    bool draggable;    /**< @brief True with known episode and chapter lengths. False by default for a plain press. */
    bool centered;     /**< @brief True to center the dots vertically, otherwise start at #DISPLAY_PAD, the default. */
} display_chapters;

/**
 * @brief Steps of the moving edge in the present chapter.
 * @param columns number of columns of dots in the whole display
 * @return the number of quarter columns in the ground, zero without room or above #DISPLAY_LONGEST
 */
int display_chapter_steps(int columns);

/**
 * @brief The kind of a chapter list with a moving edge. It takes a ::display_chapters as its state.
 * @return the shared kind for ui_view_open(). It stays valid and needs no release
 */
const ui_kind *display_chapters_kind(void);

/** @brief Where a line goes. */
typedef struct {
    int from; /**< @brief Original index, starting at 0. */
    int to;   /**< @brief Final index, starting at 0. */
} display_list_move;

/**
 * @brief What an action #DISPLAY_LIST_MOVED asks for.
 * @param value its ui_action::value
 * @return both indices from 0 to count minus one. Moving the first line to third gives from 0 and to 2
 */
display_list_move display_list_move_of(float value);

/**
 * @brief How many lines of a list have room in its pane, whether it has as many or not.
 * @param list the list
 * @return the lines, 0 when there is no room for one
 */
int display_list_sight(const display_list *list);

/**
 * @brief The kind of a list.
 * @return the kind for ui_view_open()
 */
const ui_kind *display_list_kind(void);

#endif
