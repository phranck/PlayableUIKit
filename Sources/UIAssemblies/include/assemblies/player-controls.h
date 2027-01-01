/**
 * @file player-controls.h
 * @brief Reading order, keyboard stops and the places of the lines of an open player list.
 *
 * A host uses assembly_player_controls() after ui_view_update() to find controls in reading order. Group the adjacent
 * color keys together where the system offers radio groups. A list is one control with the lines of the host as its
 * children, including those outside the glass. Use assembly_player_row() for their places. The host keeps their names,
 * actions and identities. On a touch screen expose the children of a nonempty group or list individually.
 * Controls of the separate speaker views follow in the order of the modules, then the scroll bar if enabled.
 */
#ifndef ASSEMBLIES_PLAYER_CONTROLS_H
#define ASSEMBLIES_PLAYER_CONTROLS_H

#include <assemblies/player.h>

/** @brief Room for every key, the cover, the name of the podcast, the seek bar and the lower display. */
#define ASSEMBLY_CONTROLS (ASSEMBLY_WHITE + 4)

/** @brief One control on the current plate. */
typedef struct {
    const ui_part *part; /**< @brief Part of the view. Its name is also the address for ui_view_press(). */
    bool stop;           /**< @brief True for a keyboard stop. Disabled controls, words and unselected colors are passed over. */
} assembly_control;

/** @brief Controls of the player in reading order. All pointers belong to the view and last until its next update or close. */
typedef struct {
    assembly_control items[ASSEMBLY_CONTROLS]; /**< @brief The controls from the cover through the last key. */
    int count;                                 /**< @brief Entries in items, zero through #ASSEMBLY_CONTROLS. */
    const ui_part *lines;                      /**< @brief Visible lines of the open list in display order. NULL without lines. */
    int seen;                                  /**< @brief Number of visible lines, zero through #DISPLAY_LIST_SIGHT. */
    int first;    /**< @brief Index in the host list of the first visible line, or zero without lines. */
    bool shifted; /**< @brief True while carrying a row has changed the order of the visible lines. */
} assembly_controls;

/**
 * @brief Collects the controls of a player without its speaker views.
 * @param view a view of assembly_player_kind() after ui_view_update(), or NULL for none
 * @param controls receives the controls, all zero without a player. The caller owns this storage and releases no resources
 */
void assembly_player_controls(const ui_view *view, assembly_controls *controls);

/**
 * @brief Follows the keyboard focus when a plate changes. The board and its lists are one stop.
 * @param controls the borrowed result of assembly_player_controls() for the new plate, or NULL
 * @param previous name of a focused part of the player on the old plate, #UI_PART_NONE for none
 * @return the name to focus, #UI_PART_NONE without controls or a previous focus. A covered seek bar passes focus to the
 *         list. A lost control passes it to AIRPLAY on a large plate and to PLAY on a small one
 */
uint32_t assembly_player_focus(const assembly_controls *controls, uint32_t previous);

/**
 * @brief Finds the place of a line for aids. A line outside the glass has the place of the nearest one in sight.
 * @param controls the borrowed result of assembly_player_controls() for this plate, or NULL
 * @param index index of a line in the host list, zero through #DISPLAY_LIST_LINES minus one
 * @return its rectangle on the plate in points, all zero without visible lines or for an index outside these limits
 */
ui_rect assembly_player_row(const assembly_controls *controls, int index);

#endif
