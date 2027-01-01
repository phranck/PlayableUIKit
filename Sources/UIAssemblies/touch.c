/**
 * @file touch.c
 * @brief The plates of an iPhone and an iPad: the large one standing or lying, the small one beside a shelf, and the strip above
 * the tabs.
 */
#include "places.h"

/** @brief Metal around everything. Half a point more or less goes to it, because the dots stay whole. */
#define MARGIN 12.0F
/** @brief Side of a key for a finger. */
#define KEY 48.0F
/** @brief Side of a key where the plate is low. */
#define LOW_KEY 45.0F
/** @brief Height of a lying plate of a phone from which on it has room for #KEY. */
#define ROOM_FOR_KEYS 380.0F
/** @brief What an iPad keeps free above its lower edge, and a phone that lies. The home indicator is there. */
#define ABOVE_INDICATOR 24.0F
/** @brief Upper edge of the cover below a status bar without a cutout. */
#define BELOW_STATUS_BAR 32.0F
/** @brief The highest status bar without a cutout. */
#define STATUS_BAR 20.0F
/** @brief From a cutout to the cover. */
#define BELOW_CUTOUT 3.0F
/** @brief From the upper edge of the keys for the color to the line LIVE stands on. */
#define LIVE_DROP 7.5F
/** @brief From that line to the middle of the lamp, which is level with the lamps of these keys. */
#define LARGE_LIVE_RISE (LIVE_DROP + CONTROL_RECESS_GAP + CONTROL_LAMP_RISE)
/** @brief Columns from the state to the right end of a display. */
#define STATE_COLUMNS 94
/** @brief Columns from the time that is left to the right end of a display. */
#define REST_COLUMNS 84
/** @brief What the glass of a display is longer than twice the number of its dots. */
#define AROUND_DOTS (2.0F * DISPLAY_PAD)

/** @brief Metal between the cover and the displays on a plate that stands. */
#define UPRIGHT_GAP 13.5F
/** @brief How much larger than a key the cover is there. */
#define COVER_OVER_KEY 29.0F
/** @brief From the upper row of keys to the lower one there. */
#define UPRIGHT_ROW_GAP 42.0F
/** @brief From the lower display to the lamps of the keys there. */
#define ABOVE_LAMPS 11.0F
/** @brief Free rows between two lines of the upper display and at its edges there. */
#define UPRIGHT_AIR 5
/** @brief The least metal above and below the speakers of a phone there. */
#define SPEAKERS_ROOM 20.0F

/** @brief Rows of dots the cover is high on a plate that lies. */
#define COVER_ROWS 77
/** @brief The same with small keys. It leaves 12 points between the cover and the keys for the color. */
#define SMALL_COVER_ROWS 73
/** @brief Free rows between two lines of the upper display on a plate that lies, and with small keys at #WIDE_EDGE too. */
#define WIDE_AIR 5
/** @brief Free rows at the edges of the upper display on a plate that lies, and between its lines with small keys. */
#define WIDE_EDGE 4
/** @brief Metal at both sides of the single keys in the middle of a plate that lies. */
#define BESIDE_SINGLE 12.0F
/** @brief The same with small keys, whose side is an odd number of points. */
#define BESIDE_SMALL_SINGLE 12.5F
/** @brief Metal between the displays and what stands beside them on a plate that lies, with the walls of their recesses. */
#define WIDE_REST 12.0F
/** @brief Keys and slots side by side at the left of a plate that lies. */
enum {
    WIDE_KEYS = 5, /**< @brief Three keys and two keys. */
    WIDE_SLOTS = 6 /**< @brief The walls of their slots. */
};
/** @brief From the margin to the lamp of LIVE on a plate that lies. */
#define WIDE_LIVE_TOP 7.0F
/** @brief A point beyond the slots of the keys is no reason to do without a module. */
#define MODULE_TOLERANCE 1.0F

/** @brief Side of the cover and of the key in the strip above the tabs. */
#define STRIP_SIDE 48.0F
/** @brief Metal between them and the room of the display there. */
#define STRIP_GAP 10.0F
/** @brief Rows of dots of the display there. */
#define STRIP_ROWS 20
/** @brief Columns that LIVE takes from it. */
#define STRIP_LIVE_COLUMNS 16

/**
 * @brief Gives the keys their size.
 * @param places receives it
 * @param key    side of a key
 */
static void size_keys(assembly_arrangement *places, float key) {
    places->key_side = key;
    places->caption_fall = assembly_caption_fall(key);
}

/**
 * @brief Puts the displays to their places.
 * @param places receives them. Its columns and its lines are set
 * @param upper  the glass of the upper display
 * @param lower  the glass of the lower display
 * @param both   true when an open list takes both displays
 */
static void place_displays(assembly_arrangement *places, ui_rect upper, ui_rect lower, bool both) {
    const ui_rect list = both ? assembly_glass_over(upper, lower) : lower;
    places->lower_rows = assembly_rows_in(lower.h);
    places->list_rows = assembly_rows_in(list.h);
    places->upper = assembly_display_in_middle(upper, places->lines.count);
    places->lower = assembly_display_in_middle(lower, places->lower_rows);
    places->list = assembly_display_in_middle(list, places->list_rows);
    places->state_column = places->columns - STATE_COLUMNS;
    places->rest_column = places->columns - REST_COLUMNS;
}

/**
 * @brief Puts the speakers over the displays.
 * @param places receives their place. Its upper display is set
 * @param top    where they begin
 * @param bottom where they end
 */
static void place_speakers(assembly_arrangement *places, float top, float bottom) {
    const ui_rect glass = places->upper.glass;
    places->speakers = (ui_rect){glass.x, top, glass.w, bottom - top};
    const float room = bottom - top + 2.0F * RECESS_WALL + MODULE_TOLERANCE;
    places->modules = (int)floorf((room + MODULE_GAP) / (COMPOUND_MODULE_HEIGHT + MODULE_GAP));
}

/**
 * @brief Puts the speakers into the free height of a plate that stands, with as much metal above them as below. Beside the shelf
 * of an iPad the upper display stays in sight, and they may stand as close to it as their modules do to each other.
 * @param places receives their place. Its cover and its upper display are set
 * @param pad    true for an iPad
 * @param lamps  where the lamps of the keys below begin
 */
static void place_speakers_between(assembly_arrangement *places, bool pad, float lamps) {
    const float above = assembly_bottom_of(pad ? places->upper.glass : places->cover);
    const float least = pad ? MODULE_GAP : SPEAKERS_ROOM;
    const float pitch = COMPOUND_MODULE_HEIGHT + MODULE_GAP;
    const float room = lamps - above + 2.0F * RECESS_WALL + MODULE_GAP;
    const float used = floorf((room - 2.0F * least) / pitch) * pitch;
    const float apart = floorf(room - used) / 2.0F;
    place_speakers(places, above + apart, lamps - apart);
}

/**
 * @brief Arranges the large plate that stands: cover, displays and keys one below the other. The lower display takes the height
 * the others leave.
 * @param places    receives the places
 * @param plate     the plate
 * @param broadcast true for a broadcast
 */
static void arrange_upright(assembly_arrangement *places, const assembly_plate *plate, bool broadcast) {
    const bool pad = plate->kind == ASSEMBLY_ON_PAD;
    size_keys(places, KEY);
    const float step = KEY + CONTROL_RECESS_GAP;
    places->columns =
        (int)lroundf((plate->width - 2.0F * MARGIN - AROUND_DOTS + DISPLAY_DOT_PITCH - DISPLAY_DOT_SIDE) / DISPLAY_DOT_PITCH);
    places->lines = assembly_lines_with(UPRIGHT_AIR, UPRIGHT_AIR);
    const float across = display_glass_length(places->columns);
    const float margin = floorf(plate->width - across) / 2.0F;
    const float metal = margin - RECESS_WALL;
    const float top = pad || plate->top <= STATUS_BAR ? BELOW_STATUS_BAR : plate->top + BELOW_CUTOUT;
    const float lower = plate->height - (pad ? ABOVE_INDICATOR : plate->bottom + margin) - places->caption_fall;
    const float upper = lower - KEY - UPRIGHT_ROW_GAP;
    const float lamps = upper - LAMP_TOP;
    places->cover = (ui_rect){margin, top, KEY + COVER_OVER_KEY, KEY + COVER_OVER_KEY};

    const ui_rect info = {margin, assembly_bottom_of(places->cover) + UPRIGHT_GAP, across,
                          display_glass_length(places->lines.count)};
    const float below = assembly_bottom_of(info) + UPRIGHT_GAP;
    place_displays(places, info, (ui_rect){margin, below, across, lamps - ABOVE_LAMPS - below}, false);

    assembly_place_sound_keys(places, (ui_point){metal + CONTROL_RECESS_GAP, upper}, lower, broadcast);
    const float right = plate->width - metal - step;
    const ui_point colors = {right - 2.0F * step, top - RECESS_WALL + LAMP_TOP};
    places->keys[ASSEMBLY_KEY_NEXT] = (ui_point){right, upper};
    places->keys[ASSEMBLY_KEY_AIRPLAY] = (ui_point){right, lower};
    places->keys[ASSEMBLY_KEY_CHAPTERS] = (ui_point){right - step - CONTROL_RECESS_GAP - BANK_GAP, upper};
    places->keys[ASSEMBLY_KEY_COLORS] = colors;
    // LIVE stands in the middle between the cover and the keys for the color.
    places->live =
        (ui_point){floorf((assembly_right_of(places->cover) + colors.x - CONTROL_RECESS_GAP) / 2.0F), colors.y + LIVE_DROP};
    places->live_rise = LARGE_LIVE_RISE;
    place_speakers_between(places, pad, lamps);
}

/** @brief How a plate that lies is divided from left to right. */
typedef struct {
    float margin;  /**< @brief Metal at the left and at the right. */
    float beside;  /**< @brief Metal at both sides of the single keys. */
    float display; /**< @brief Width of the displays. */
    int columns;   /**< @brief Their columns of dots. */
} division;

/**
 * @brief Divides a plate that lies: three keys, two keys, one key and the displays stand side by side.
 * @param plate the plate
 * @param key   side of its keys
 * @return the division. An odd point goes to the margins
 */
static division divide(const assembly_plate *plate, float key) {
    const float beside = key < KEY ? BESIDE_SMALL_SINGLE : BESIDE_SINGLE;
    const float keys = (float)WIDE_KEYS * key + (float)WIDE_SLOTS * CONTROL_RECESS_GAP + 2.0F * BANK_GAP + WIDE_REST;
    float margin = MARGIN + (plate->kind == ASSEMBLY_ON_PAD ? 0.0F : plate->side);
    float left = plate->width - 2.0F * margin - keys;
    if (fmodf(left, DISPLAY_DOT_PITCH) != 0.0F) {
        margin -= 0.5F;
        left += 1.0F;
    }
    const float single = key + 2.0F * CONTROL_RECESS_GAP + 2.0F * beside - BANK_GAP;
    const int columns = (int)(left / DISPLAY_DOT_PITCH) - (int)lroundf(single / DISPLAY_DOT_PITCH);
    return (division){margin, beside, display_glass_length(columns), columns};
}

/**
 * @brief Arranges the large plate that lies: the cover and the keys at the left, the displays at the right.
 * @param places    receives the places
 * @param plate     the plate
 * @param broadcast true for a broadcast
 */
static void arrange_wide(assembly_arrangement *places, const assembly_plate *plate, bool broadcast) {
    const bool pad = plate->kind == ASSEMBLY_ON_PAD;
    const bool tight = pad || plate->height < ROOM_FOR_KEYS;
    size_keys(places, tight ? LOW_KEY : KEY);
    const float key = places->key_side;
    const float step = key + CONTROL_RECESS_GAP;
    const float fall = places->caption_fall;
    const float cover = display_glass_length(tight ? SMALL_COVER_ROWS : COVER_ROWS) - RECESS_WALL;
    const float bottom = plate->height - (pad || plate->bottom > 0.0F ? ABOVE_INDICATOR : MARGIN);
    const division parts = divide(plate, key);
    places->lines = assembly_lines_with(tight ? WIDE_EDGE : WIDE_AIR, WIDE_EDGE);
    places->columns = parts.columns;
    places->cover = (ui_rect){parts.margin, MARGIN, cover, cover};

    // The slot of the keys for the color ends where the frame of the cover does, and the display where the captions of these keys
    // do.
    const ui_rect info = {plate->width - parts.margin - parts.display, MARGIN, parts.display,
                          cover + RECESS_WALL - CONTROL_RECESS_GAP - key + fall};
    const float below = assembly_bottom_of(info) + RECESS_WALL + BANK_GAP;
    place_displays(places, info, (ui_rect){info.x, below, info.w, bottom - below}, true);

    // The middle row stands halfway, so that its lamps and its captions are as far from the rows above and below.
    const float lower = bottom - fall;
    const float highest = assembly_bottom_of(info) - fall;
    const float upper = roundf(highest + lower) / 2.0F;
    const float single = info.x - RECESS_WALL - parts.beside - step;
    const ui_point colors = {single - 2.0F * step, highest};
    assembly_place_sound_keys(places, (ui_point){parts.margin - RECESS_WALL + CONTROL_RECESS_GAP, upper}, lower, broadcast);
    places->keys[ASSEMBLY_KEY_NEXT] = (ui_point){single, upper};
    places->keys[ASSEMBLY_KEY_AIRPLAY] = (ui_point){single, lower};
    places->keys[ASSEMBLY_KEY_CHAPTERS] = (ui_point){places->pair.x + step, upper};
    places->keys[ASSEMBLY_KEY_COLORS] = colors;
    // LIVE stands above the middle one of the keys for the color.
    places->live_rise = LARGE_LIVE_RISE;
    places->live = (ui_point){colors.x + step + key / 2.0F, MARGIN + WIDE_LIVE_TOP + places->live_rise};
    place_speakers(places, MARGIN, bottom);
}

/**
 * @brief Arranges the small plate beside a shelf: cover, LIVE, display and PLAY one below the other.
 * @param places receives the places
 * @param plate  the plate
 */
static void arrange_small(assembly_arrangement *places, const assembly_plate *plate) {
    size_keys(places, KEY);
    places->cover = (ui_rect){(plate->width - SMALL_COVER) / 2.0F, plate->kind == ASSEMBLY_ON_PAD ? BELOW_STATUS_BAR : MARGIN,
                              SMALL_COVER, SMALL_COVER};
    places->keys[ASSEMBLY_KEY_PLAY] =
        (ui_point){floorf((plate->width - KEY) / 2.0F), plate->height - ABOVE_INDICATOR - places->caption_fall};
    places->live.x = plate->width / 2.0F;
    assembly_place_upright_strip(places, 0.5F);
}

/**
 * @brief Arranges the strip above the tabs: cover, LIVE, display and PLAY side by side, without a caption below the key.
 * @param places receives the places
 * @param plate  the plate
 */
static void arrange_strip(assembly_arrangement *places, const assembly_plate *plate) {
    const float from = MARGIN + STRIP_SIDE + STRIP_GAP;
    const float room = plate->width - 2.0F * from;
    places->low = true;
    size_keys(places, STRIP_SIDE);
    places->cover = (ui_rect){MARGIN, MARGIN, STRIP_SIDE, STRIP_SIDE};
    places->keys[ASSEMBLY_KEY_PLAY] = (ui_point){plate->width - MARGIN - STRIP_SIDE, MARGIN};
    const int columns = (int)floorf((room - AROUND_DOTS + DISPLAY_DOT_PITCH - DISPLAY_DOT_SIDE) / DISPLAY_DOT_PITCH);
    const float left =
        from + roundf((room - display_glass_length(columns)) / 2.0F) + DISPLAY_DOT_PITCH * (float)STRIP_LIVE_COLUMNS;
    places->strip_length = columns - STRIP_LIVE_COLUMNS;
    places->strip_depth = STRIP_ROWS;
    // The dark frame of the display ends level with the slots of the cover and of the key.
    const float slot = MARGIN - CONTROL_RECESS_GAP;
    const ui_rect glass = {left, slot + RECESS_WALL, display_glass_length(places->strip_length),
                           STRIP_SIDE + 2.0F * CONTROL_RECESS_GAP - RECESS_WALL};
    places->upper = assembly_display_in_middle(glass, STRIP_ROWS);
    places->live = (ui_point){(assembly_right_of(places->cover) + CONTROL_RECESS_GAP + left - RECESS_WALL) / 2.0F,
                              slot + CONTROL_LAMP_SIZE / 2.0F + places->live_rise};
}

void assembly_arrange_for_touch(assembly_arrangement *places, const assembly_plate *plate, bool broadcast) {
    const bool wide = plate->width > plate->height;
    if (places->large && wide) {
        arrange_wide(places, plate, broadcast);
    } else if (places->large) {
        arrange_upright(places, plate, broadcast);
    } else if (wide) {
        arrange_strip(places, plate);
    } else {
        arrange_small(places, plate);
    }
}
