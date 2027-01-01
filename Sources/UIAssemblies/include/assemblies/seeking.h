/**
 * @file seeking.h
 * @brief The seek bar of the large player and the area that operates it.
 *
 * The kind assembly_seeking_kind() takes an ::assembly_seeking as its state. Its origin is the upper left corner of the glass
 * of the upper display. The player leaves it out for a broadcast or while another display covers that glass.
 *
 * Actions are those of a sliding ::control_area. #CONTROL_AREA_SLID previews a fraction of the span and #CONTROL_AREA_SET
 * requests it on release. assembly_position_in_span() gives the time in the episode. #CONTROL_AREA_LEFT ends the preview
 * without a jump. #CONTROL_AREA_RAISED and #CONTROL_AREA_LOWERED ask the host to skip ahead and back.
 */
#ifndef ASSEMBLIES_SEEKING_H
#define ASSEMBLIES_SEEKING_H

#include <assemblies/arrangement.h>
#include <assemblies/progress.h>
#include <controls/area.h>
#include <displays/seek.h>

/** @brief Members of the seek bar, whose parts `ui/member.h` names. */
enum {
    ASSEMBLY_SEEK_BAR = 1, /**< @brief The ::display_seek over the dots of the upper display. */
    ASSEMBLY_SEEK_AREA     /**< @brief The ::control_area over the bar, a slider for keys and aids. */
};

/** @brief One position in an episode. The host owns the places and chapter data, read only during ui_view_update(). */
typedef struct {
    const assembly_arrangement *places; /**< @brief Required places from assembly_arrange() for a large plate. */
    const assembly_timeline *timeline;  /**< @brief Episode for the chapter marks, or `NULL` by default for no marks. */
    assembly_span
        span;        /**< @brief The whole episode or the sample. With zero duration, the default, the bar is empty and locked. */
    double position; /**< @brief Time shown, including a preview, in finite seconds of the whole episode. Zero by default. */
    control_metal metal;       /**< @brief Metal around the display for the focus ring. #CONTROL_LIGHT by default. */
    display_phosphor phosphor; /**< @brief Light of the display. #DISPLAY_BLUE by default. */
    bool focused;              /**< @brief True while the keyboard operates the bar. False by default. */
    bool edge_to_edge;         /**< @brief True to use the whole width of the field below the time as on a sample page. By default
                                    the area includes the time and the middle of the handle follows the pointer. */
    uint64_t revision;         /**< @brief Change with the episode or its chapter starts to reuse their marks between changes.
                                    Zero by default to measure them on every update. */
} assembly_seeking;

/**
 * @brief The kind of the seek bar and its sliding area.
 * @return the shared kind for ui_view_open(). It stays valid and needs no release
 */
const ui_kind *assembly_seeking_kind(void);

#endif
