/**
 * @file readout.h
 * @brief The upper display of the large player. Its words, times and seek bar follow from one state.
 *
 * The kind assembly_readout_kind() takes an ::assembly_readout. The surface is the glass of the upper display from
 * assembly_arrange(). Aids read the screen and operate the seek bar separately. The actions are those of
 * assembly_seeking_kind(). A broadcast has no seek bar. The sample page sets assembly_seeking::edge_to_edge. Its lines
 * share the free rows evenly, its listener count follows the width of its word and the time left counts whole seconds heard.
 */
#ifndef ASSEMBLIES_READOUT_H
#define ASSEMBLIES_READOUT_H

#include <assemblies/seeking.h>
#include <displays/screen.h>

/** @brief Members of the upper display. See `ui/member.h` for their parts. */
enum {
    ASSEMBLY_READOUT_SCREEN = 1, /**< @brief The ::display_screen_grid with the words and times. */
    ASSEMBLY_READOUT_SEEK        /**< @brief The ::assembly_seeking for an episode. */
};

/**
 * @brief State of the upper display. The host owns the places, chapters and translated UTF-8 texts. They are read only
 * during ui_view_update(). Each optional text defaults to `NULL` for an empty line.
 */
typedef struct {
    assembly_seeking seeking;  /**< @brief Places, light and time. For a broadcast the time is the time on air in seconds.
                                    For an episode set the span to the whole episode or the sample. */
    const char *kind;          /**< @brief Kind of program, with the playback speed where appropriate. */
    const char *state;         /**< @brief Short state of the sound at the right. */
    const char *name;          /**< @brief Name of the podcast. */
    const char *title;         /**< @brief Title of the episode or broadcast. */
    const char *listener_word; /**< @brief Word after the listener count, already in the right grammatical form. */
    uint64_t listeners;        /**< @brief Listeners to a broadcast. Zero by default, hiding both number and word. */
    bool broadcast;            /**< @brief True to show time on air and listeners. False by default for an episode. */
    bool still;                /**< @brief True when text should stand still, including during a pause. False by default. */
    bool strong;               /**< @brief True for more contrast on the quieter lines. False by default. */
} assembly_readout;

/**
 * @brief The kind of the upper player display.
 * @return the shared kind for ui_view_open(). It stays valid and needs no release
 */
const ui_kind *assembly_readout_kind(void);

#endif
