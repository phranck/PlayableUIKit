/**
 * @file recess.c
 * @brief A recess with its wall.
 */
#include "inlaid.h"
#include "shades.h"
#include "walls.h"
#include <controls/recess.h>
#include <kit/kind.h>

/** @brief Opacity of the light on the lower edge of a slot. */
#define SLOT_LIGHT 0.1F
/** @brief Opacity of the shadow the plate throws into a slot. */
#define SLOT_SHADE 0.8F
/** @brief How far that shadow falls, in points. */
#define SLOT_FALL 1.0F
/** @brief Its blur in points, twice the standard deviation. */
#define SLOT_BLUR 2.0F

/** @brief Width of the wall around a display in points. */
#define DISPLAY_WALL 1.0F
/** @brief Opacity of the shadow the plate throws onto that wall. */
#define DISPLAY_SHADE 0.45F
/** @brief How far that shadow falls, in points. */
#define DISPLAY_FALL 0.7F
/** @brief Its blur in points, twice the standard deviation. */
#define DISPLAY_BLUR 1.7F

/** @brief How a hollow for a text is shaded. All of it is black over the metal. */
typedef struct {
    float top;   /**< @brief Opacity at its upper edge. */
    float low;   /**< @brief Opacity at its lower edge. */
    float edge;  /**< @brief Opacity of a line along all of its edges. */
    float shade; /**< @brief Opacity of the shadow the metal throws into it. */
    float fall;  /**< @brief How far that shadow falls, in points. */
    float blur;  /**< @brief Its blur in points, twice the standard deviation. */
} hollow;

/** @brief Width of the line along the edges of a hollow in points. */
#define HOLLOW_EDGE 1.0F

/** @brief The hollow somebody writes in. */
static const hollow WRITING = {.top = 0.29F, .low = 0.2F, .shade = 0.467F, .fall = 1.5F, .blur = 2.0F};
/** @brief The hollow of a longer text. */
static const hollow READING = {.top = 0.18F, .low = 0.129F, .edge = 0.149F, .shade = 0.549F, .fall = 2.0F, .blur = 4.0F};

/** @brief Shades of a slot. It is as dark on every metal. */
static const wall_shade SLOT_SHADES[] = {{0.0F, 0x1B1B1BU}, {1.0F, 0x060606U}};
/** @brief Shades of the wall around a display: dark where the plate shades it, bright where the light falls on it. */
static const wall_shade DISPLAY_SHADES[] = {{0.1F, 0x2A2C2EU}, {0.4F, 0x4C4F52U}, {0.62F, 0x6E7276U}, {0.95F, 0x8E9296U}};

/** @brief What a recess remembers. */
typedef struct {
    control_recess shown; /**< @brief The last state. */
    uint32_t wall;        /**< @brief Number of its picture, #UI_PICTURE_NONE before the first state. */
} remembered;

/**
 * @brief Whether a state can be shown, as ui_kind::fits says.
 * @param given the state, a ::control_recess
 * @return false when a number of it is out of range
 */
static bool fits(const void *given) {
    const control_recess *const state = given;
    const bool formed = state->form == CONTROL_SLOT || state->form == CONTROL_DISPLAY_RECESS ||
                        state->form == CONTROL_SEAMED_RECESS || state->form == CONTROL_WRITING_RECESS ||
                        state->form == CONTROL_READING_RECESS;
    return control_is_metal(state->metal) && formed && ui_side_fits(state->width, CONTROL_RECESS_ROOM) &&
           ui_side_fits(state->height, CONTROL_RECESS_ROOM) && ui_length_fits(state->corner);
}

/**
 * @brief Whether two states look different.
 * @param one   a state
 * @param other another one
 * @return true when they do
 */
static bool differ(const control_recess *one, const control_recess *other) {
    return one->metal != other->metal || one->form != other->form || one->active != other->active ||
           fabsf(one->width - other->width) > 0.0F || fabsf(one->height - other->height) > 0.0F ||
           fabsf(one->corner - other->corner) > 0.0F;
}

/**
 * @brief Arranges a recess, as ui_kind::arrange says.
 * @param memory  the recess
 * @param given   its new state, a ::control_recess
 * @param time    not needed, because a recess changes at once
 * @param letters not needed, because a recess has no text
 * @param parts   receives the recess
 * @return its one part
 */
static ui_arranged arrange(void *memory, const void *given, double time, const ui_letters *letters, ui_part *parts) {
    (void)time;
    (void)letters;
    remembered *const recess = memory;
    const control_recess *const state = given;
    recess->wall = ui_picture_number(recess->wall, differ(state, &recess->shown));
    recess->shown = *state;
    const float around = 2.0F * CONTROL_RECESS_ROOM;
    parts[0] = (ui_part){.name = CONTROL_RECESS_WALL,
                         .picture = recess->wall,
                         .place = {0.0F, 0.0F, state->width + around, state->height + around}};
    return (ui_arranged){1, INFINITY};
}

/**
 * @brief Paints a slot.
 * @param target the target
 * @param inside where the keys or the picture lie
 * @param corner radius of their corners
 * @param metal  the metal around it
 */
static void draw_slot(ui_target *target, ui_rect inside, float corner, control_metal metal) {
    const ui_rect slot = ui_rect_grown(inside, CONTROL_RECESS_GAP);
    const float round = corner + CONTROL_RECESS_GAP;
    ui_draw_round_rect(target, ui_rect_moved(slot, 0.0F, LIGHT_FALL), round,
                       ui_color_faded(control_dimmed(UI_WHITE, control_plate_share(metal)), SLOT_LIGHT));
    control_draw_wall(target, slot, round, SLOT_SHADES, UI_COUNT(SLOT_SHADES), 1.0F);
    ui_draw_rim(target, slot, ui_rect_moved(slot, 0.0F, SLOT_FALL), round, SLOT_BLUR, ui_color_rgb(UI_BLACK, SLOT_SHADE));
}

/**
 * @brief Paints the wall around a display.
 * @param target the target
 * @param inside where its glass lies
 * @param corner radius of the corners of the glass
 * @param metal  the metal around it
 */
static void draw_display_recess(ui_target *target, ui_rect inside, float corner, control_metal metal) {
    const ui_rect wall = ui_rect_grown(inside, DISPLAY_WALL);
    const float round = corner + DISPLAY_WALL;
    control_draw_wall(target, wall, round, DISPLAY_SHADES, UI_COUNT(DISPLAY_SHADES), control_plate_share(metal));
    ui_draw_rim(target, wall, ui_rect_moved(wall, 0.0F, DISPLAY_FALL), round, DISPLAY_BLUR,
                ui_color_rgb(UI_BLACK, DISPLAY_SHADE));
}

/**
 * @brief Paints a hollow for a text.
 * @param target the target
 * @param inside where the text lies
 * @param how    how it is shaded
 * @param state  the recess
 */
static void draw_hollow(ui_target *target, ui_rect inside, const hollow *how, const control_recess *state) {
    const float round = state->corner;
    if (state->active && state->form == CONTROL_WRITING_RECESS) {
        ui_draw_rim(target, ui_rect_grown(inside, CONTROL_SEAM), inside, round + CONTROL_SEAM, 0.0F,
                    ui_color_rgb(PAINT_RED, 1.0F));
    } else {
        ui_draw_rim(target, ui_rect_moved(inside, 0.0F, LIGHT_FALL), inside, round, 0.0F, control_seam_light(state->metal));
    }
    const ui_stop ground[] = {{0.0F, ui_color_rgb(UI_BLACK, how->top)}, {inside.h, ui_color_rgb(UI_BLACK, how->low)}};
    ui_draw_round_ramp(target, inside, round, ground, UI_COUNT(ground));
    ui_draw_rim(target, inside, ui_rect_grown(inside, -HOLLOW_EDGE), round, 0.0F, ui_color_rgb(UI_BLACK, how->edge));
    ui_draw_rim(target, inside, ui_rect_moved(inside, 0.0F, how->fall), round, how->blur, ui_color_rgb(UI_BLACK, how->shade));
}

/**
 * @brief Paints a recess, as ui_kind::paint says.
 * @param memory the recess
 * @param part   its only part
 * @param target its clear picture
 */
static void paint(const void *memory, const ui_part *part, ui_target *target) {
    (void)part;
    const control_recess *const state = &((const remembered *)memory)->shown;
    const ui_rect inside = ui_rect_grown(ui_target_area(target), -CONTROL_RECESS_ROOM);
    switch (state->form) {
    case CONTROL_SLOT:
        draw_slot(target, inside, state->corner, state->metal);
        break;
    case CONTROL_DISPLAY_RECESS:
        draw_display_recess(target, inside, state->corner, state->metal);
        break;
    case CONTROL_SEAMED_RECESS:
        control_draw_seam(target, inside, state->corner, state->metal);
        break;
    case CONTROL_WRITING_RECESS:
        draw_hollow(target, inside, &WRITING, state);
        break;
    case CONTROL_READING_RECESS:
        draw_hollow(target, inside, &READING, state);
        break;
    }
}

const ui_kind *control_recess_kind(void) {
    static const ui_kind kind = {.memory = sizeof(remembered), .most_parts = 1, .fits = fits, .arrange = arrange, .paint = paint};
    return &kind;
}
