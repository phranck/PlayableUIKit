/**
 * @file members.h
 * @brief How a component consists of others: it hands each of them a state, and shows their parts as its own.
 *
 * A component of this sort draws nothing. Its ui_kind::arrange calls ui_members_begin(), then ui_members_add() for each member
 * from back to front, and returns what ui_members_end() gives. Its ui_kind::press calls ui_members_press(). When a ::ui_members
 * is the first field of its memory, ui_members_paint() is its ui_kind::paint and ui_members_close() its ui_kind::close.
 *
 * Its ui_kind::fits adds the same members to a trial of ui_members_trial() and returns what ui_members_fit() says. So one
 * function of the component names its members for both.
 */
#ifndef KIT_MEMBERS_H
#define KIT_MEMBERS_H

#include <kit/kind.h>
#include <ui/member.h>

/** @brief A component within another one. */
typedef struct {
    uint32_t number;     /**< @brief Its number, 1 to below #UI_MEMBERS. It stays the same as long as the member is there. */
    const ui_kind *kind; /**< @brief What it is. */
    ui_view *view;       /**< @brief The member itself. */
    float x;             /**< @brief Where the surface of the member begins, on that of the whole component. */
    float y;             /**< @brief The same downwards. */
    uint32_t before;     /**< @brief The highest number of a picture before this member came. Those of its own follow. */
    bool stays;          /**< @brief True once the present state has it. */
} ui_member;

/** @brief The members of a component. Zero throughout stands for none. */
typedef struct {
    ui_member *list;  /**< @brief The members, NULL before the first one. ui_members_close() releases it. */
    int count;        /**< @brief Number of members. */
    int room;         /**< @brief Number of members `list` has room for. */
    uint32_t highest; /**< @brief The highest number a picture ever had, so that no number comes back for another picture. */
    uint32_t over;    /**< @brief Number of the member a pointer is over, 0 for none. */
} ui_members;

/** @brief An arrangement of members on its way. ui_members_begin() fills it. */
typedef struct {
    ui_members *members;       /**< @brief The members, or NULL for a trial, which only asks whether their states can be shown. */
    const ui_letters *letters; /**< @brief Help of the host with letters. */
    double time;               /**< @brief The time of the host in seconds. */
    ui_part *parts;            /**< @brief Receives the parts. */
    int most;                  /**< @brief Room of `parts`. */
    ui_arranged arranged;      /**< @brief The parts so far, or #UI_ARRANGED_NOT once something failed. */
} ui_gathering;

/** @brief What a member asks for. */
typedef struct {
    uint32_t number;  /**< @brief Number of the member, or 0 for none. */
    ui_action action; /**< @brief Its action, as its own header names it. */
} ui_answer;

/**
 * @brief Begins to arrange the members for a new state.
 * @param members the members so far
 * @param time    the time of the host in seconds
 * @param letters help of the host with letters
 * @param parts   receives their parts
 * @param most    room of `parts`, the ui_kind::most_parts of the whole component
 * @return the arrangement for ui_members_add()
 */
ui_gathering ui_members_begin(ui_members *members, double time, const ui_letters *letters, ui_part *parts, int most);

/**
 * @brief Begins a trial: ui_members_add() then only asks each kind whether it can show its state.
 * @return the arrangement for ui_members_add() and ui_members_fit()
 */
ui_gathering ui_members_trial(void);

/**
 * @brief Ends a trial.
 * @param gathering the arrangement of ui_members_trial()
 * @return false when a member refused its state
 */
bool ui_members_fit(const ui_gathering *gathering);

/**
 * @brief Shows a member in front of those before it. One with the same number and kind goes on, and every other one begins anew.
 *
 * Nothing is added any more once a member failed. ui_members_end() then says so.
 *
 * @param gathering the arrangement
 * @param number    number of the member, 1 to below #UI_MEMBERS, each once
 * @param kind      what it is
 * @param state     its state. One that its ui_kind::fits refuses makes the whole arrangement fail
 * @param x         where its surface begins, on that of the whole component
 * @param y         the same downwards
 */
void ui_members_add(ui_gathering *gathering, uint32_t number, const ui_kind *kind, const void *state, float x, float y);

/**
 * @brief Keeps a member that is covered, without updating it or showing any of its parts.
 *
 * A pointer over the member leaves it. A press loses its part and is canceled by the surrounding view as usual.
 * The member remains with the component until an arrangement neither shows it nor keeps it covered.
 *
 * @param gathering the arrangement. A trial or a failed arrangement does nothing
 * @param number member number, 1 to below #UI_MEMBERS. An absent member stays absent
 */
void ui_members_cover(ui_gathering *gathering, uint32_t number);

/**
 * @brief Ends the arrangement and releases the members the new state no longer has.
 * @param gathering the arrangement
 * @return the parts and the time of the next change, or #UI_ARRANGED_NOT when there were too many parts or memory ran out
 */
ui_arranged ui_members_end(ui_gathering *gathering);

/**
 * @brief Paints a part of a member, as ui_kind::paint says.
 * @param memory a component whose first field is a ::ui_members
 * @param part   the part
 * @param target its clear picture
 */
void ui_members_paint(const void *memory, const ui_part *part, ui_target *target);

/**
 * @brief Gives a member the question about the density of its picture. Use as ui_kind::density with ui_members_paint().
 * @param memory the members
 * @param name name of the part within the whole component
 * @return pixels per point, zero without a member or a fixed density
 */
float ui_members_density(const void *memory, uint32_t name);

/**
 * @brief Hands a press on to the member it belongs to. A pointer that went on to another member leaves the one before.
 * @param members the members
 * @param part    the part, or NULL, as ui_kind::press gets it
 * @param press   what happened, on the surface of the whole component
 * @return what the member asks for
 */
ui_answer ui_members_press(ui_members *members, const ui_part *part, const ui_press *press);

/**
 * @brief Releases all members, as ui_kind::close says.
 * @param memory a component whose first field is a ::ui_members
 */
void ui_members_close(void *memory);

#endif
