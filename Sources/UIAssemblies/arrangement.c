/**
 * @file arrangement.c
 * @brief The places on a plate: which rules a plate follows, and what all of them share.
 */
#include "places.h"
#include "readings.h"
#include <displays/seek.h>

/** @brief Rows of the capitals and the marks above them in the lines of the large display, from one line to the next without air.
 */
enum {
    NAME_ROWS = 4,      /**< @brief From the first line to the name of the podcast. Its marks have three more free rows. */
    TITLE_ROWS = 19,    /**< @brief From the first line to the title of the episode. */
    CHAPTER_ROWS = 26,  /**< @brief From the first line to the chapter. */
    TIME_ROWS = 33,     /**< @brief From the first line to the time. */
    SEEK_BAR_ROWS = 45, /**< @brief From the first line to the bar. */
    ALL_ROWS = SEEK_BAR_ROWS + DISPLAY_SEEK_ROWS /**< @brief All lines together. */
};
/** @brief Rows above the time that take the pointer as well. */
#define ABOVE_TIME 2
/** @brief Rows the three lines of a broadcast and the first line take together. */
#define LIVE_ROWS 40
/** @brief Rows the large time of a broadcast takes at the end. */
#define LIVE_TIME_ROWS 14
/** @brief Gaps between the lines of a broadcast. */
#define LIVE_GAPS 3

/** @brief From the cover down to the line LIVE stands on. */
#define COVER_TO_LIVE 28.0F
/** @brief Metal between LIVE and the display, and between the display and the slot of PLAY. */
#define AROUND_STRIP 9.0F
/** @brief Dots across the letters of that display. */
#define STRIP_COLUMNS 27
/** @brief How much wider than its dots need it that display is, so that it is as wide as the recess of the cover. */
#define STRIP_SPARE 1.0F
/** @brief How far the middle of the lamp of LIVE lies above its line on a small plate. */
#define SMALL_LIVE_RISE 17.0F

int assembly_rows_in(float height) { return (int)floorf((height - display_glass_length(0)) / DISPLAY_DOT_PITCH); }

ui_rect assembly_dots_in(ui_rect glass) {
    const float around = 2.0F * DISPLAY_PAD + DISPLAY_DOT_PITCH - DISPLAY_DOT_SIDE;
    return (ui_rect){glass.x + DISPLAY_PAD, glass.y + DISPLAY_PAD, glass.w - around, glass.h - around};
}

assembly_display assembly_display_from_top(ui_rect glass, int rows) {
    ui_rect dots = assembly_dots_in(glass);
    dots.h = display_field_length(rows);
    return (assembly_display){glass, dots};
}

assembly_display assembly_display_in_middle(ui_rect glass, int rows) {
    const float used = display_glass_length(rows);
    return (assembly_display){glass, assembly_dots_in((ui_rect){glass.x, glass.y + (glass.h - used) / 2.0F, glass.w, used})};
}

ui_rect assembly_glass_over(ui_rect upper, ui_rect lower) {
    return (ui_rect){upper.x, upper.y, upper.w, assembly_bottom_of(lower) - upper.y};
}

/**
 * @brief Places the lines of an episode or a broadcast in the available rows.
 * @param air rows between lines
 * @param edge rows at either end
 * @param count rows in the display
 * @return positions for both forms of the upper display
 */
static assembly_lines lines_for_count(int air, int edge, int count) {
    assembly_lines lines = {.kind = edge,
                            .name = edge + air + NAME_ROWS,
                            .title = edge + 2 * air + TITLE_ROWS,
                            .chapter = edge + 3 * air + CHAPTER_ROWS,
                            .time = edge + 4 * air + TIME_ROWS,
                            .seek_bar = edge + 5 * air + SEEK_BAR_ROWS,
                            .count = count};
    lines.seek = lines.time - ABOVE_TIME;
    const int gap = (lines.count - LIVE_ROWS - 2 * edge) / LIVE_GAPS;
    lines.live_name = edge + gap + NAME_ROWS;
    lines.live_title = edge + 2 * gap + TITLE_ROWS;
    lines.live_time = lines.count - edge - LIVE_TIME_ROWS;
    return lines;
}

assembly_lines assembly_lines_with(int air, int edge) { return lines_for_count(air, edge, 2 * edge + 5 * air + ALL_ROWS); }

assembly_lines assembly_sample_lines(int rows) {
    const int air = (rows - ALL_ROWS) / 7;
    return lines_for_count(air, air, rows);
}

void assembly_place_bank(assembly_arrangement *places, assembly_bank bank, ui_point first) {
    for (int index = 0; index < bank.count; index++) {
        places->keys[bank.keys[index]] = (ui_point){first.x + (float)index * (places->key_side + CONTROL_RECESS_GAP), first.y};
    }
}

void assembly_place_sound_keys(assembly_arrangement *places, ui_point first, float lower, bool broadcast) {
    static const assembly_key speed[] = {ASSEMBLY_KEY_SLOWER, ASSEMBLY_KEY_NORMAL, ASSEMBLY_KEY_FASTER};
    static const assembly_key episode[] = {ASSEMBLY_KEY_BACK, ASSEMBLY_KEY_PLAY, ASSEMBLY_KEY_AHEAD};
    static const assembly_key live[] = {ASSEMBLY_KEY_PLAY, ASSEMBLY_KEY_STOP, ASSEMBLY_KEY_MUTE};
    static const assembly_key pair[] = {ASSEMBLY_KEY_STOP, ASSEMBLY_KEY_MUTE};
    const float bank = (float)BANK_KEYS * (places->key_side + CONTROL_RECESS_GAP) + CONTROL_RECESS_GAP;
    const ui_point below = {first.x, lower};
    places->pair = (ui_point){first.x + bank + BANK_GAP, lower};
    assembly_place_bank(places, (assembly_bank){speed, BANK_KEYS}, first);
    assembly_place_bank(places, (assembly_bank){episode, BANK_KEYS}, below);
    if (broadcast) {
        assembly_place_bank(places, (assembly_bank){live, BANK_KEYS}, below);
        // The key goes with PLAY while it fades.
        places->keys[ASSEMBLY_KEY_AHEAD] = places->keys[ASSEMBLY_KEY_STOP];
    } else {
        assembly_place_bank(places, (assembly_bank){pair, UI_COUNT(pair)}, places->pair);
    }
    // The row of lamps is as wide as the straight edge of the bank below it.
    const float corner = floorf((CONTROL_DISH_CORNER + CONTROL_RECESS_GAP) * 2.0F) / 2.0F;
    places->speed_step = (bank - 2.0F * corner - CONTROL_LAMP_SIZE) / (float)(ASSEMBLY_SPEED_LAMPS - 1);
}

void assembly_place_upright_strip(assembly_arrangement *places, float spare) {
    places->live.y = assembly_bottom_of(places->cover) + COVER_TO_LIVE;
    const float top = places->live.y + AROUND_STRIP;
    places->strip_depth = STRIP_COLUMNS;
    places->strip_length = assembly_rows_in(places->keys[ASSEMBLY_KEY_PLAY].y - CONTROL_RECESS_GAP - AROUND_STRIP - top);
    const ui_rect used = {places->cover.x, top, display_glass_length(places->strip_depth),
                          display_glass_length(places->strip_length)};
    places->upper.glass = (ui_rect){used.x, used.y, used.w + STRIP_SPARE, used.h};
    places->upper.dots = assembly_dots_in((ui_rect){used.x + spare, used.y, used.w, used.h});
}

/**
 * @brief Whether all numbers of a plate are possible.
 * @param plate the plate
 * @return false when one is out of range or no number
 */
static bool is_possible(const assembly_plate *plate) {
    const bool known = plate->kind == ASSEMBLY_ON_MAC || plate->kind == ASSEMBLY_ON_PHONE || plate->kind == ASSEMBLY_ON_PAD;
    return known && ui_side_fits(plate->width, 0.0F) && ui_side_fits(plate->height, 0.0F) && ui_length_fits(plate->top) &&
           ui_length_fits(plate->side) && ui_length_fits(plate->bottom);
}

/**
 * @brief Whether the displays of an arrangement have at least one dot.
 * @param places the arrangement
 * @return false when the plate is too small
 */
static bool has_displays(const assembly_arrangement *places) {
    if (!places->large) {
        return places->strip_length > 0 && places->upper.dots.w > 0.0F && places->upper.dots.h > 0.0F;
    }
    return places->columns > 0 && places->lower_rows > 0;
}

bool assembly_arrange(const assembly_plate *plate, bool broadcast, assembly_arrangement *places) {
    if (places == NULL) {
        return false;
    }
    *places = (assembly_arrangement){.large = false};
    if (plate == NULL || !is_possible(plate)) {
        return false;
    }
    places->large = plate->large;
    places->lies = !plate->large && plate->width > plate->height;
    places->live_rise = SMALL_LIVE_RISE;
    if (plate->kind == ASSEMBLY_ON_MAC) {
        assembly_arrange_on_mac(places, plate, broadcast);
    } else {
        assembly_arrange_for_touch(places, plate, broadcast);
    }
    if (!has_displays(places)) {
        *places = (assembly_arrangement){.large = false};
        return false;
    }
    return true;
}
