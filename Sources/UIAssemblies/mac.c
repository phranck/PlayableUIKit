/**
 * @file mac.c
 * @brief The plates of a Mac: the large one, and the small one standing or lying.
 */
#include "places.h"

/** @brief Metal around everything on the large plate. */
#define MARGIN MAC_MARGIN
/** @brief From the edge of the large plate to the slots of the keys and to the recesses. */
#define METAL_EDGE MAC_METAL_EDGE
/** @brief Side of the cover on the large plate. With its recess it reaches from the lamp of the key beside it to the caption
 * below. */
#define LARGE_COVER 70.0F
/** @brief From the captions of the upper row of keys to the lamps of the lower one. */
#define ROW_GAP 12.0F
/** @brief Metal between the cover and the glass below it. */
#define COVER_GAP 13.0F
/** @brief Metal between the two displays. Like #COVER_GAP it is a whole point, so that all dots are sharp. */
#define DISPLAY_GAP 14.0F
/** @brief Columns of dots of both displays. They reach from margin to margin. */
#define COLUMNS 197
/** @brief Free rows between two lines of the upper display and at its edges. */
#define AIR 4
/** @brief Rows of the lower display on a plate of the usual height. */
#define LOWER_ROWS 27
/** @brief The module in the extension for speakers whose display ends level with the lower display on a higher plate. */
#define LEVEL_MODULE 4.0F
/** @brief First column of the state. */
#define STATE_COLUMN 91
/** @brief First column of the time that is left. */
#define REST_COLUMN 98
/** @brief Height of the capitals of LIVE and of the captions. */
#define CAPITALS 7.0F
/** @brief Half a point, which puts the middle of LIVE between two pixels of a coarse screen. */
#define HALF 0.5F

/** @brief Metal around the cover and the display of the small plate that lies. */
#define LYING_MARGIN 8.0F
/** @brief From its cover to the middle of LIVE, and from there to its display. */
#define LYING_LIVE_ROOM 25.0F
/** @brief From the middle of its height down to the line LIVE stands on. */
#define LYING_LIVE_DROP 12.0F
/** @brief Metal at the right of its last key. */
#define LYING_END 12.0F
/** @brief Metal between its two keys. */
#define LYING_KEY_GAP 20.0F
/** @brief Metal between its display and PLAY. */
#define LYING_DISPLAY_GAP 14.0F
/** @brief Rows of dots of its display. */
#define LYING_ROWS 33

/** @brief Metal below the last caption of the small plate that stands. */
#define UPRIGHT_FOOT 11.0F
/** @brief From the caption of PLAY to the lamp of the key below it. */
#define UPRIGHT_KEY_GAP 10.0F

/**
 * @brief Where the lower display stands. On a higher plate it ends level with the display of a module in the extension, also
 * while that is closed. Where this does not fit it has its usual height.
 * @param upper the glass of the upper display
 * @param limit where the lamps below it begin
 * @return its glass
 */
static ui_rect lower_glass(ui_rect upper, float limit) {
    ui_rect glass = {upper.x, assembly_bottom_of(upper) + DISPLAY_GAP, upper.w, display_glass_length(LOWER_ROWS)};
    const float end =
        METAL_EDGE + LEVEL_MODULE * (COMPOUND_MODULE_HEIGHT + MODULE_GAP) + COMPOUND_MODULE_WALL + compound_module_glass_height();
    if (end + DISPLAY_GAP <= limit) {
        glass.h = fmaxf(glass.h, end - glass.y);
    }
    return glass;
}

/**
 * @brief Puts the displays below the cover.
 * @param places receives their places. Its cover is set
 * @param limit  where the lamps below the displays begin
 */
static void place_displays(assembly_arrangement *places, float limit) {
    places->columns = COLUMNS;
    places->lines = assembly_lines_with(AIR, AIR);
    places->state_column = STATE_COLUMN;
    places->rest_column = REST_COLUMN;
    const ui_rect upper = {MARGIN, assembly_bottom_of(places->cover) + COVER_GAP, display_glass_length(COLUMNS),
                           display_glass_length(places->lines.count)};
    const ui_rect lower = lower_glass(upper, limit);
    const ui_rect list = assembly_glass_over(upper, lower);
    places->lower_rows = assembly_rows_in(lower.h);
    places->list_rows = assembly_rows_in(list.h);
    places->upper = assembly_display_from_top(upper, places->lines.count);
    places->lower = assembly_display_from_top(lower, places->lower_rows);
    places->list = assembly_display_from_top(list, places->list_rows);
}

/**
 * @brief Arranges the large plate. Cover and displays have one size in the shelf and outside. On a higher plate the lower display
 * grows, and there is more free metal above the keys.
 * @param places    receives the places
 * @param plate     the plate
 * @param broadcast true for a broadcast
 */
static void arrange_large(assembly_arrangement *places, const assembly_plate *plate, bool broadcast) {
    const float key = places->key_side;
    const float step = key + CONTROL_RECESS_GAP;
    const float right = plate->width - METAL_EDGE - step;
    const float beside = right - step - CONTROL_RECESS_GAP - BANK_GAP;
    const float lower = plate->height - MARGIN - places->caption_fall;
    const float upper = lower - places->caption_fall - ROW_GAP - LAMP_TOP;
    places->cover = (ui_rect){MARGIN, MARGIN, LARGE_COVER, LARGE_COVER};
    place_displays(places, upper - LAMP_TOP);

    assembly_place_sound_keys(places, (ui_point){METAL_EDGE + CONTROL_RECESS_GAP, upper}, lower, broadcast);
    places->keys[ASSEMBLY_KEY_CHAT] = (ui_point){right, upper};
    places->keys[ASSEMBLY_KEY_NEXT] = places->keys[ASSEMBLY_KEY_CHAT];
    places->keys[ASSEMBLY_KEY_AIRPLAY] = (ui_point){right, lower};
    places->keys[ASSEMBLY_KEY_CHAPTERS] = (ui_point){beside, upper};
    places->keys[ASSEMBLY_KEY_SHELF] = (ui_point){beside, lower};

    // The lamps of these keys begin on the line where the recess of the cover does.
    const ui_point colors = {right - 2.0F * step, METAL_EDGE + LAMP_TOP};
    places->keys[ASSEMBLY_KEY_COLORS] = colors;
    // LIVE stands in the middle between the cover and these keys. Its lamp is level with theirs, its capitals begin where they
    // do.
    const float middle = floorf((assembly_right_of(places->cover) + colors.x - CONTROL_RECESS_GAP) / 2.0F);
    places->live = (ui_point){middle + HALF, colors.y + CAPITALS};
    places->live_rise = CAPITALS + CONTROL_RECESS_GAP + CONTROL_LAMP_RISE;
}

/**
 * @brief Arranges the small plate that lies: cover, LIVE, display, PLAY and the key that puts it back, side by side.
 * @param places receives the places
 * @param plate  the plate
 */
static void arrange_lying(assembly_arrangement *places, const assembly_plate *plate) {
    const float key = places->key_side;
    const float side = plate->height - 2.0F * LYING_MARGIN;
    // A key stands in the middle of the height together with its lamp and its caption.
    const float top = roundf((plate->height - places->caption_fall - LAMP_TOP) / 2.0F) + LAMP_TOP;
    const float shelf = plate->width - LYING_END - key;
    const float play = shelf - LYING_KEY_GAP - key;
    places->cover = (ui_rect){LYING_MARGIN, LYING_MARGIN, side, side};
    places->keys[ASSEMBLY_KEY_SHELF] = (ui_point){shelf, top};
    places->keys[ASSEMBLY_KEY_PLAY] = (ui_point){play, top};
    const float end = assembly_right_of(places->cover);
    const float left = end + 2.0F * LYING_LIVE_ROOM;
    places->live = (ui_point){end + LYING_LIVE_ROOM + HALF, roundf(plate->height / 2.0F) + LYING_LIVE_DROP};
    places->upper.glass = (ui_rect){left, LYING_MARGIN, play - LYING_DISPLAY_GAP - left, side};
    places->upper.dots = assembly_dots_in(places->upper.glass);
    places->strip_length = assembly_rows_in(places->upper.glass.w);
    places->strip_depth = LYING_ROWS;
}

/**
 * @brief Arranges the small plate that stands: the same parts one below the other.
 * @param places receives the places
 * @param plate  the plate
 */
static void arrange_upright(assembly_arrangement *places, const assembly_plate *plate) {
    const float side = (plate->width - SMALL_COVER) / 2.0F;
    const float left = floorf((plate->width - places->key_side) / 2.0F);
    const float shelf = plate->height - UPRIGHT_FOOT - places->caption_fall;
    places->cover = (ui_rect){side, side, SMALL_COVER, SMALL_COVER};
    places->keys[ASSEMBLY_KEY_SHELF] = (ui_point){left, shelf};
    places->keys[ASSEMBLY_KEY_PLAY] = (ui_point){left, shelf - LAMP_TOP - UPRIGHT_KEY_GAP - places->caption_fall};
    places->live.x = left + places->key_side / 2.0F;
    assembly_place_upright_strip(places, 1.0F);
}

void assembly_arrange_on_mac(assembly_arrangement *places, const assembly_plate *plate, bool broadcast) {
    places->key_side = CONTROL_DISH_SIDE;
    places->caption_fall = assembly_caption_fall(places->key_side);
    if (places->large) {
        arrange_large(places, plate, broadcast);
    } else if (places->lies) {
        arrange_lying(places, plate);
    } else {
        arrange_upright(places, plate);
    }
}
