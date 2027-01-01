/**
 * @file player-controls.c
 * @brief Reading order of the player. The parts on the plate decide which controls are there.
 */
#include <assemblies/player-controls.h>
#include <ui/member.h>

/** @brief Slots in reading order. The keys after the colors are drawn in the order they are read. */
enum {
    COVER = 0,                                            /**< @brief The key over the cover. */
    COLORS = COVER + 1,                                   /**< @brief The first of the three colors. */
    WORDS = COLORS + ASSEMBLY_WHITE - ASSEMBLY_AMBER + 1, /**< @brief The name of the podcast. */
    PLACE = WORDS + 1,                                    /**< @brief The seek bar or the listener count on a sample page. */
    BOARD = PLACE + 1,                                    /**< @brief The analyzer or the open list. */
    KEYS = BOARD + 1                                      /**< @brief First of the remaining keys. */
};

/**
 * @brief Puts a key or display in reading order.
 * @param part a part with a role, except the lines of the list
 * @param next next place for an ordinary key
 * @return the slot of this part
 */
static int slot(const ui_part *part, int *next) {
    switch (ui_member_number(part->name)) {
    case ASSEMBLY_PLAYER_SIZE:
        return COVER;
    case ASSEMBLY_PLAYER_KEYS:
        if (part->aid.role == UI_AID_CHOICE) {
            return COLORS + (int)ui_member_number(ui_member_part(part->name)) - ASSEMBLY_AMBER;
        }
        return (*next)++;
    case ASSEMBLY_PLAYER_READOUT:
    case ASSEMBLY_PLAYER_STRIP:
        return part->aid.role == UI_AID_TEXT ? WORDS : PLACE;
    default:
        return BOARD;
    }
}

/**
 * @brief Whether the keyboard stops at a control.
 * @param aid role and use of the control
 * @return true for an enabled control other than words and unselected colors
 */
static bool stops(ui_aid aid) {
    return !aid.disabled && aid.role != UI_AID_TEXT && (aid.role != UI_AID_CHOICE || aid.value > 0.0F);
}

/**
 * @brief Retrieves the index of a visible line, including a line that moved while another was carried.
 * @param part the place of the line
 * @return the index in the host list
 */
static int line_index(const ui_part *part) {
    uint32_t line = ui_member_part(part->name);
    if (ui_member_number(part->name) == ASSEMBLY_PLAYER_CHAPTERS) {
        line = ui_member_part(line);
    }
    return (int)line - DISPLAY_LIST_LINE;
}

void assembly_player_controls(const ui_view *view, assembly_controls *controls) {
    *controls = (assembly_controls){0};
    int count = 0;
    const ui_part *const parts = ui_view_parts(view, &count);
    const ui_part *order[ASSEMBLY_CONTROLS] = {NULL};
    int next = KEYS;
    for (int index = 0; index < count; index++) {
        const ui_part *const part = &parts[index];
        if (part->aid.role == UI_AID_NONE) {
            continue;
        }
        const uint32_t member = ui_member_number(part->name);
        if ((member == ASSEMBLY_PLAYER_QUEUE || member == ASSEMBLY_PLAYER_CHAPTERS) && part->aid.role != UI_AID_LIST) {
            if (controls->seen == 0) {
                controls->lines = part;
                controls->first = line_index(part);
            } else if (line_index(part) != controls->first + controls->seen) {
                controls->shifted = true;
            }
            controls->seen++;
            continue;
        }
        const int position = slot(part, &next);
        if (position >= 0 && position < ASSEMBLY_CONTROLS) {
            order[position] = part;
        }
    }
    for (int index = 0; index < ASSEMBLY_CONTROLS; index++) {
        if (order[index] != NULL) {
            controls->items[controls->count++] = (assembly_control){order[index], stops(order[index]->aid)};
        }
    }
}

/**
 * @brief Whether the display that now stands for a former control takes its focus.
 * @param previous member number of that control
 * @param part part of the current plate
 * @return true for the same lower display or for a list covering the seek bar
 */
static bool follows(uint32_t previous, const ui_part *part) {
    const uint32_t member = ui_member_number(part->name);
    if (previous == ASSEMBLY_PLAYER_READOUT) {
        return part->aid.role == UI_AID_LIST;
    }
    return (previous == ASSEMBLY_PLAYER_CHAPTERS || previous == ASSEMBLY_PLAYER_QUEUE || previous == ASSEMBLY_PLAYER_BOARD) &&
           (member == ASSEMBLY_PLAYER_BOARD || part->aid.role == UI_AID_LIST);
}

uint32_t assembly_player_focus(const assembly_controls *controls, uint32_t previous) {
    if (controls == NULL || previous == UI_PART_NONE) {
        return UI_PART_NONE;
    }
    uint32_t next = UI_PART_NONE;
    for (int index = 0; index < controls->count; index++) {
        const ui_part *const part = controls->items[index].part;
        if (part->name == previous || follows(ui_member_number(previous), part)) {
            return part->name;
        }
        if (ui_member_number(part->name) == ASSEMBLY_PLAYER_KEYS) {
            const uint32_t button = ui_member_number(ui_member_part(part->name));
            if (button == assembly_button(ASSEMBLY_KEY_PLAY) || button == assembly_button(ASSEMBLY_KEY_AIRPLAY)) {
                next = part->name;
            }
        }
    }
    return next;
}

ui_rect assembly_player_row(const assembly_controls *controls, int index) {
    if (controls == NULL || controls->seen == 0 || index < 0 || index >= DISPLAY_LIST_LINES) {
        return (ui_rect){0};
    }
    const ui_part *const lines = controls->lines;
    if (controls->shifted) {
        for (int place = 0; place < controls->seen; place++) {
            if (line_index(&lines[place]) == index) {
                return lines[place].place;
            }
        }
    }
    const int row = index - controls->first;
    if (row >= 0 && row < controls->seen) {
        return lines[row].place;
    }
    return lines[row < 0 ? 0 : controls->seen - 1].place;
}
