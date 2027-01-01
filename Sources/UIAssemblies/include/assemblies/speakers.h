/**
 * @file speakers.h
 * @brief A fixed module and a column of speakers that move behind an opening in the plate.
 *
 * A host keeps a compound_module_kind() view for each output by its identity, even when its row changes.
 * The first module controls them all. A notice can follow the last output. The host supplies words and
 * permissions, operates the sound and acts on requests from the views. Positions count rows.
 */
#ifndef ASSEMBLIES_SPEAKERS_H
#define ASSEMBLIES_SPEAKERS_H

#include <compounds/module.h>
#include <controls/scroll-bar.h>

/** @brief One module. Words are borrowed UTF-8 through the update of its view. Flags default to false. */
typedef struct {
    const char *name;    /**< @brief First line, NULL by default for an empty line. */
    const char *detail;  /**< @brief Second line including any pending change or problem. NULL by default for an empty line. */
    const char *caption; /**< @brief Print below the first key or the key of a notice. NULL by default for no print.
                              A notice without a caption has no key. */
    float level;         /**< @brief Level from zero, the default, through one. Ignored for a notice or an output that is off. */
    bool on;             /**< @brief True to latch the key. On the first module this means only the local device plays. */
    bool busy;           /**< @brief True while joining or leaving. */
    bool failed;         /**< @brief True to keep the display lit for a problem. */
    bool locked;         /**< @brief True when the key is unavailable. */
    bool unknown;        /**< @brief True when the fader cannot be operated because the level is unknown. */
    bool by_hand;        /**< @brief True for a level without motor travel. */
    bool snaps;          /**< @brief True for whole steps of the fader while held. */
    bool key_focus;      /**< @brief True for focus on the key. */
    bool fader_focus;    /**< @brief True for focus on the fader. */
} assembly_speaker;

/** @brief The modules of a player, in reading order. All flags default to false. */
typedef struct {
    const assembly_speaker *modules; /**< @brief Host-owned modules through the updates of their views. NULL when empty. */
    int count;       /**< @brief All rows including the fixed module and any notice. Zero by default for no column. */
    double position; /**< @brief Finite rows scrolled past, zero by default. Fractional during a drag or glide. A spring on
                          a sample page may move up to #UI_LONGEST points beyond either end. */
    bool notice;     /**< @brief True when the last row after the fixed one is a notice without a fader. */
    bool bar_focus;  /**< @brief True for focus on the scroll bar. */
    bool paging;     /**< @brief True to move the slider with the modules when turning a page. */
} assembly_speakers;

/** @brief Places in points from the upper left corner of the plate. All zero when closed. */
typedef struct {
    ui_rect drawer;         /**< @brief Clip around the whole column in the apps, panel frame on a sample page. */
    ui_rect field;          /**< @brief Area for scrolling by wheel or touch when no control is held. */
    ui_rect opening;        /**< @brief Additional clip for every module except the first. */
    ui_rect first;          /**< @brief Fixed module without #COMPOUND_MODULE_ROOM. */
    ui_rect track;          /**< @brief Track without #CONTROL_SCROLL_BAR_ROOM. Empty if everything fits. */
    ui_rect reach;          /**< @brief Press area of the track. Empty without a track. */
    float extra;            /**< @brief Additional width of a Mac plate. Zero on a touch plate. */
    float pitch;            /**< @brief Distance between the tops of adjacent modules. */
    int seen;               /**< @brief Whole modules that fit at once, including the fixed one. */
    int last;               /**< @brief Greatest number of rows that may scroll past, zero without a track. */
    double position;        /**< @brief Position in rows, limited to zero through last for the slider and aids. */
    control_scroll_bar bar; /**< @brief State for control_scroll_bar_kind() when track has a width. */
    bool covers;            /**< @brief True when the modules replace the upper display as well as the lower one. */
} assembly_column;

/** @brief One module and the place of its view. */
typedef struct {
    compound_module state; /**< @brief State for compound_module_kind(), with strings and font borrowed from the host. */
    ui_point origin;       /**< @brief Upper left corner of the view, including its room for shadows and rings. */
    bool seen;             /**< @brief True for a row in reading order. Other modules can rest while outside the opening. */
} assembly_module;

/**
 * @brief Moves the column with a finger.
 * @param column the current column
 * @param way points downwards since the last move, negative upwards
 * @return the new position in rows within the column, zero for NULL. Round to the nearest row on release
 */
double assembly_follow_speakers(const assembly_column *column, double way);

/**
 * @brief Moves the column by whole rows of a wheel, keeping the fraction for its next turn.
 * @param column the current column
 * @param way distance downwards since the last turn, negative upwards
 * @param precise true for points, false for rows
 * @param fraction host-owned remainder in rows, initially zero for each gesture. Updated in place. NULL discards fractions
 * @return the new position in rows within the column, zero for NULL
 */
double assembly_turn_speakers(const assembly_column *column, double way, bool precise, double *fraction);

#endif
