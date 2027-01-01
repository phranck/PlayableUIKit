/**
 * @file panel.c
 * @brief A smooth plate with its shadow and its foot.
 */
#include "shades.h"
#include "slabs.h"
#include <controls/panel.h>
#include <kit/kind.h>

/** @brief Width of the dark line around a panel, and of the one above its foot, in points. */
#define LINE 1.0F
/** @brief How much darker the foot is. */
#define FOOT_SHADE 0.14F
/** @brief Opacity of the line above the foot. */
#define FOOT_LINE 0.4F

/** @brief How a panel lies above what is behind it. All of it is black. */
typedef struct {
    float fall;  /**< @brief How far its shadow falls in points. */
    float blur;  /**< @brief Blur of the shadow in points, twice the standard deviation. */
    float shade; /**< @brief Opacity of the shadow. */
    float line;  /**< @brief Opacity of the line around the panel. */
} lift;

/** @brief A card on the metal. */
static const lift CARD = {.fall = 3.0F, .blur = 5.0F, .shade = 0.267F, .line = 0.4F};
/** @brief A panel above the whole page. */
static const lift FLOATING = {.fall = 20.0F, .blur = 40.0F, .shade = 0.667F, .line = 0.667F};

/** @brief What a panel remembers. */
typedef struct {
    control_panel shown; /**< @brief The last state. */
    uint32_t shadow;     /**< @brief Number of the picture of its shadow, #UI_PICTURE_NONE before the first state. */
    uint32_t face;       /**< @brief Number of the picture of the panel itself. */
} remembered;

/**
 * @brief Whether a state can be shown, as ui_kind::fits says.
 * @param given the state, a ::control_panel
 * @return false when a number of it is out of range
 */
static bool fits(const void *given) {
    const control_panel *const state = given;
    const bool footed = !(state->foot < 0.0F) && !(state->foot > 0.0F && state->foot < CONTROL_PANEL_CORNER);
    return control_is_metal(state->metal) && ui_side_fits(state->width, CONTROL_PANEL_ROOM) &&
           ui_side_fits(state->height, CONTROL_PANEL_ROOM) && footed && state->foot < state->height;
}

/**
 * @brief Arranges a panel, as ui_kind::arrange says.
 * @param memory  the panel
 * @param given   its new state, a ::control_panel
 * @param time    not needed, because a panel changes at once
 * @param letters not needed, because a panel has no text
 * @param parts   receives the shadow and the panel
 * @return both parts
 */
static ui_arranged arrange(void *memory, const void *given, double time, const ui_letters *letters, ui_part *parts) {
    (void)time;
    (void)letters;
    remembered *const panel = memory;
    const control_panel *const state = given;
    const control_panel *const shown = &panel->shown;
    const bool resized = fabsf(state->width - shown->width) > 0.0F || fabsf(state->height - shown->height) > 0.0F;
    panel->shadow = ui_picture_number(panel->shadow, resized || state->floats != shown->floats);
    panel->face =
        ui_picture_number(panel->face, resized || state->metal != shown->metal || fabsf(state->foot - shown->foot) > 0.0F);
    panel->shown = *state;
    const ui_rect place = {CONTROL_PANEL_ROOM, CONTROL_PANEL_ROOM, state->width, state->height};
    parts[0] =
        (ui_part){.name = CONTROL_PANEL_SHADOW, .picture = panel->shadow, .place = ui_rect_grown(place, CONTROL_PANEL_ROOM)};
    parts[1] = (ui_part){.name = CONTROL_PANEL_FACE, .picture = panel->face, .place = place, .touch = UI_TOUCH_BLOCKS};
    return (ui_arranged){2, INFINITY};
}

/**
 * @brief Paints the foot of a panel, a step darker and parted from the rest by a line with light below it.
 * @param target the target, which the panel fills
 * @param state  its state
 */
static void draw_foot(ui_target *target, const control_panel *state) {
    const ui_rect whole = ui_target_area(target);
    const float top = state->height - state->foot;
    // It reaches beyond both sides, so only its straight lower edge lies on the panel
    const ui_rect above = {-CONTROL_PANEL_ROOM, -CONTROL_PANEL_ROOM, whole.w + 2.0F * CONTROL_PANEL_ROOM,
                           top + CONTROL_PANEL_ROOM};
    ui_draw_rim(target, whole, above, CONTROL_PANEL_CORNER, 0.0F, ui_color_rgb(UI_BLACK, FOOT_SHADE));
    ui_draw_rect(target, (ui_rect){0.0F, top, whole.w, LINE}, ui_color_rgb(UI_BLACK, FOOT_LINE));
    ui_draw_rect(target, (ui_rect){0.0F, top + LINE, whole.w, LINE}, control_seam_light(state->metal));
}

/**
 * @brief Paints a part of a panel, as ui_kind::paint says.
 * @param memory the panel
 * @param part   the part
 * @param target its clear picture
 */
static void paint(const void *memory, const ui_part *part, ui_target *target) {
    const control_panel *const state = &((const remembered *)memory)->shown;
    if (part->name == CONTROL_PANEL_SHADOW) {
        const lift *const how = state->floats ? &FLOATING : &CARD;
        const ui_rect panel = ui_rect_grown(ui_target_area(target), -CONTROL_PANEL_ROOM);
        ui_draw_shadow(target, ui_rect_moved(panel, 0.0F, how->fall), CONTROL_PANEL_CORNER, 0.0F, how->blur,
                       ui_color_rgb(UI_BLACK, how->shade));
        ui_draw_round_rect(target, ui_rect_grown(panel, LINE), CONTROL_PANEL_CORNER + LINE, ui_color_rgb(UI_BLACK, how->line));
        return;
    }
    control_draw_tile(target, ui_target_area(target), (control_corners){CONTROL_PANEL_CORNER, CONTROL_PANEL_CORNER}, state->metal,
                      CONTROL_METAL_TILE);
    if (state->foot > 0.0F) {
        draw_foot(target, state);
    }
}

const ui_kind *control_panel_kind(void) {
    static const ui_kind kind = {.memory = sizeof(remembered), .most_parts = 2, .fits = fits, .arrange = arrange, .paint = paint};
    return &kind;
}
