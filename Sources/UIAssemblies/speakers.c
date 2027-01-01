/**
 * @file speakers.c
 * @brief A player keeps the first speaker module in place and moves the others together with the slider.
 */
#include "places.h"
#include "speaker-places.h"

/** @brief Greatest number of whole modules on a Mac. */
#define MAC_MODULES 6
/** @brief Gap on either side of the modules in an extension. */
#define MAC_GAP 14.0F
/** @brief How far the drawer stays inside the edge of a Mac plate. */
#define DRAWER_INSET 8.0F
/** @brief Height of the drawer behind a Mac plate. */
#define DRAWER_HEIGHT 1500.0F
/** @brief Metal between the bottom of the opening and the edge of a Mac plate. */
#define PLATE_WALL 1.5F
/** @brief Gap before the bar over the displays of a touch plate. */
#define TOUCH_GAP 12.0F
/** @brief Extra room for the light beside a module on a touch sample. */
#define SAMPLE_SIDE 4.0F
/** @brief Extra room for the light below the last module on a touch sample. */
#define SAMPLE_BOTTOM 11.0F
/** @brief Additional reach to the left of the track on a touch sample. */
#define SAMPLE_BEFORE 11.0F
/** @brief Additional reach to the right of that track. */
#define SAMPLE_AFTER 16.0F
/** @brief Additional reach around the key of a sample. */
#define SAMPLE_KEY 3.0F
/** @brief Seconds to move one page of modules. */
#define PAGE_TIME 0.35

/**
 * @brief Limits a position to the rows of an open column.
 * @param position rows above the first moving module
 * @param last greatest possible position
 * @return the position from zero through last
 */
static double within(double position, int last) { return fmin(fmax(position, 0.0), (double)last); }

/**
 * @brief Places the track beside the rows that move.
 * @param player the state
 * @param column the column
 * @param gap metal between modules and track
 */
static void place_bar(const assembly_player *player, assembly_column *column, float gap) {
    const float top = column->first.y + column->pitch;
    const float height = (float)(column->seen - 2) * column->pitch + COMPOUND_MODULE_HEIGHT;
    const float left = assembly_right_of(column->first) + gap;
    const bool sample = player->sample;
    const bool touch = sample && player->plate.kind != ASSEMBLY_ON_MAC;
    const float before = touch ? SAMPLE_BEFORE : CONTROL_SCROLL_BAR_REACH;
    const float after = touch ? SAMPLE_AFTER : CONTROL_SCROLL_BAR_REACH;
    const float ends = sample ? 0.0F : CONTROL_SCROLL_BAR_REACH;
    column->track = (ui_rect){left, top, CONTROL_SCROLL_BAR_WIDTH, height};
    column->reach = (ui_rect){left - before, top - ends, CONTROL_SCROLL_BAR_WIDTH + before + after, height + 2.0F * ends};
    column->bar = (control_scroll_bar){.metal = player->keys.metal,
                                       .height = height,
                                       .rows = player->speakers.count - 1,
                                       .seen = column->seen - 1,
                                       .position = (float)column->position,
                                       .seconds = player->speakers.paging && !player->keys.still ? PAGE_TIME : 0.0,
                                       .focused = player->speakers.bar_focus};
}

/**
 * @brief Places the fixed module and the two clips around the moving ones.
 * @param player the state
 * @param places places on the plate
 * @param column the column with its pitch and number of rows
 */
static void place_modules(const assembly_player *player, const assembly_arrangement *places, assembly_column *column) {
    const float edge = MAC_METAL_EDGE;
    const bool mac = player->plate.kind == ASSEMBLY_ON_MAC;
    const bool sample = player->sample;
    const ui_rect area = places->speakers;
    const float gap = mac ? MAC_GAP : TOUCH_GAP;
    const float bar = column->last > 0 ? gap + CONTROL_SCROLL_BAR_WIDTH : 0.0F;
    const float width = mac ? COMPOUND_MODULE_WIDTH : area.w + 2.0F * RECESS_WALL - bar;
    const float left = mac ? player->plate.width + MAC_GAP : area.x - RECESS_WALL;
    const float top = mac ? edge : area.y - RECESS_WALL;
    const float height = (float)column->seen * column->pitch;
    const float start = top + COMPOUND_MODULE_HEIGHT + MODULE_GAP / 2.0F;
    float end = top + height - RECESS_WALL;
    float side = edge / 2.0F;
    column->first = (ui_rect){left, top, width, COMPOUND_MODULE_HEIGHT};
    if (mac) {
        column->extra = MAC_GAP + width + bar + edge;
        column->drawer = (ui_rect){player->plate.width - DRAWER_INSET, 0.0F, column->extra, DRAWER_HEIGHT};
        column->field = (ui_rect){player->plate.width, 0.0F, column->extra, player->plate.height};
        end = fminf(end, player->plate.height - PLATE_WALL);
        if (sample) {
            side = ceilf(side);
            const float panel = floorf(left - side);
            column->drawer = (ui_rect){panel, 0.0F, player->plate.width + column->extra - panel, player->plate.height};
            column->field = column->drawer;
        }
    } else {
        const ui_rect upper = places->upper.glass;
        column->covers = area.y < upper.y + upper.h * (sample ? 1.0F : 0.5F);
        column->drawer = (ui_rect){0.0F, 0.0F, assembly_right_of(area) + edge, assembly_bottom_of(area) + edge};
        column->field = area;
        if (sample) {
            side = SAMPLE_SIDE;
            end = top + height - MODULE_GAP + fminf(MODULE_GAP - RECESS_WALL, SAMPLE_BOTTOM);
            column->drawer = (ui_rect){left, top, width + bar, height - MODULE_GAP};
            column->field = column->drawer;
        }
    }
    column->opening = (ui_rect){left - side, start, width + 2.0F * side, end - start};
    if (column->last > 0) {
        place_bar(player, column, gap);
    }
}

bool assembly_place_speakers(const assembly_player *player, const assembly_arrangement *places, assembly_column *column) {
    *column = (assembly_column){0};
    const assembly_speakers *const speakers = &player->speakers;
    if (!places->large || !player->keys.speakers || speakers->count == 0) {
        return true;
    }
    if (speakers->count < (speakers->notice ? 2 : 1) || speakers->modules == NULL || !isfinite(speakers->position)) {
        return false;
    }
    const float pitch = COMPOUND_MODULE_HEIGHT + MODULE_GAP;
    const float room = player->plate.height - 2.0F * MAC_METAL_EDGE;
    const int seen = player->plate.kind == ASSEMBLY_ON_MAC
                         ? (int)fminf(fmaxf(floorf((room + MODULE_GAP) / pitch), 2.0F), (float)MAC_MODULES)
                         : places->modules;
    if (seen < 2) {
        return false;
    }
    column->seen = seen;
    column->pitch = pitch;
    column->last = speakers->count > seen ? speakers->count - seen : 0;
    column->position = within(speakers->position, column->last);
    if (player->sample && fabs(speakers->position - column->position) * (double)pitch > (double)UI_LONGEST) {
        return false;
    }
    place_modules(player, places, column);
    return column->opening.h > 0.0F && ui_side_fits(column->first.w, COMPOUND_MODULE_ROOM);
}

bool assembly_player_column(const assembly_player *player, assembly_column *column) {
    if (column == NULL) {
        return false;
    }
    assembly_arrangement places;
    if (player == NULL || !assembly_arrange(&player->plate, player->keys.broadcast, &places) ||
        !assembly_place_speakers(player, &places, column)) {
        *column = (assembly_column){0};
        return false;
    }
    return true;
}

/**
 * @brief Makes the state of a module. The first fader shows the overall level even when the local key is up.
 * @param player the state
 * @param row the row from zero
 * @param width the module width
 * @return the state with words and font borrowed from the player
 */
static compound_module module_for(const assembly_player *player, int row, float width) {
    const assembly_speakers *const speakers = &player->speakers;
    const assembly_speaker *const item = &speakers->modules[row];
    const bool notice = speakers->notice && row == speakers->count - 1;
    const bool output = row != 0 && !notice;
    const bool lit = item->on || item->busy;
    const bool adjustable = !item->unknown && (!player->sample || !output || item->on);
    const float side = CONTROL_DISH_SIDE + 2.0F * SAMPLE_KEY;
    return (compound_module){.metal = player->keys.metal,
                             .phosphor = player->keys.phosphor,
                             .width = width,
                             .name = item->name != NULL ? item->name : "",
                             .detail = item->detail != NULL ? item->detail : "",
                             .lit = !output || lit || item->failed,
                             .strong = player->strong,
                             .still = player->keys.still,
                             .has_key = !notice || item->caption != NULL,
                             .key = {.color = output ? CONTROL_GREEN_CAP : CONTROL_GRAY_CAP,
                                     .use = notice ? CONTROL_ACTS : CONTROL_SWITCHES,
                                     .down = item->on,
                                     .on = item->on,
                                     .focused = item->key_focus,
                                     .locked = item->locked,
                                     .reach = player->sample ? (ui_rect){-SAMPLE_KEY, -SAMPLE_KEY, side, side} : (ui_rect){0}},
                             .lamp = {.there = true,
                                      .color = notice ? CONTROL_WHITE_LIGHT : CONTROL_GREEN_LIGHT,
                                      .strength = lit ? 1.0F : 0.0F,
                                      .blinks = item->busy},
                             .font = player->keys.font,
                             .caption = !output && player->keys.font != NULL ? item->caption : NULL,
                             .has_fader = !notice,
                             .fader = {.level = row == 0 || item->on ? item->level : 0.0F,
                                       .by_hand = item->by_hand,
                                       .snaps = item->snaps,
                                       .locked = !adjustable,
                                       .focused = item->fader_focus}};
}

bool assembly_player_module(const assembly_player *player, const assembly_column *column, int row, assembly_module *module) {
    if (module == NULL) {
        return false;
    }
    *module = (assembly_module){0};
    if (player == NULL || column == NULL || column->seen < 2 || row < 0 || row >= player->speakers.count ||
        player->speakers.modules == NULL) {
        return false;
    }
    const double pitch = (double)column->pitch;
    const double offset = player->sample ? (double)row * pitch - floor(player->speakers.position * pitch * 2.0 + 0.5) / 2.0
                                         : round(((double)row - column->position) * pitch * 2.0) / 2.0;
    const int above = (int)round(column->position);
    module->state = module_for(player, row, column->first.w);
    module->origin = (ui_point){column->first.x - COMPOUND_MODULE_ROOM,
                                column->first.y - COMPOUND_MODULE_ROOM + (row == 0 ? 0.0F : (float)offset)};
    module->seen = row == 0 || (row > above && row - above < column->seen);
    return true;
}

double assembly_follow_speakers(const assembly_column *column, double way) {
    return column != NULL && column->last > 0 ? within(column->position - way / (double)column->pitch, column->last) : 0.0;
}

double assembly_turn_speakers(const assembly_column *column, double way, bool precise, double *fraction) {
    const double distance = precise ? (double)COMPOUND_MODULE_HEIGHT / 2.0 : 1.0;
    const double total = (fraction != NULL ? *fraction : 0.0) - way / distance;
    const double rows = trunc(total);
    if (fraction != NULL) {
        *fraction = total - rows;
    }
    if (column == NULL || column->last == 0) {
        return 0.0;
    }
    const double row = round(column->position);
    const double goal = within(row + rows, column->last);
    return fabs(goal - row) <= 0.0 ? column->position : goal;
}
