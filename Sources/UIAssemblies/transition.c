/**
 * @file transition.c
 * @brief Motion of groups of player parts. Their own courses keep running while the groups move.
 */
#include "key-parts.h"
#include <assemblies/transition.h>
#include <math.h>
#include <ui/member.h>

/** @brief Seconds between the large and small forms, also when the extension of a Mac opens. */
#define PLATE_SECONDS 0.6
/** @brief Seconds to exchange episode and broadcast banks. */
#define MODE_SECONDS 0.5
/** @brief Brief fade when movement is reduced in the apps. */
#define STILL_SECONDS 0.12
/** @brief Fraction of the time used by the outgoing face. */
#define LEAVING 0.12
/** @brief Fraction at which a hidden key moves. */
#define RELOCATE 0.15
/** @brief Fraction at which the incoming face appears. */
#define COMING 0.25
/** @brief Fraction at which a key reappears after a hop. */
#define REAPPEAR 0.3
/** @brief Fraction at which the incoming face and hopping keys have their full light. */
#define ARRIVAL 0.65
/** @brief Time to wait for the plate to open before giving the hint. */
#define HINT_DELAY 0.35
/** @brief Duration of the hint, in seconds. */
#define HINT_SECONDS 0.55
/** @brief Fraction of the hint at which the slider turns around. */
#define HINT_PEAK 0.42

/** @brief Which groups move in this change. A phone or tablet exchanges complete players outside the plate. */
typedef enum {
    REST,      /**< @brief No movement within the plate. */
    FORM,      /**< @brief Large and small player exchange places. */
    MODE,      /**< @brief Episode and broadcast banks exchange places. */
    EXTENSION, /**< @brief The drawer at the side of a Mac opens or closes. */
    OFFER      /**< @brief Optional keys appear or disappear. */
} change;

/**
 * @brief Selects the change on the plate.
 * @param before previous state
 * @param after new state
 * @return the groups that move
 */
static change change_of(const assembly_player *before, const assembly_player *after) {
    if (before == NULL || after == NULL || (after->sample && after->keys.still)) {
        return REST;
    }
    const bool mac = after->plate.kind == ASSEMBLY_ON_MAC;
    if (before->plate.large != after->plate.large) {
        return mac ? FORM : REST;
    }
    if (!after->plate.large) {
        return REST;
    }
    const assembly_keys *const old = &before->keys;
    const assembly_keys *const now = &after->keys;
    if (old->broadcast != now->broadcast && !after->sample) {
        return MODE;
    }
    if (mac && old->speakers != now->speakers) {
        return EXTENSION;
    }
    const bool chat = now->broadcast && mac && old->chat != now->chat;
    const bool lists = !now->broadcast && (old->chapters != now->chapters || old->queue != now->queue);
    return !after->sample && !now->still && (chat || lists) ? OFFER : REST;
}

assembly_transition assembly_player_transition(const assembly_player *before, const assembly_player *after, double seconds) {
    const change what = change_of(before, after);
    if (what == REST || !isfinite(seconds) || seconds < 0.0) {
        return (assembly_transition){0};
    }
    const double plate = seconds > 0.0 ? seconds : PLATE_SECONDS;
    const double usual = what == MODE || what == OFFER ? MODE_SECONDS : plate;
    const double duration = after->keys.still ? STILL_SECONDS : usual;
    return (assembly_transition){.seconds = duration,
                                 .curve = control_curve_for(CONTROL_PACE_GLIDE),
                                 .gone = LEAVING * duration,
                                 .appear = COMING * duration,
                                 .shown = ARRIVAL * duration,
                                 .hop = RELOCATE * duration,
                                 .return_at = REAPPEAR * duration};
}

/**
 * @brief Which keys keep their place, move with the plate, or reappear beyond their neighbors.
 * @param member number within the keys
 * @param what the change on the plate
 * @return the motion of the key, its caption, lamp or slot
 */
static assembly_motion key_motion(uint32_t member, change what) {
    const uint32_t key = member > 0U && member <= TEMPO ? (member - 1U) % ASSEMBLY_WHITE + 1U : 0U;
    if (what == OFFER) {
        return key >= assembly_button(ASSEMBLY_KEY_CHAPTERS) && key <= assembly_button(ASSEMBLY_KEY_NEXT) ? ASSEMBLY_FADE
                                                                                                          : ASSEMBLY_AT_ONCE;
    }
    if (member == LIVE_WORD || member == LIVE_LIGHT) {
        return ASSEMBLY_GLIDE;
    }
    if (member == 0U || member > LIVE_LIGHT) {
        return ASSEMBLY_AT_ONCE;
    }
    if (member > TEMPO) {
        return ASSEMBLY_FADE;
    }
    const bool slot = member > SLOTS && member <= WORDS;
    const bool play = key == assembly_button(ASSEMBLY_KEY_PLAY);
    if (what == FORM) {
        if (key == assembly_button(ASSEMBLY_KEY_SHELF)) {
            return ASSEMBLY_HOP;
        }
        return play && !slot ? ASSEMBLY_GLIDE : ASSEMBLY_FADE;
    }
    if (!slot && (play || key == assembly_button(ASSEMBLY_KEY_STOP) || key == assembly_button(ASSEMBLY_KEY_MUTE))) {
        return ASSEMBLY_HOP;
    }
    return key <= assembly_button(ASSEMBLY_KEY_NEXT) ? ASSEMBLY_FADE : ASSEMBLY_GLIDE;
}

assembly_motion assembly_player_motion(const assembly_player *before, const assembly_player *after, uint32_t name) {
    const uint32_t member = ui_member_number(name);
    const change what = change_of(before, after);
    if (what == REST || member == 0U || member > ASSEMBLY_PLAYER_LIST_RING) {
        return ASSEMBLY_AT_ONCE;
    }
    if (what == EXTENSION) {
        return member == ASSEMBLY_PLAYER_PLATE ? ASSEMBLY_GLIDE : ASSEMBLY_AT_ONCE;
    }
    if (member == ASSEMBLY_PLAYER_KEYS && !after->sample) {
        return key_motion(ui_member_number(ui_member_part(name)), what);
    }
    if (what != FORM) {
        return ASSEMBLY_AT_ONCE;
    }
    if (member == ASSEMBLY_PLAYER_PLATE || member == ASSEMBLY_PLAYER_COVER || member == ASSEMBLY_PLAYER_SIZE) {
        return ASSEMBLY_GLIDE;
    }
    if (!after->sample && member == ASSEMBLY_PLAYER_UPPER_WALL) {
        return ASSEMBLY_GLIDE;
    }
    return ASSEMBLY_FADE;
}

assembly_hint assembly_speaker_hint(const assembly_player *player, const assembly_column *column) {
    if (player == NULL || column == NULL || column->last <= 0 || player->keys.still) {
        return (assembly_hint){0};
    }
    const double position = player->sample ? column->position : round(column->position);
    const float rows = position < (double)column->last ? 0.5F : -0.5F;
    return (assembly_hint){.delay = HINT_DELAY,
                           .seconds = HINT_SECONDS,
                           .peak = HINT_PEAK,
                           .modules = -rows * column->pitch,
                           .slider = rows * control_scroll_bar_travel(&column->bar) / (float)column->last,
                           .curve = control_curve_for(CONTROL_PACE_SOFT),
                           .whole = player->sample};
}
