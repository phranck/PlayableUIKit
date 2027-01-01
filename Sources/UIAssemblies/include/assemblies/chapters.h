/**
 * @file chapters.h
 * @brief The chapter list of the large player, with the time and ground of each chapter taken from the episode.
 *
 * The kind assembly_chapters_kind() takes an ::assembly_chapters. Its surface is the list glass from assembly_arrange().
 * The only member, #ASSEMBLY_CHAPTER_LIST, is a ::display_chapters or, on a sample page, a ::display_list.
 * The actions are those of the member. #DISPLAY_LIST_SELECTED and #DISPLAY_LIST_USED carry an index from zero.
 * On #DISPLAY_CHAPTER_SLID keep the present chapter in assembly_chapters::sliding and show the preview position from
 * assembly_position_in_span() and assembly_chapter_span(). On #DISPLAY_CHAPTER_SET go there. On #DISPLAY_CHAPTER_LEFT
 * return to the position of the sound. End the preview on either action and when the episode or list changes.
 */
#ifndef ASSEMBLIES_CHAPTERS_H
#define ASSEMBLIES_CHAPTERS_H

#include <assemblies/arrangement.h>
#include <assemblies/progress.h>
#include <displays/list.h>

/** @brief Member number of the list. See `ui/member.h` for its parts. */
#define ASSEMBLY_CHAPTER_LIST 1U

/** @brief The list. The host owns the places, timeline and texts. They are read only during ui_view_update(). */
typedef struct {
    const assembly_arrangement *places; /**< @brief Required places for a large player. */
    const assembly_timeline *timeline;  /**< @brief At most #DISPLAY_LIST_LINES chapters. NULL by default for an empty list. */
    const char *empty;                  /**< @brief UTF-8 words for an empty list, NULL by default for none. */
    double position;   /**< @brief Finite seconds from the beginning of the episode, including a preview. Zero by default. */
    uint64_t revision; /**< @brief Change with the episode, list contents or host letters. Zero by default to renew every time. */
    int chosen;        /**< @brief Chapter number from one chosen by the arrow keys. Zero by default for none. */
    int sliding;       /**< @brief Chapter number from one held by the hand. Zero by default to follow the position. */
    display_phosphor phosphor; /**< @brief Light of the display. #DISPLAY_BLUE by default. */
    bool touched;              /**< @brief True under a finger. False by default for a pointer. */
    bool strong;               /**< @brief True for more contrast on the quieter lines. False by default. */
    bool sample;               /**< @brief True for whole columns without dragging the advancing edge, as on a sample page.
                                    False by default for quarter columns. */
} assembly_chapters;

/**
 * @brief The kind of the player's chapter list.
 * @return the shared kind for ui_view_open(). It stays valid and needs no release
 */
const ui_kind *assembly_chapters_kind(void);

#endif
