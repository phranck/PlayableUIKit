/**
 * @file member.h
 * @brief How the parts of a component within another one are named, so that a host can tell which key of a group a part belongs
 * to.
 *
 * A component that consists of others numbers them from 1, its header says how. The name of each part then holds the number of
 * its member and the name the part has within that member. A member may have members itself.
 */
#ifndef UI_MEMBER_H
#define UI_MEMBER_H

#include <stdint.h>

/**
 * @brief One more than the highest number of a member.
 *
 * A name has room for four numbers of members and a part below 16. A component with higher parts, such as a list with its lines,
 * may lie less deep. A component whose names have no room is refused.
 */
#define UI_MEMBERS 128U

/**
 * @brief The name of a part of a member.
 * @param number number of the member, 1 to below #UI_MEMBERS
 * @param part   name of the part within the member
 * @return its name within the whole component
 */
static inline uint32_t ui_member_name(uint32_t number, uint32_t part) { return part * UI_MEMBERS + number; }

/**
 * @brief The member a part belongs to.
 * @param name name of the part within the whole component
 * @return the number of the member
 */
static inline uint32_t ui_member_number(uint32_t name) { return name % UI_MEMBERS; }

/**
 * @brief The name a part has within its member.
 * @param name name of the part within the whole component
 * @return its name within the member
 */
static inline uint32_t ui_member_part(uint32_t name) { return name / UI_MEMBERS; }

#endif
