/**
 * @file player.h
 * @brief A player on one plate. The host supplies a snapshot and acts on requests from its parts.
 *
 * assembly_player_kind() takes an ::assembly_player. Its origin is the upper left corner of the plate.
 * The shadow can reach #CONTROL_PLATE_ROOM beyond every edge. The player places the controls and displays,
 * gives them one light and keeps the parts of a list above the display it replaces.
 *
 * A part name includes its member as in `ui/member.h`. Actions use the same rule. Except for #UI_ACTION_NONE,
 * ui_member_number() identifies the member and ui_member_part() gives the action from its header. The value
 * is unchanged. For example, a press on PLAY gives #ASSEMBLY_PLAYER_KEYS and assembly_button() of #ASSEMBLY_KEY_PLAY.
 * Keyboard and aid operations use the part names on the current plate. The host supplies the spoken words,
 * changes playback, edits the queue and chooses when to change the plate.
 *
 * A tap on the small touch plate away from its keys requests the same change as the cover. A move more than ten
 * points from the first contact cancels it. On a Mac the host distinguishes clicks from window drags using screen
 * coordinates. A sample page takes clicks on the small plate from the browser.
 */
#ifndef ASSEMBLIES_PLAYER_H
#define ASSEMBLIES_PLAYER_H

#include <assemblies/board.h>
#include <assemblies/chapters.h>
#include <assemblies/keys.h>
#include <assemblies/readout.h>
#include <assemblies/speakers.h>
#include <assemblies/strip.h>
#include <compounds/cover.h>
#include <controls/plate.h>

/** @brief Members of the player. A member keeps its number across changes of form. */
enum {
    ASSEMBLY_PLAYER_PLATE = 1,  /**< @brief The ::control_plate, including any shadow and raised edge. */
    ASSEMBLY_PLAYER_COVER,      /**< @brief The ::compound_cover. */
    ASSEMBLY_PLAYER_SIZE,       /**< @brief The ::control_area over the cover. #CONTROL_AREA_PRESSED asks for the other form.
                                    The small cover leaves pointer presses to the host but still takes keys and aids. */
    ASSEMBLY_PLAYER_KEYS,       /**< @brief The ::assembly_keys with its lamps and words. */
    ASSEMBLY_PLAYER_UPPER_WALL, /**< @brief The recess of the upper or only glass. */
    ASSEMBLY_PLAYER_LOWER_WALL, /**< @brief The recess of the second glass. */
    ASSEMBLY_PLAYER_READOUT,    /**< @brief The ::assembly_readout, including the seek bar for an episode. */
    ASSEMBLY_PLAYER_STRIP,      /**< @brief The ::assembly_strip on a small plate. */
    ASSEMBLY_PLAYER_BOARD,      /**< @brief The ::assembly_board with bars or a message. */
    ASSEMBLY_PLAYER_CHAPTERS,   /**< @brief The ::assembly_chapters. */
    ASSEMBLY_PLAYER_QUEUE,      /**< @brief The ::display_list with two lines per episode. */
    ASSEMBLY_PLAYER_LIST_RING   /**< @brief The focus ring of the open list. */
};

/** @brief UTF-8 words on the displays. The host owns the strings. They need only stay valid during ui_view_update().
 * Each defaults to NULL for an empty line or no message. */
typedef struct {
    const char *kind;          /**< @brief Kind of program, with the speed where appropriate. */
    const char *state;         /**< @brief Short state of the sound. */
    const char *name;          /**< @brief Podcast name. */
    const char *title;         /**< @brief Title of the episode or broadcast. */
    const char *listener_word; /**< @brief Word beside the number of listeners, in the right grammatical form. */
    const char
        *live; /**< @brief Word before the time on air on a small phone, at most #CONTROL_CAPTION_BYTES with closing zero. */
    const char *message; /**< @brief Message instead of bars. While a list is open supply only a problem that covers it. */
    const char *retry;   /**< @brief Lit word to try again, only with a message. */
    const char *muted;   /**< @brief Word over dimmed bars on a sample page. */
    const char *empty;   /**< @brief Message in the middle of an empty list. */
} assembly_player_words;

/** @brief Data of the two lists. The host owns the rows and strings. They are read only during ui_view_update(). */
typedef struct {
    const display_list_line *queue; /**< @brief Rows of the queue, NULL by default when empty. */
    int count;                      /**< @brief Number of queue rows, zero by default through #DISPLAY_LIST_LINES. */
    int chosen;  /**< @brief Row the arrow keys chose in the open list, numbered from one. Zero by default for none. */
    int sliding; /**< @brief Chapter held while sliding the edge of its ground, numbered from one. Zero by default for none. */
    uint64_t revision; /**< @brief Change with the episode, chapters or letters, even with the list closed. Zero by default
                            to renew chapter times and seek marks on every update. */
    double twice;      /**< @brief Seconds between two clicks on a queue row. Zero by default when one click suffices. */
    bool changes;      /**< @brief True for a queue that may be rearranged. False by default. */
} assembly_player_list;

/** @brief One state for either form. The host owns all referenced data. Except for pictures and fonts, it need only stay
 * valid during ui_view_update(). All flags default to false. */
typedef struct {
    assembly_plate plate;    /**< @brief Plate to arrange. Both dimensions must leave room for #CONTROL_PLATE_ROOM on either side
                                  within #UI_LONGEST. */
    float corner;            /**< @brief Radius in points, zero by default through #UI_LONGEST. */
    control_plate_lift lift; /**< @brief Shadow of the plate, #CONTROL_PLATE_FLAT by default. */
    const ui_picture *picture; /**< @brief Cover picture, kept open by the host for the life of the view. NULL for an initial. */
    const char *initial;       /**< @brief UTF-8 initial in place of a picture. NULL by default for unlit dots. */
    assembly_keys keys;        /**< @brief Key state including light, metal, broadcast and motion settings. Leave places NULL.
                                    The player supplies them. The caption font stays open for the life of the view.
                                    Set open_list to the member number of CHAPTERS or UP NEXT, zero for neither. Leave it set
                                    while the small form, a message or the speakers hide the list to keep its scroll position. */
    assembly_player_words words; /**< @brief Texts to show in this state. */
    assembly_timeline timeline;  /**< @brief Duration and ordered chapters of an episode, up to #DISPLAY_LIST_LINES.
                                      Zero throughout by default for an unknown duration without chapters. */
    assembly_span excerpt;     /**< @brief Span of a sample in episode seconds. Zero duration by default for the whole episode. */
    assembly_player_list list; /**< @brief Open list state and queue rows. */
    double position;    /**< @brief Time to show, including any preview, in finite seconds of the whole episode or on air. Zero by
                           default. */
    uint64_t listeners; /**< @brief Listener count on air, zero by default. */
    uint32_t focused;   /**< @brief Member number with keyboard focus, zero by default for none. For the keys set keys.focused as
                           well. */
    const display_levels *levels;   /**< @brief Mono levels, 1 to #DISPLAY_MOST_BANDS bands. NULL by default for no bars. */
    const display_levels *channels; /**< @brief Two levels for left and right on the large plate instead, with the same limits.
                                        NULL by default for mono. */
    bool paused;                    /**< @brief True for a paused clock and still podcast name. */
    bool shows_state;               /**< @brief True for a state word in place of time on the small display. */
    bool counts_listeners;          /**< @brief True for listeners instead of time on the low strip of a broadcast. */
    bool from_middle;               /**< @brief True for bars that grow from the middle. */
    bool quiet;                     /**< @brief True for a dim message, as with the analyzer off. */
    bool strong;                    /**< @brief True for more contrast on quiet lines. */
    bool sample;                    /**< @brief True for the spacing, bar, list and listener conventions of the sample page. */
    assembly_speakers speakers;     /**< @brief Modules beside or over the displays when keys.speakers is true on a large plate.
                                        Zero throughout by default. Update their views with assembly_player_module(). */
} assembly_player;

/**
 * @brief The kind of the player on its plate.
 * @return the shared kind for ui_view_open(). It stays valid and needs no release
 */
const ui_kind *assembly_player_kind(void);

/**
 * @brief Places the speakers on the same plate as the player. Add the returned extra width to the host surface.
 * @param player the borrowed state given to ui_view_update()
 * @param column receives the places, all zero when closed or on failure
 * @return false for NULL, an impossible plate or invalid column data
 */
bool assembly_player_column(const assembly_player *player, assembly_column *column);

/**
 * @brief Gives a module its place and state. Keep the view of a speaker with its identity when its row changes.
 * @param player the borrowed state, with words valid through the view update and the caption font open for its lifetime
 * @param column the result of assembly_player_column() for that state
 * @param row index from zero for all together through speakers.count minus one
 * @param module receives the place and state, all zero on failure. No resources to release
 * @return false for NULL, a closed column or an invalid index
 */
bool assembly_player_module(const assembly_player *player, const assembly_column *column, int row, assembly_module *module);

#endif
