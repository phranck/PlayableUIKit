/**
 * @file player.c
 * @brief A player on one plate. Its displays and keys share the same places and the same state of the sound.
 */
#include "places.h"
#include "speaker-places.h"
#include <kit/members.h>
#include <string.h>

/** @brief Plate, cover with area, two walls and list ring, including any parts for focus. */
#define FIXED_PARTS (3 + 4 + 2 + 2 + 2)
/** @brief Each key with its ring, slot, lamp and caption, plus the speed lamps, LIVE and its lamp. */
#define KEY_PARTS (5 * ASSEMBLY_WHITE + 2 * ASSEMBLY_SPEED_LAMPS + 3)
/** @brief Two screens with their areas and extra pictures, or one and a list with all its rows for aids. */
#define DISPLAY_PARTS (2 * (DISPLAY_SCREEN_ANALYZER_LATTICE + 3) + DISPLAY_LIST_SIGHT)
/** @brief Room for every part of the player. */
#define MOST_PARTS (FIXED_PARTS + KEY_PARTS + DISPLAY_PARTS)
/** @brief Radius of the cover above the tabs. */
#define LOW_CORNER 5.0F
/** @brief How far a finger can travel from its first point and still open the small player, in points. */
#define TAP_REACH 10.0F

/** @brief The player keeps the last place of the cover to follow the pointer, even on a small plate where a press passes. */
typedef struct {
    ui_members members; /**< @brief Parts of the player, first for painting and closing. */
    ui_rect cover;      /**< @brief Last place of the cover. */
    bool pointed;       /**< @brief True with a pointer over it. */
    bool large;         /**< @brief Form in which the pointer was last over the cover. */
    ui_point start;     /**< @brief Where a finger came down on the small plate away from its keys. */
    bool taps;          /**< @brief True until the finger goes too far, leaves or loses its press. */
} remembered;

/** @brief A trial or arrangement with the places that belong to this state. */
typedef struct {
    ui_gathering *gathering;            /**< @brief Where members go. */
    const assembly_player *state;       /**< @brief The snapshot borrowed from the host. */
    const assembly_arrangement *places; /**< @brief Its places on the plate. */
    const assembly_column *column;      /**< @brief The speaker extension or the modules in place of displays. */
} panel;

/**
 * @brief Adds the metal and any edge and shadow.
 * @param player the panel
 */
static void add_plate(panel player) {
    const assembly_player *const state = player.state;
    const control_plate plate = {.metal = state->keys.metal,
                                 .lift = state->lift,
                                 .width = state->plate.width + player.column->extra,
                                 .height = state->plate.height,
                                 .corner = state->corner,
                                 .edged = state->plate.kind == ASSEMBLY_ON_MAC};
    ui_members_add(player.gathering, ASSEMBLY_PLAYER_PLATE, control_plate_kind(), &plate, -CONTROL_PLATE_ROOM,
                   -CONTROL_PLATE_ROOM);
    if (!player.places->large && !plate.edged && !state->sample && player.gathering->arranged.count > 0) {
        // On a touch plate the metal itself takes a tap wherever no key takes it first.
        player.gathering->parts[player.gathering->arranged.count - 1].touch = UI_TOUCH_TAKES;
    }
}

/**
 * @brief Adds an area and its focus ring. A ring over a list lets the list take every press.
 * @param player the panel
 * @param member its number
 * @param place area without the ring
 * @param focused true to show the ring
 */
static void add_area(panel player, uint32_t member, ui_rect place, bool focused) {
    ui_gathering *const gathering = player.gathering;
    const int first = gathering->arranged.count;
    const control_area area = {.metal = player.state->keys.metal,
                               .width = place.w,
                               .height = place.h,
                               .corner = CONTROL_RING_AREA_CORNER,
                               .focused = focused};
    ui_members_add(gathering, member, control_area_kind(), &area, place.x - CONTROL_RING_ROOM, place.y - CONTROL_RING_ROOM);
    if (gathering->arranged.count > first) {
        ui_part *const part = &gathering->parts[first];
        if (member == ASSEMBLY_PLAYER_LIST_RING) {
            part->aid.role = UI_AID_NONE;
            part->touch = UI_TOUCH_PASSES;
        } else if (!player.places->large) {
            part->touch = UI_TOUCH_PASSES;
        }
    }
}

/**
 * @brief Puts the cover in the plate. Where the wall of its slot is wider than that of the display the picture is smaller.
 * @param player the panel
 * @param pointed whether a pointer rests over the cover
 */
static void add_cover(panel player, bool pointed) {
    const assembly_player *const state = player.state;
    const ui_rect place = player.places->cover;
    const bool focused = state->focused == ASSEMBLY_PLAYER_SIZE;
    const float inset = player.places->low ? 0.0F : CONTROL_RECESS_GAP - RECESS_WALL;
    const compound_cover cover = {.metal = state->keys.metal,
                                  .picture = state->picture,
                                  .initial = state->initial != NULL ? state->initial : "",
                                  .phosphor = state->keys.phosphor,
                                  .side = place.w - 2.0F * inset,
                                  .corner = player.places->low ? LOW_CORNER : DISPLAY_CORNER - inset,
                                  .arrows = player.places->large ? CONTROL_GLASS_SMALLER : CONTROL_GLASS_LARGER,
                                  .pointed = pointed || focused,
                                  .still = state->keys.still};
    ui_members_add(player.gathering, ASSEMBLY_PLAYER_COVER, compound_cover_kind(), &cover, place.x + inset - COMPOUND_COVER_ROOM,
                   place.y + inset - COMPOUND_COVER_ROOM);
    add_area(player, ASSEMBLY_PLAYER_SIZE, place, focused);
}

/**
 * @brief Puts the wall behind a glass.
 * @param player the panel
 * @param member number of the wall
 * @param glass place of the glass
 */
static void add_wall(panel player, uint32_t member, ui_rect glass) {
    const control_recess wall = {.metal = player.state->keys.metal,
                                 .form = CONTROL_DISPLAY_RECESS,
                                 .width = glass.w,
                                 .height = glass.h,
                                 .corner = DISPLAY_CORNER};
    ui_members_add(player.gathering, member, control_recess_kind(), &wall, glass.x - CONTROL_RECESS_ROOM,
                   glass.y - CONTROL_RECESS_ROOM);
}

/**
 * @brief The upper display and its seek bar on a large plate.
 * @param player the panel
 */
static void add_readout(panel player) {
    const assembly_player *const state = player.state;
    const assembly_keys *const keys = &state->keys;
    const assembly_span episode = {.length = state->timeline.length};
    const assembly_readout readout = {.seeking = {.places = player.places,
                                                  .timeline = &state->timeline,
                                                  .span = state->excerpt.length > 0.0 ? state->excerpt : episode,
                                                  .position = state->position,
                                                  .metal = keys->metal,
                                                  .phosphor = keys->phosphor,
                                                  .focused = state->focused == ASSEMBLY_PLAYER_READOUT,
                                                  .edge_to_edge = state->sample,
                                                  .revision = state->list.revision},
                                      .kind = state->words.kind,
                                      .state = state->words.state,
                                      .name = state->words.name,
                                      .title = state->words.title,
                                      .listener_word = state->words.listener_word,
                                      .listeners = state->listeners,
                                      .broadcast = keys->broadcast,
                                      .still = keys->still || state->paused,
                                      .strong = state->strong};
    const ui_rect glass = player.places->upper.glass;
    add_wall(player, ASSEMBLY_PLAYER_UPPER_WALL, glass);
    ui_members_add(player.gathering, ASSEMBLY_PLAYER_READOUT, assembly_readout_kind(), &readout, glass.x, glass.y);
}

/**
 * @brief The only display on a small plate.
 * @param player the panel
 */
static void add_strip(panel player) {
    const assembly_player *const state = player.state;
    const assembly_keys *const keys = &state->keys;
    const char *const word = state->words.state != NULL ? state->words.state : "";
    const assembly_strip strip = {.places = player.places,
                                  .plate = state->plate,
                                  .phosphor = keys->phosphor,
                                  .levels = state->words.message == NULL ? state->levels : NULL,
                                  .name = state->words.name,
                                  .state = state->shows_state ? word : NULL,
                                  .live = state->words.live,
                                  .position = state->position,
                                  .length = state->timeline.length,
                                  .listeners = state->listeners,
                                  .broadcast = keys->broadcast,
                                  .counts_listeners = state->counts_listeners,
                                  .paused = state->paused,
                                  .still = keys->still,
                                  .strong = state->strong,
                                  .from_middle = state->from_middle,
                                  .dimmed = keys->muted,
                                  .sample = state->sample};
    const ui_rect glass = player.places->upper.glass;
    add_wall(player, ASSEMBLY_PLAYER_UPPER_WALL, glass);
    ui_members_add(player.gathering, ASSEMBLY_PLAYER_STRIP, assembly_strip_kind(), &strip, glass.x, glass.y);
}

/**
 * @brief The lower display without an open list, or with a problem covering it.
 * @param player the panel
 */
static void add_board(panel player) {
    const assembly_player *const state = player.state;
    const assembly_keys *const keys = &state->keys;
    const assembly_board board = {.places = player.places,
                                  .phosphor = keys->phosphor,
                                  .metal = keys->metal,
                                  .levels = state->levels,
                                  .channels = state->channels,
                                  .message = state->words.message,
                                  .retry = state->words.retry,
                                  .muted = state->words.muted,
                                  .quiet = state->quiet,
                                  .dimmed = keys->muted,
                                  .from_middle = state->from_middle,
                                  .still = keys->still,
                                  .focused = state->focused == ASSEMBLY_PLAYER_BOARD,
                                  .sample = state->sample};
    const ui_rect glass = player.places->lower.glass;
    add_wall(player, ASSEMBLY_PLAYER_LOWER_WALL, glass);
    ui_members_add(player.gathering, ASSEMBLY_PLAYER_BOARD, assembly_board_kind(), &board, glass.x, glass.y);
}

/**
 * @brief The list replaces the lower display or both displays, according to the plate.
 * @param player the panel
 * @param member #ASSEMBLY_PLAYER_QUEUE or #ASSEMBLY_PLAYER_CHAPTERS
 */
static void add_list(panel player, uint32_t member) {
    const assembly_player *const state = player.state;
    const assembly_player_list *const list = &state->list;
    const bool touch = state->plate.kind != ASSEMBLY_ON_MAC;
    const ui_rect glass = player.places->list.glass;
    add_wall(player, ASSEMBLY_PLAYER_LOWER_WALL, glass);
    if (member == ASSEMBLY_PLAYER_QUEUE) {
        const display_list rows = {.pane = {state->keys.phosphor, glass.w, glass.h},
                                   .form = DISPLAY_LIST_DOUBLE,
                                   .lines = list->queue,
                                   .count = list->count,
                                   .empty = state->words.empty,
                                   .chosen = list->chosen,
                                   .changes = list->changes,
                                   .touched = touch,
                                   .strong = state->strong,
                                   .twice = list->twice};
        ui_members_add(player.gathering, member, display_list_kind(), &rows, glass.x, glass.y);
    } else {
        const assembly_chapters chapters = {.places = player.places,
                                            .timeline = &state->timeline,
                                            .empty = state->words.empty,
                                            .position = state->position,
                                            .revision = list->revision,
                                            .chosen = list->chosen,
                                            .sliding = list->sliding,
                                            .phosphor = state->keys.phosphor,
                                            .touched = touch,
                                            .strong = state->strong,
                                            .sample = state->sample};
        ui_members_add(player.gathering, member, assembly_chapters_kind(), &chapters, glass.x, glass.y);
    }
    if (state->focused == member) {
        add_area(player, ASSEMBLY_PLAYER_LIST_RING, glass, true);
    }
}

/**
 * @brief Adds just the visible displays, keeping the place of a list while it is covered.
 * @param player the panel
 * @param speakers true while the speakers stand in front of the displays
 */
static void add_displays(panel player, bool speakers) {
    const uint32_t open = player.state->keys.open_list;
    uint32_t member = 0U;
    if (open == assembly_button(ASSEMBLY_KEY_NEXT)) {
        member = ASSEMBLY_PLAYER_QUEUE;
    } else if (open == assembly_button(ASSEMBLY_KEY_CHAPTERS)) {
        member = ASSEMBLY_PLAYER_CHAPTERS;
    }
    const bool list = member != 0U && player.state->words.message == NULL && player.places->large && !speakers;
    if (member != 0U && !list) {
        ui_members_cover(player.gathering, member);
    }
    if (!player.places->large) {
        add_strip(player);
        return;
    }
    if (speakers) {
        if (!player.column->covers) {
            add_readout(player);
        }
        return;
    }
    if (!list || player.places->list.glass.y > player.places->upper.glass.y) {
        add_readout(player);
    }
    if (list) {
        add_list(player, member);
    } else {
        add_board(player);
    }
}

/**
 * @brief Gathers every member of this plate.
 * @param player the panel
 * @param pointed true with the pointer on the cover
 */
static void gather(panel player, bool pointed) {
    add_plate(player);
    add_cover(player, pointed);
    const bool speakers = player.column->seen > 0 && player.state->plate.kind != ASSEMBLY_ON_MAC;
    add_displays(player, speakers);
    assembly_keys keys = player.state->keys;
    keys.places = player.places;
    if (speakers) {
        keys.open_list = 0U;
    }
    if (player.state->focused != ASSEMBLY_PLAYER_KEYS) {
        keys.focused = 0U;
    }
    ui_members_add(player.gathering, ASSEMBLY_PLAYER_KEYS, assembly_keys_kind(), &keys, 0.0F, 0.0F);
}

/**
 * @brief Whether the requested plate and all its members fit.
 * @param given an ::assembly_player
 * @return false on invalid data or refusal of a member
 */
static bool fits(const void *given) {
    const assembly_player *const state = given;
    assembly_arrangement places;
    assembly_column column;
    if (!assembly_arrange(&state->plate, state->keys.broadcast, &places) || state->timeline.count < 0 ||
        state->timeline.count > DISPLAY_LIST_LINES || (state->timeline.count > 0 && state->timeline.chapters == NULL) ||
        !isfinite(state->position) || !isfinite(state->timeline.length) || !isfinite(state->excerpt.length) ||
        !assembly_place_speakers(state, &places, &column)) {
        return false;
    }
    ui_gathering trial = ui_members_trial();
    gather((panel){&trial, state, &places, &column}, false);
    return ui_members_fit(&trial);
}

/**
 * @brief Places the raised edge over what lies in the metal.
 * @param parts parts of the whole player
 * @param count their number
 */
static void raise_edge(ui_part *parts, int count) {
    const uint32_t edge = ui_member_name(ASSEMBLY_PLAYER_PLATE, CONTROL_PLATE_EDGE);
    for (int index = 0; index < count && ui_member_number(parts[index].name) == ASSEMBLY_PLAYER_PLATE; index++) {
        if (parts[index].name == edge) {
            const ui_part part = parts[index];
            memmove(&parts[index], &parts[index + 1], (size_t)(count - index - 1) * sizeof *parts);
            parts[count - 1] = part;
            break;
        }
    }
}

/**
 * @brief Arranges the plate and its members.
 * @param memory what the player remembers
 * @param given an ::assembly_player
 * @param time now
 * @param letters help with letters
 * @param parts receives the parts of the player
 * @return the parts and time of the next change, or #UI_ARRANGED_NOT when a member fails
 */
static ui_arranged arrange(void *memory, const void *given, double time, const ui_letters *letters, ui_part *parts) {
    remembered *const kept = memory;
    const assembly_player *const state = given;
    assembly_arrangement places;
    assembly_column column;
    if (!assembly_arrange(&state->plate, state->keys.broadcast, &places) || !assembly_place_speakers(state, &places, &column)) {
        return (ui_arranged){UI_ARRANGED_NOT, INFINITY};
    }
    ui_gathering gathering = ui_members_begin(&kept->members, time, letters, parts, MOST_PARTS);
    const bool pointed = kept->pointed && kept->large == places.large;
    gather((panel){&gathering, state, &places, &column}, pointed);
    const ui_arranged result = ui_members_end(&gathering);
    if (result.count > 0) {
        kept->cover = places.cover;
        kept->large = places.large;
        kept->pointed = pointed;
        raise_edge(parts, result.count);
    }
    return result;
}

/**
 * @brief Follows a tap on a small touch plate. Once a move has gone too far, coming back cannot open the player.
 * @param kept what the player remembers
 * @param press step of the press, in points of the plate
 * @return true on release after a tap
 */
static bool taps_plate(remembered *kept, const ui_press *press) {
    if (press->step == UI_PRESS_DOWN) {
        kept->start = (ui_point){press->x, press->y};
        kept->taps = true;
    } else if (press->step == UI_PRESS_MOVED && kept->taps) {
        const float x = press->x - kept->start.x;
        const float y = press->y - kept->start.y;
        kept->taps = x * x + y * y <= TAP_REACH * TAP_REACH;
    } else if (press->step == UI_PRESS_UP || press->step == UI_PRESS_CANCELED) {
        const bool opens = kept->taps && press->step == UI_PRESS_UP;
        kept->taps = false;
        return opens;
    }
    return false;
}

/**
 * @brief Follows the pointer on the cover and passes the press to the member it belongs to.
 * @param memory what the player remembers
 * @param part what was pressed or NULL
 * @param press what happened
 * @return the member and its request as one name with the original value, or no action
 */
static ui_action press_player(void *memory, const ui_part *part, const ui_press *press) {
    remembered *const kept = memory;
    if (press->step == UI_PRESS_OVER || press->step == UI_PRESS_AWAY) {
        kept->pointed = press->step == UI_PRESS_OVER && ui_rect_contains(kept->cover, press->x, press->y);
    }
    ui_answer answer = ui_members_press(&kept->members, part, press);
    if (answer.number == ASSEMBLY_PLAYER_PLATE && taps_plate(kept, press)) {
        return (ui_action){ui_member_name(ASSEMBLY_PLAYER_SIZE, CONTROL_AREA_PRESSED), 0.0F};
    }
    if (answer.number == ASSEMBLY_PLAYER_SIZE && press->step == UI_PRESS_UP && press->x >= kept->cover.x &&
        press->y >= kept->cover.y) {
        answer.action.name = CONTROL_AREA_PRESSED;
    }
    if (answer.action.name != UI_ACTION_NONE) {
        answer.action.name = ui_member_name(answer.number, answer.action.name);
    }
    return answer.action;
}

const ui_kind *assembly_player_kind(void) {
    static const ui_kind kind = {.memory = sizeof(remembered),
                                 .most_parts = MOST_PARTS,
                                 .fits = fits,
                                 .arrange = arrange,
                                 .paint = ui_members_paint,
                                 .density = ui_members_density,
                                 .press = press_player,
                                 .close = ui_members_close};
    return &kind;
}
