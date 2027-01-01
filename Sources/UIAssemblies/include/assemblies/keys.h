/**
 * @file keys.h
 * @brief Keys of the player in their slots with captions and lamps, including the lamp of LIVE.
 *
 * The kind assembly_keys_kind() takes an ::assembly_keys. Its origin is the upper left corner of the plate.
 * The host supplies the words, names for aids and current state. Only the host acts on a request.
 *
 * A key has the member number assembly_button() of its ::assembly_key. The three colors have numbers of their own.
 * For the part that takes a press use ui_member_name() with this number and #CONTROL_KEY_CAP. The action has the same
 * number as the member and no value. Colors act on the way down and the other keys on release.
 * The colors are choices in one group. For keyboard travel only the chosen color is a stop.
 * On a color key #UI_PRESS_RAISED asks for the next color to the right, #UI_PRESS_LOWERED for the one
 * to the left. Both wrap around. The host chooses and focuses the requested color.
 */
#ifndef ASSEMBLIES_KEYS_H
#define ASSEMBLIES_KEYS_H

#include <assemblies/arrangement.h>
#include <controls/caption.h>
#include <controls/key.h>
#include <displays/display.h>

/**
 * @brief Number of a key in ::assembly_keys.
 * @param key its place, from #ASSEMBLY_KEY_BACK to #ASSEMBLY_KEY_COLORS
 * @return the member number from one, also the action of that key
 */
static inline uint32_t assembly_button(assembly_key key) { return (uint32_t)key + 1U; }

/** @brief Member numbers and actions of the three colors from left to right. */
enum {
    ASSEMBLY_AMBER = ASSEMBLY_KEY_COLORS + 1, /**< @brief Amber light. */
    ASSEMBLY_BLUE,                            /**< @brief Blue light. */
    ASSEMBLY_WHITE                            /**< @brief White light. */
};

/** @brief The keys and lamps. All flags default to false. The host owns the places and strings, read only during
 * ui_view_update(). */
typedef struct {
    const assembly_arrangement *places; /**< @brief Required places from assembly_arrange() for this form and broadcast flag. */
    control_metal metal;                /**< @brief The metal around the keys. #CONTROL_LIGHT by default. */
    display_phosphor phosphor;          /**< @brief The chosen display color. #DISPLAY_BLUE by default. */
    const ui_font *font;                /**< @brief Font of the captions. It stays open with the host for the life of the view.
                                             NULL by default to leave out all print including the signs. */
    const char *captions[ASSEMBLY_WHITE + 1]; /**< @brief UTF-8 words indexed by member number, LIVE at zero. Each defaults to
                                                 NULL for no word. Use at most #CONTROL_CAPTION_BYTES including the closing zero.
                                                   The speed keys on the sides always have signs when there is a font. */
    uint32_t focused;                         /**< @brief Member number with keyboard focus. Zero by default for none. */
    uint32_t open_list; /**< @brief Member number of CHAPTERS or UP NEXT while its list is open. Zero by default for neither. */
    int speed;          /**< @brief Lit lamp from one to #ASSEMBLY_SPEED_LAMPS. Zero by default for none. */
    int normal;         /**< @brief Green lamp for normal speed, numbered like speed. Zero by default for all white. */
    bool broadcast;     /**< @brief True for the bank of PLAY, STOP and MUTE in a broadcast. */
    bool chapters;      /**< @brief True to offer the chapter list in an episode. */
    bool queue;         /**< @brief True to offer the queue in an episode. */
    bool chat;          /**< @brief True to offer chat during a broadcast if the plate has room for it. */
    bool offers_pause;  /**< @brief True to latch PLAY while it offers a pause. */
    bool locked;        /**< @brief True while PLAY cannot be pressed. */
    bool muted;         /**< @brief True to latch MUTE and blink its yellow lamp. */
    bool speakers;      /**< @brief True to latch AIRPLAY while the speakers are shown. */
    bool elsewhere;     /**< @brief True to light AIRPLAY even while the speakers are hidden. */
    bool detached;      /**< @brief True to latch the key for a player in its own window. */
    bool on_air;        /**< @brief True to light LIVE during a broadcast, also during a pause. */
    bool pulsing;       /**< @brief True for a gentle pulse of LIVE while playing. */
    bool still;         /**< @brief True to reduce motion including the blinking of lamps. */
} assembly_keys;

/**
 * @brief The kind of the keys and lamps of a player.
 * @return the shared kind for ui_view_open(). It stays valid and needs no release
 */
const ui_kind *assembly_keys_kind(void);

#endif
