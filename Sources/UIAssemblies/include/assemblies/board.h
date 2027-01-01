/**
 * @file board.h
 * @brief The lower display of a large player while it shows the analyzer or a message.
 *
 * assembly_board_kind() takes an ::assembly_board. Its origin is the upper left corner of the lower glass.
 * The host chooses the message and supplies the spoken name of the display. A message takes the place of the analyzer
 * and only one with a retry word acts. A sample page takes no presses on the glass. It can show a word over dimmed bars.
 */
#ifndef ASSEMBLIES_BOARD_H
#define ASSEMBLIES_BOARD_H

#include <assemblies/arrangement.h>
#include <controls/area.h>
#include <displays/message.h>
#include <displays/screen.h>

/** @brief Members of the board. See `ui/member.h` for their parts. */
enum {
    ASSEMBLY_BOARD_SCREEN = 1, /**< @brief The glass with the optional analyzer. */
    ASSEMBLY_BOARD_NOTICE,     /**< @brief The ::display_notice on the glass. */
    ASSEMBLY_BOARD_AREA        /**< @brief The ::control_area over the glass, a button for keys and aids. */
};

/** @brief Requests to the host on release or operation by keyboard or aid. Neither has a value. */
enum {
    ASSEMBLY_BOARD_STYLE = 1, /**< @brief Choose the next style of the analyzer. */
    ASSEMBLY_BOARD_RETRY      /**< @brief Try again after a failure. */
};

/** @brief State of the lower display. The host owns the places, levels and UTF-8 words. They are read only during
 * ui_view_update(). All flags default to false. */
typedef struct {
    const assembly_arrangement *places; /**< @brief Required places from assembly_arrange() for a large player. */
    display_phosphor phosphor;          /**< @brief Color of the light, #DISPLAY_BLUE by default. */
    control_metal metal;                /**< @brief Metal around the focus ring, #CONTROL_LIGHT by default. */
    const display_levels *levels;   /**< @brief Mono levels with 1 to #DISPLAY_MOST_BANDS bands. NULL by default for no bars. */
    const display_levels *channels; /**< @brief Two levels for left and right with the same limits, instead of mono levels.
                                       NULL by default for mono. */
    const char *message;            /**< @brief Message instead of bars. NULL by default for the analyzer. */
    const char
        *retry; /**< @brief Word to try again below the message. NULL by default for no retry. Ignored without a message. */
    const char *muted; /**< @brief Optional word over dimmed bars on a sample page. NULL by default for none. */
    bool quiet;        /**< @brief True for a dim message, as with the analyzer off. A retry is always bright. */
    bool dimmed;       /**< @brief True when the bars shine less brightly, as while muted. */
    bool from_middle;  /**< @brief True when the bars grow from the middle. */
    bool still;        /**< @brief True to change the light without motion. */
    bool focused;      /**< @brief True while the keyboard is on the display. Ignored on sample pages. */
    bool sample;       /**< @brief True for a sample page, with shortened messages and no active area on the glass. */
} assembly_board;

/**
 * @brief The kind of the lower player display.
 * @return the shared kind for ui_view_open(). It stays valid and needs no release
 */
const ui_kind *assembly_board_kind(void);

#endif
