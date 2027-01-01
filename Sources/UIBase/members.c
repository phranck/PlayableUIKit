/**
 * @file members.c
 * @brief Keeps the members of a component, joins their parts and tells them what belongs to them.
 */
#include <kit/members.h>
#include <stdlib.h>

/** @brief Members a list has room for at first. It doubles whenever it is full. */
#define FIRST_ROOM 8

/**
 * @brief Finds a member.
 * @param members the members
 * @param number  its number
 * @return the member, or NULL when there is none with this number
 */
static ui_member *member_numbered(const ui_members *members, uint32_t number) {
    if (number == 0U) {
        return NULL;
    }
    for (int index = 0; index < members->count; index++) {
        if (members->list[index].number == number) {
            return &members->list[index];
        }
    }
    return NULL;
}

/**
 * @brief Makes room for one more member.
 * @param members the members
 * @return false when memory runs out. The members then stay as they are
 */
static bool make_room(ui_members *members) {
    if (members->count < members->room) {
        return true;
    }
    const int room = members->room > 0 ? 2 * members->room : FIRST_ROOM;
    ui_member *const list = realloc(members->list, (size_t)room * sizeof *list);
    if (list == NULL) {
        return false;
    }
    members->list = list;
    members->room = room;
    return true;
}

/**
 * @brief Finds the member that shows a state, and opens it where it is not there yet or is of another kind.
 * @param gathering the arrangement
 * @param number    number of the member
 * @param kind      what it is
 * @return the member, or NULL when memory runs out
 */
static ui_member *member_for(const ui_gathering *gathering, uint32_t number, const ui_kind *kind) {
    ui_members *const members = gathering->members;
    ui_member *member = member_numbered(members, number);
    if (member != NULL && member->kind == kind) {
        return member;
    }
    if (member == NULL && !make_room(members)) {
        return NULL;
    }
    ui_view *const view = ui_view_open(kind, gathering->letters);
    if (view == NULL) {
        return NULL;
    }
    if (member == NULL) {
        member = &members->list[members->count++];
    } else {
        ui_view_close(member->view);
    }
    *member = (ui_member){.number = number, .kind = kind, .view = view, .before = members->highest};
    return member;
}

/**
 * @brief Adds the parts of a member to those of the whole component.
 * @param gathering the arrangement, which fails when a part has no room or no name
 * @param member    the member after its update
 */
static void add_parts(ui_gathering *gathering, const ui_member *member) {
    int count = 0;
    const ui_part *const parts = ui_view_parts(member->view, &count);
    if (count > gathering->most - gathering->arranged.count) {
        gathering->arranged.count = UI_ARRANGED_NOT;
        return;
    }
    for (int index = 0; index < count; index++) {
        if (parts[index].name > UINT32_MAX / UI_MEMBERS - 1U) {
            gathering->arranged.count = UI_ARRANGED_NOT;
            return;
        }
        ui_part part = parts[index];
        part.name = ui_member_name(member->number, part.name);
        part.place = ui_rect_moved(part.place, member->x, member->y);
        if (part.picture != UI_PICTURE_NONE) {
            part.picture += member->before;
            gathering->members->highest = part.picture > gathering->members->highest ? part.picture : gathering->members->highest;
        }
        gathering->parts[gathering->arranged.count++] = part;
    }
}

ui_gathering ui_members_begin(ui_members *members, double time, const ui_letters *letters, ui_part *parts, int most) {
    for (int index = 0; index < members->count; index++) {
        members->list[index].stays = false;
    }
    return (ui_gathering){members, letters, time, parts, most, {0, INFINITY}};
}

ui_gathering ui_members_trial(void) { return (ui_gathering){.arranged = {0, INFINITY}}; }

bool ui_members_fit(const ui_gathering *gathering) { return gathering->arranged.count != UI_ARRANGED_NOT; }

void ui_members_add(ui_gathering *gathering, uint32_t number, const ui_kind *kind, const void *state, float x, float y) {
    if (gathering->arranged.count == UI_ARRANGED_NOT) {
        return;
    }
    if (gathering->members == NULL) {
        gathering->arranged.count = kind->fits(state) ? 0 : UI_ARRANGED_NOT;
        return;
    }
    ui_member *const member = member_for(gathering, number, kind);
    if (member == NULL || !ui_view_update(member->view, state, gathering->time)) {
        gathering->arranged.count = UI_ARRANGED_NOT;
        return;
    }
    member->x = x;
    member->y = y;
    member->stays = true;
    const double next = ui_view_next(member->view);
    gathering->arranged.next = next < gathering->arranged.next ? next : gathering->arranged.next;
    add_parts(gathering, member);
}

ui_arranged ui_members_end(ui_gathering *gathering) {
    ui_members *const members = gathering->members;
    if (gathering->arranged.count == UI_ARRANGED_NOT) {
        // The parts of the last state stay, and so do the members that paint them.
        return gathering->arranged;
    }
    int kept = 0;
    for (int index = 0; index < members->count; index++) {
        if (members->list[index].stays) {
            if (kept != index) {
                members->list[kept] = members->list[index];
            }
            kept++;
        } else {
            ui_view_close(members->list[index].view);
        }
    }
    members->count = kept;
    return gathering->arranged;
}

void ui_members_paint(const void *memory, const ui_part *part, ui_target *target) {
    const ui_member *const member = member_numbered(memory, ui_member_number(part->name));
    if (member != NULL) {
        ui_view_paint_on(member->view, ui_member_part(part->name), target);
    }
}

float ui_members_density(const void *memory, uint32_t name) {
    const ui_member *const member = member_numbered(memory, ui_member_number(name));
    return member != NULL ? ui_view_density(member->view, ui_member_part(name)) : 0.0F;
}

/**
 * @brief Tells the member a pointer was over that it is gone, once it is over another one or over none.
 * @param members the members
 * @param number  the member it is over now, or 0
 * @param press   what the pointer did
 */
static void leave(ui_members *members, uint32_t number, const ui_press *press) {
    if (members->over == number) {
        return;
    }
    const ui_member *const before = member_numbered(members, members->over);
    if (before != NULL) {
        ui_press away = *press;
        away.step = UI_PRESS_AWAY;
        (void)ui_view_press(before->view, &away);
    }
    members->over = number;
}

void ui_members_cover(ui_gathering *gathering, uint32_t number) {
    ui_members *const members = gathering->members;
    if (members == NULL || !ui_members_fit(gathering)) {
        return;
    }
    ui_member *const member = member_numbered(members, number);
    if (member != NULL) {
        member->stays = true;
        if (members->over == number) {
            const ui_press away = {.step = UI_PRESS_AWAY, .time = gathering->time};
            leave(members, 0U, &away);
        }
    }
}

ui_answer ui_members_press(ui_members *members, const ui_part *part, const ui_press *press) {
    const uint32_t number = part != NULL ? ui_member_number(part->name) : 0U;
    if (press->step == UI_PRESS_OVER || press->step == UI_PRESS_AWAY) {
        leave(members, number, press);
    }
    const ui_member *const member = member_numbered(members, number);
    if (part == NULL || member == NULL) {
        return (ui_answer){0U, {UI_ACTION_NONE, 0.0F}};
    }
    ui_press own = *press;
    own.x -= member->x;
    own.y -= member->y;
    own.part = ui_member_part(part->name);
    return (ui_answer){number, ui_view_press(member->view, &own)};
}

void ui_members_close(void *memory) {
    ui_members *const members = memory;
    for (int index = 0; index < members->count; index++) {
        ui_view_close(members->list[index].view);
    }
    free(members->list);
    *members = (ui_members){0};
}
