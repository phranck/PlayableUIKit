/**
 * @file strip.h
 * @brief The only display on a small player, upright, lying or above the tabs of a phone.
 *
 * assembly_strip_kind() takes an ::assembly_strip. Its origin is the upper left corner of the glass.
 * The host supplies the state of playback and the levels to show. The strip gives the lettering and bars their room
 * even while the bars are absent. On the low strip of a broadcast, #CONTROL_AREA_PRESSED asks the host to switch
 * between the listener count and the time. The screen always has a single spoken description. Only on the sample
 * page does the switch have its own description as well. A finger on the touch-only switch may leave it before release.
 * On the sample page a release must be inside the switch. Canceling a press never switches the line.
 */
#ifndef ASSEMBLIES_STRIP_H
#define ASSEMBLIES_STRIP_H

#include <assemblies/arrangement.h>
#include <controls/area.h>
#include <controls/caption.h>
#include <displays/headphones.h>
#include <displays/screen.h>

/** @brief Members of the strip. See `ui/member.h` for their parts. */
enum {
    ASSEMBLY_STRIP_SCREEN = 1, /**< @brief The ::display_screen_grid with the lines and optional bars. */
    ASSEMBLY_STRIP_SIGN,       /**< @brief The ::display_headphones beside the listener count. */
    ASSEMBLY_STRIP_COUNT       /**< @brief The ::control_area that switches the second line of a broadcast. */
};

/** @brief State of the small display. The host owns the places, levels and UTF-8 strings. The strip reads them only
 * during ui_view_update(). All flags default to false. */
typedef struct {
    const assembly_arrangement *places; /**< @brief Required places from assembly_arrange() for this small plate. */
    assembly_plate plate;      /**< @brief The small plate, with its size and kind for the lettering, bars and listener area. */
    display_phosphor phosphor; /**< @brief Color of the light, #DISPLAY_BLUE by default. */
    const display_levels *levels; /**< @brief Mono levels with 1 to #DISPLAY_MOST_BANDS bands. NULL by default for no bars,
                                      also while a message replaces them or the low strip is silent and stopped. */
    const char *name;             /**< @brief Podcast name, NULL by default for none. */
    const char
        *state; /**< @brief A state in place of the time. NULL by default to show the time. An empty string clears the line. */
    const char *live;   /**< @brief Word before the time on air on a low strip, at most #CONTROL_CAPTION_BYTES with the closing
                           zero. NULL by default for no word. The strip adds the space. */
    double position;    /**< @brief Seconds heard or on air. Finite, zero by default. */
    double length;      /**< @brief Episode duration in finite seconds, zero by default where unknown. */
    uint64_t listeners; /**< @brief Number listening to a broadcast. Zero by default, keeping the time except on a sample page. */
    bool broadcast;     /**< @brief True for a broadcast with a time on air. */
    bool counts_listeners; /**< @brief True to replace that time by the listener count where possible. */
    bool paused;           /**< @brief True to hold the name still during a pause. */
    bool still;            /**< @brief True to shorten long lines and change the light without motion. */
    bool strong;           /**< @brief True for more contrast on the quieter line. */
    bool from_middle;      /**< @brief True when bars grow from the middle. */
    bool dimmed;           /**< @brief True when the bars shine less brightly, as while muted. */
    bool sample;           /**< @brief True for the fixed text margins, listener sign and spacing of a sample page. */
} assembly_strip;

/**
 * @brief The kind of the small player display.
 * @return the shared kind for ui_view_open(). It stays valid and needs no release
 */
const ui_kind *assembly_strip_kind(void);

#endif
