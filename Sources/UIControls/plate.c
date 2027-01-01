/**
 * @file plate.c
 * @brief A plate of metal with its grain, its raised edge and its shadow.
 */
#include "shades.h"
#include "walls.h"
#include <controls/plate.h>
#include <kit/kind.h>

/** @brief Specks of the grain per point. */
#define SPECKS_PER_POINT 2.0F
/** @brief Opacity of the brightest speck. */
#define SPECK_LIGHT 0.136F
/** @brief Opacity of the darkest one. */
#define SPECK_SHADE 0.085F
/** @brief How many numbers lie between a speck and the one below it, more than any row has. */
#define GRAIN_ROW 65536U

/** @brief Width of the raised edge in points. */
#define EDGE_WIDTH 1.5F
/** @brief Opacity of the shade at its lower end. */
#define EDGE_SHADE 0.3F
/** @brief How far that shade reaches upwards, in points. */
#define EDGE_FALL 0.7F
/** @brief Its blur in points, twice the standard deviation. */
#define EDGE_BLUR 1.7F

/** @brief Shades of the raised edge: bright where the light falls on it, dark at the bottom. */
static const wall_shade EDGE_SHADES[] = {{0.05F, 0xAAAAAAU}, {0.38F, 0x959595U}, {0.6F, 0x797979U}, {0.9F, 0x585858U}};

/** @brief One of the shadows of a plate. */
typedef struct {
    float fall;    /**< @brief How far it falls in points. */
    float blur;    /**< @brief Its blur in points, twice the standard deviation. */
    float opacity; /**< @brief How dark it is, 0 to 1. */
} shadow;

/** @brief The shadow of a plate near the ground. */
static const shadow NEAR_SHADOWS[] = {{0.0F, CONTROL_PLATE_NEAR_BLUR, CONTROL_PLATE_NEAR_SHADE}};
/** @brief The shadows of a plate that floats: a wide one and one close to it. */
static const shadow HIGH_SHADOWS[] = {{17.5F, 26.0F, 0.34F}, {5.0F, 6.0F, 0.42F}};

/** @brief What a plate remembers. */
typedef struct {
    control_plate shown; /**< @brief The last state. */
    uint32_t shadow;     /**< @brief Number of the picture of its shadow, #UI_PICTURE_NONE before the first state. */
    uint32_t metal;      /**< @brief Number of the picture of the metal. */
    uint32_t edge;       /**< @brief Number of the picture of its edge. */
} remembered;

/**
 * @brief Whether a state can be shown, as ui_kind::fits says.
 * @param given the state, a ::control_plate
 * @return false when a number of it is out of range
 */
static bool fits(const void *given) {
    const control_plate *const state = given;
    const bool lifted =
        state->lift == CONTROL_PLATE_FLAT || state->lift == CONTROL_PLATE_NEAR || state->lift == CONTROL_PLATE_HIGH;
    return control_is_metal(state->metal) && lifted && ui_side_fits(state->width, CONTROL_PLATE_ROOM) &&
           ui_side_fits(state->height, CONTROL_PLATE_ROOM) && ui_length_fits(state->corner);
}

/**
 * @brief Numbers the pictures for a new state.
 * @param plate the plate with its last state
 * @param state the new state
 */
static void number_pictures(remembered *plate, const control_plate *state) {
    const control_plate *const shown = &plate->shown;
    const bool reshaped = fabsf(state->width - shown->width) > 0.0F || fabsf(state->height - shown->height) > 0.0F ||
                          fabsf(state->corner - shown->corner) > 0.0F;
    const bool changed = reshaped || state->metal != shown->metal;
    plate->shadow = ui_picture_number(plate->shadow, reshaped || state->lift != shown->lift);
    plate->metal = ui_picture_number(plate->metal, changed);
    plate->edge = ui_picture_number(plate->edge, changed);
}

/**
 * @brief Arranges a plate, as ui_kind::arrange says.
 * @param memory  the plate
 * @param given   its new state, a ::control_plate
 * @param time    not needed, because a plate changes at once
 * @param letters not needed, because a plate has no text
 * @param parts   receives the plate with what it has of shadow and edge
 * @return the parts
 */
static ui_arranged arrange(void *memory, const void *given, double time, const ui_letters *letters, ui_part *parts) {
    (void)time;
    (void)letters;
    remembered *const plate = memory;
    const control_plate *const state = given;
    number_pictures(plate, state);
    plate->shown = *state;
    const ui_rect place = {CONTROL_PLATE_ROOM, CONTROL_PLATE_ROOM, state->width, state->height};
    int count = 0;
    if (state->lift != CONTROL_PLATE_FLAT) {
        parts[count++] =
            (ui_part){.name = CONTROL_PLATE_SHADOW, .picture = plate->shadow, .place = ui_rect_grown(place, CONTROL_PLATE_ROOM)};
    }
    parts[count++] = (ui_part){.name = CONTROL_PLATE_METAL, .picture = plate->metal, .place = place};
    if (state->edged) {
        parts[count++] = (ui_part){.name = CONTROL_PLATE_EDGE, .picture = plate->edge, .place = place};
    }
    return (ui_arranged){count, INFINITY};
}

/**
 * @brief How bright a speck of the grain is. The same place always has the same one.
 * @param column column of the speck
 * @param row    its row
 * @return from -1 for the darkest to 1 for the brightest, most often near 0
 */
static float speck_at(uint32_t column, uint32_t row) {
    const uint32_t first = ui_number_after(ui_number_after(UI_NUMBER_START + row * GRAIN_ROW + column));
    const uint32_t second = ui_number_after(first);
    return ui_number_as_share(first) + ui_number_as_share(second) - 1.0F;
}

/**
 * @brief Paints the metal with its grain.
 * @param target the target, which the plate fills
 * @param metal  how bright it is
 * @param corner radius of its corners
 */
static void draw_metal(ui_target *target, control_metal metal, float corner) {
    const ui_rect whole = ui_target_area(target);
    const ui_color plate = ui_color_rgb(control_plate_color(metal), 1.0F);
    const ui_color light = control_dimmed(UI_WHITE, control_plate_share(metal));
    const ui_color shade = ui_color_rgb(UI_BLACK, 1.0F);
    for (int row = 0; row < target->rows; row++) {
        const float y = ui_cell_center(row, target->scale);
        for (int column = 0; column < target->columns; column++) {
            const float x = ui_cell_center(column, target->scale);
            const float speck = speck_at((uint32_t)(x * SPECKS_PER_POINT), (uint32_t)(y * SPECKS_PER_POINT));
            const ui_color color = speck > 0.0F ? ui_color_mixed(light, plate, speck * SPECK_LIGHT)
                                                : ui_color_mixed(shade, plate, -speck * SPECK_SHADE);
            ui_pixel_blend(ui_target_pixel(target, column, row),
                           ui_pixel_of(color) * ui_rect_share(whole, corner, x, y, target->scale));
        }
    }
}

/**
 * @brief Paints the raised edge around a plate.
 * @param target the target, which the plate fills
 * @param metal  how bright it is
 * @param corner radius of its corners
 */
static void draw_edge(ui_target *target, control_metal metal, float corner) {
    const ui_rect whole = ui_target_area(target);
    control_draw_wall(target, whole, corner, EDGE_SHADES, UI_COUNT(EDGE_SHADES), control_plate_share(metal));
    ui_draw_rim(target, whole, ui_rect_moved(whole, 0.0F, -EDGE_FALL), corner, EDGE_BLUR, ui_color_rgb(UI_BLACK, EDGE_SHADE));
    ui_draw_hole(target, ui_rect_grown(whole, -EDGE_WIDTH), corner - EDGE_WIDTH);
}

/**
 * @brief Paints the shadow of a plate.
 * @param target the target, #CONTROL_PLATE_ROOM larger than the plate on every side
 * @param state  its state
 */
static void draw_shadow(ui_target *target, const control_plate *state) {
    const bool high = state->lift == CONTROL_PLATE_HIGH;
    const shadow *const shadows = high ? HIGH_SHADOWS : NEAR_SHADOWS;
    const int count = high ? UI_COUNT(HIGH_SHADOWS) : UI_COUNT(NEAR_SHADOWS);
    const ui_rect plate = ui_rect_grown(ui_target_area(target), -CONTROL_PLATE_ROOM);
    for (int index = 0; index < count; index++) {
        ui_draw_shadow(target, ui_rect_moved(plate, 0.0F, shadows[index].fall), state->corner, 0.0F, shadows[index].blur,
                       ui_color_rgb(UI_BLACK, shadows[index].opacity));
    }
}

/**
 * @brief Paints a part of a plate, as ui_kind::paint says.
 * @param memory the plate
 * @param part   the part
 * @param target its clear picture
 */
static void paint(const void *memory, const ui_part *part, ui_target *target) {
    const control_plate *const state = &((const remembered *)memory)->shown;
    if (part->name == CONTROL_PLATE_SHADOW) {
        draw_shadow(target, state);
    } else if (part->name == CONTROL_PLATE_METAL) {
        draw_metal(target, state->metal, state->corner);
    } else {
        draw_edge(target, state->metal, state->corner);
    }
}

const ui_kind *control_plate_kind(void) {
    static const ui_kind kind = {.memory = sizeof(remembered), .most_parts = 3, .fits = fits, .arrange = arrange, .paint = paint};
    return &kind;
}
