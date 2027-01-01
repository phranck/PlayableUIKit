/**
 * @file glass.c
 * @brief The lines between the dots, the glass, its frame and the shade on it.
 */
#include "panes.h"
#include <displays/glass.h>

/** @brief What shows in the gaps between the dots, as 0xRRGGBB: the glass over the dark ground. */
#define GAP_COLOR 0x06090BU
/** @brief The ground around the glass at its top, as 0xRRGGBB. */
#define GROUND_TOP 0x16181AU
/** @brief The ground at its bottom, as 0xRRGGBB. */
#define GROUND_BOTTOM 0x0C0D0EU
/** @brief The glass as 0xRRGGBB. */
#define GLASS_COLOR 0x05080AU
/** @brief Opacity of the glass over the ground. */
#define GLASS_OPACITY 0.92F
/** @brief Points of the ground that show around the glass. */
#define GROUND_WIDTH 2.0F
/** @brief Radius the corners of the glass have at least, in points. */
#define LEAST_CORNER 1.0F

/** @brief A shadow or a line of light along an inner edge. */
typedef struct {
    uint32_t color; /**< @brief Its color as 0xRRGGBB. */
    float opacity;  /**< @brief Its opacity, 0 to 1. */
    float down;     /**< @brief How far it falls downwards, in points. A negative one comes from below. */
    float blur;     /**< @brief Blur of its edge in points, twice the standard deviation, or 0 for a sharp one. */
} rim;

/** @brief The shadow of the frame on the ground. */
static const rim GROUND_SHADOW = {UI_BLACK, 0.7F, 2.0F, 5.0F};
/** @brief The light on the lower edge of the ground. */
static const rim GROUND_LIGHT = {UI_WHITE, 0.04F, -1.0F, 0.0F};
/** @brief The light on the lower edge of the glass. */
static const rim GLASS_LIGHT = {UI_WHITE, 0.05F, -1.0F, 0.0F};
/** @brief The dark line below the upper edge of the glass. */
static const rim GLASS_SHADOW = {UI_BLACK, 0.6F, 1.0F, 0.0F};
/** @brief The wide shade of a recess on its display. */
static const rim WIDE_SHADE = {UI_BLACK, 0.75F, 5.8F, 14.0F};
/** @brief The narrow one close to its edge. */
static const rim NARROW_SHADE = {UI_BLACK, 0.6F, 2.2F, 4.0F};

float display_field_length(int dots) { return (float)dots * DISPLAY_DOT_PITCH - (DISPLAY_DOT_PITCH - DISPLAY_DOT_SIDE); }

float display_glass_length(int dots) { return (float)dots * DISPLAY_DOT_PITCH + 2.0F * DISPLAY_PAD; }

uint32_t display_rest_color(display_phosphor phosphor) {
    // 0.5625 of an unlit dot, which is its share of the area, and the rest of the gap. They are mixed as light and not as sRGB
    // values, which would be darker.
    static const uint32_t colors[] = {[DISPLAY_BLUE] = 0x162226U, [DISPLAY_WHITE] = 0x1B1F26U, [DISPLAY_AMBER] = 0x231D0FU};
    return colors[phosphor];
}

/**
 * @brief Draws a shadow or a line of light along the inner edge of a rectangle.
 * @param target the target
 * @param rect   the rectangle
 * @param corner radius of its corners
 * @param edge   what falls onto it
 */
static void draw_edge(ui_target *target, ui_rect rect, float corner, const rim *edge) {
    const ui_rect moved = ui_rect_moved(rect, 0.0F, edge->down);
    ui_draw_rim(target, rect, moved, corner, edge->blur, ui_color_rgb(edge->color, edge->opacity));
}

void display_draw_lattice(ui_target *target, int columns, int rows) {
    const ui_color color = ui_color_rgb(GAP_COLOR, 1.0F);
    const float gap = DISPLAY_DOT_PITCH - DISPLAY_DOT_SIDE;
    // The gap behind the last dot lies outside of the field
    for (int column = 0; column < columns - 1; column++) {
        ui_draw_rect(target, (ui_rect){(float)column * DISPLAY_DOT_PITCH + DISPLAY_DOT_SIDE, 0.0F, gap, target->h}, color);
    }
    for (int row = 0; row < rows - 1; row++) {
        ui_draw_rect(target, (ui_rect){0.0F, (float)row * DISPLAY_DOT_PITCH + DISPLAY_DOT_SIDE, target->w, gap}, color);
    }
}

void display_draw_frame(ui_target *target, float corner) {
    const ui_rect ground = ui_target_area(target);
    const ui_stop stops[] = {{0.0F, ui_color_rgb(GROUND_TOP, 1.0F)}, {ground.h, ui_color_rgb(GROUND_BOTTOM, 1.0F)}};
    ui_draw_round_ramp(target, ground, corner, stops, UI_COUNT(stops));
    draw_edge(target, ground, corner, &GROUND_SHADOW);
    draw_edge(target, ground, corner, &GROUND_LIGHT);
    const ui_rect glass = ui_rect_grown(ground, -GROUND_WIDTH);
    const float glass_corner = fmaxf(corner - GROUND_WIDTH, LEAST_CORNER);
    ui_draw_round_rect(target, glass, glass_corner, ui_color_rgb(GLASS_COLOR, GLASS_OPACITY));
    draw_edge(target, glass, glass_corner, &GLASS_LIGHT);
    draw_edge(target, glass, glass_corner, &GLASS_SHADOW);
}

void display_draw_shade(ui_target *target, float corner) {
    draw_edge(target, ui_target_area(target), corner, &WIDE_SHADE);
    draw_edge(target, ui_target_area(target), corner, &NARROW_SHADE);
}

bool display_paint_lattice(int columns, int rows, float scale, uint8_t *pixels) {
    ui_target target = {0};
    if (!ui_target_open(&target, display_field_length(columns), display_field_length(rows), scale, pixels)) {
        return false;
    }
    display_draw_lattice(&target, columns, rows);
    ui_target_close(&target);
    return true;
}

bool display_paint_frame(float width, float height, float corner, float scale, uint8_t *pixels) {
    ui_target target = {0};
    if (!ui_target_open(&target, width, height, scale, pixels)) {
        return false;
    }
    display_draw_frame(&target, corner);
    ui_target_close(&target);
    return true;
}

bool display_paint_shade(float width, float height, float corner, float scale, uint8_t *pixels) {
    ui_target target = {0};
    if (!ui_target_open(&target, width, height, scale, pixels)) {
        return false;
    }
    display_draw_shade(&target, corner);
    ui_target_close(&target);
    return true;
}
