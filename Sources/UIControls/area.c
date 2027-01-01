/**
 * @file area.c
 * @brief An area without a picture: which presses act, and where a finger on it wants to go.
 */
#include "ring.h"
#include "shades.h"
#include <controls/area.h>
#include <kit/kind.h>
#include <kit/number.h>

/** @brief What an area remembers. */
typedef struct {
    control_area shown; /**< @brief The last state. */
    uint32_t ring;      /**< @brief Number of the picture of its ring, #UI_PICTURE_NONE before the first state. */
} remembered;

/** @brief An action that asks for nothing. */
static const ui_action NOTHING = {UI_ACTION_NONE, 0.0F};

/**
 * @brief Whether a state can be shown, as ui_kind::fits says.
 * @param given the state, a ::control_area
 * @return false when a number of it is out of range
 */
static bool fits(const void *given) {
    const control_area *const state = given;
    const bool used = state->use == CONTROL_AREA_ACTS || state->use == CONTROL_AREA_SLIDES;
    return control_is_metal(state->metal) && used && ui_side_fits(state->width, CONTROL_RING_ROOM) &&
           ui_side_fits(state->height, CONTROL_RING_ROOM) && ui_length_fits(state->corner) && state->value >= 0.0F &&
           state->value <= 1.0F;
}

/**
 * @brief Arranges an area, as ui_kind::arrange says.
 * @param memory  the area
 * @param given   its new state, a ::control_area
 * @param time    not needed, because an area changes at once
 * @param letters not needed, because an area has no text
 * @param parts   receives the area and, while it is focused, its ring
 * @return the parts
 */
static ui_arranged arrange(void *memory, const void *given, double time, const ui_letters *letters, ui_part *parts) {
    (void)time;
    (void)letters;
    remembered *const area = memory;
    const control_area *const state = given;
    const control_area *const shown = &area->shown;
    area->ring = ui_picture_number(area->ring, state->metal != shown->metal || fabsf(state->width - shown->width) > 0.0F ||
                                                   fabsf(state->height - shown->height) > 0.0F ||
                                                   fabsf(state->corner - shown->corner) > 0.0F);
    area->shown = *state;
    const bool slides = state->use == CONTROL_AREA_SLIDES;
    const ui_rect place = {CONTROL_RING_ROOM, CONTROL_RING_ROOM, state->width, state->height};
    parts[0] = (ui_part){.name = CONTROL_AREA_PLACE,
                         .place = place,
                         .touch = UI_TOUCH_TAKES,
                         .aid = {.role = slides ? UI_AID_SLIDER : UI_AID_BUTTON,
                                 .disabled = state->locked,
                                 .value = slides ? state->value : 0.0F,
                                 .high = slides ? 1.0F : 0.0F}};
    if (state->focused) {
        parts[1] = (ui_part){.name = CONTROL_AREA_RING, .picture = area->ring, .place = ui_rect_grown(place, CONTROL_RING_ROOM)};
    }
    return (ui_arranged){state->focused ? 2 : 1, INFINITY};
}

/**
 * @brief Paints the ring of an area, as ui_kind::paint says.
 * @param memory the area
 * @param part   not needed, because only the ring has a picture
 * @param target its clear picture
 */
static void paint(const void *memory, const ui_part *part, ui_target *target) {
    (void)part;
    const control_area *const state = &((const remembered *)memory)->shown;
    control_draw_ring(target, state->metal, state->corner);
}

/**
 * @brief Tells which place along an area a finger wants.
 * @param name  #CONTROL_AREA_SLID or #CONTROL_AREA_SET
 * @param place the area on the surface
 * @param x     where the finger is. Beside the area it means the end on its side
 * @return the action
 */
static ui_action slide(uint32_t name, ui_rect place, float x) {
    return (ui_action){name, ui_number_share((x - place.x) / place.w)};
}

/**
 * @brief Answers a press on an area that is slid along.
 * @param part  the area
 * @param press what happened
 * @return the action
 */
static ui_action press_slider(const ui_part *part, const ui_press *press) {
    switch (press->step) {
    case UI_PRESS_DOWN:
    case UI_PRESS_MOVED:
        return slide(CONTROL_AREA_SLID, part->place, press->x);
    case UI_PRESS_UP:
        return slide(CONTROL_AREA_SET, part->place, press->x);
    case UI_PRESS_CANCELED:
        return (ui_action){CONTROL_AREA_LEFT, 0.0F};
    case UI_PRESS_RAISED:
        return (ui_action){CONTROL_AREA_RAISED, 0.0F};
    case UI_PRESS_LOWERED:
        return (ui_action){CONTROL_AREA_LOWERED, 0.0F};
    case UI_PRESS_OVER:
    case UI_PRESS_AWAY:
    case UI_PRESS_ROLLED:
    case UI_PRESS_NOTCHED:
    case UI_PRESS_CHOSEN:
    case UI_PRESS_RAISED_FAR:
    case UI_PRESS_LOWERED_FAR:
    case UI_PRESS_MOST:
    case UI_PRESS_LEAST:
        break;
    }
    return NOTHING;
}

/**
 * @brief Answers a press, as ui_kind::press says.
 * @param memory the area
 * @param part   the area as a part, or NULL for a pointer beside it
 * @param press  what happened
 * @return one of the actions of an area, or none
 */
static ui_action press_area(void *memory, const ui_part *part, const ui_press *press) {
    if (part == NULL) {
        return NOTHING;
    }
    if (((const remembered *)memory)->shown.use == CONTROL_AREA_SLIDES) {
        return press_slider(part, press);
    }
    const bool released = press->step == UI_PRESS_UP && ui_rect_contains(part->place, press->x, press->y);
    return released || press->step == UI_PRESS_CHOSEN ? (ui_action){CONTROL_AREA_PRESSED, 0.0F} : NOTHING;
}

const ui_kind *control_area_kind(void) {
    static const ui_kind kind = {
        .memory = sizeof(remembered), .most_parts = 2, .fits = fits, .arrange = arrange, .paint = paint, .press = press_area};
    return &kind;
}
