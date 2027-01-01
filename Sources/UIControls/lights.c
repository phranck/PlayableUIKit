/**
 * @file lights.c
 * @brief The dark spot a lamp is without a light, and the light with its white core and its glow.
 */
#include "lights.h"
#include "motion.h"
#include "shades.h"

/** @brief Color of a lamp in a key of the toolbar without its light, as 0xRRGGBB on light metal. */
#define OVAL_BULB 0x4D4D4DU
/** @brief How far the shade in the hole of a lamp and the light below it reach, in points. */
#define HOLE_FALL 1.0F
/** @brief Blur of that shade in points, twice the standard deviation. */
#define HOLE_BLUR 1.0F
/** @brief Opacity of that shade. */
#define HOLE_SHADE 0.667F
/** @brief How far the glow is wider than the lamp before it is blurred, in points. */
#define GLOW_SPREAD 1.0F
/** @brief Blur of the glow in points, twice the standard deviation. */
#define GLOW_BLUR 7.0F
/** @brief Opacity of the glow before it is blurred. */
#define GLOW_STRENGTH 0.75F
/** @brief Width of the thin dark edge that parts a lit lamp from its glow, in points. */
#define EDGE_WIDTH 0.5F
/** @brief Opacity of that edge. */
#define EDGE_SHADE 0.4F
/** @brief Opacity of the white core in the middle of a lit lamp. */
#define CORE_STRENGTH 0.65F
/** @brief Where the core ends, as a share of the way from the middle to the corner of the lamp's rectangle. */
#define CORE_END 0.6F

/** @brief Seconds a change of a light takes. */
#define CHANGE_SECONDS 0.18
/** @brief The same for whoever wants less motion. */
#define STILL_SECONDS 0.08

void control_change_light(ui_moment *moments, float from, float to, bool still) {
    const control_passage passage = {control_moment(0.0, from), control_moment(still ? STILL_SECONDS : CHANGE_SECONDS, to),
                                     CONTROL_PACE_QUICK};
    control_passage_moments(&passage, moments);
}

ui_rect control_lamp_place(ui_rect bulb) { return ui_rect_grown(bulb, CONTROL_LAMP_ROOM); }

/**
 * @brief Color of a lamp without its light.
 * @param metal how bright the metal is
 * @param bed   what the lamp lies in
 * @return the color
 */
static ui_color bulb_color(control_metal metal, control_lamp_bed bed) {
    switch (bed) {
    case CONTROL_LAMP_IN_OVAL:
        return control_dimmed(OVAL_BULB, control_tool_share(metal));
    case CONTROL_LAMP_IN_CAP:
        return ui_color_rgb(control_cap_lamp_color(metal), 1.0F);
    case CONTROL_LAMP_IN_TILE:
        return ui_color_rgb(control_tile_lamp_color(metal), 1.0F);
    case CONTROL_LAMP_IN_PLATE:
        break;
    }
    return ui_color_rgb(control_hollow_color(metal), 1.0F);
}

void control_draw_bulb(ui_target *target, control_metal metal, control_lamp_bed bed) {
    const ui_rect bulb = ui_rect_grown(ui_target_area(target), -CONTROL_LAMP_ROOM);
    const float round = fminf(bulb.w, bulb.h) / 2.0F;
    const bool is_hole = bed == CONTROL_LAMP_IN_CAP || bed == CONTROL_LAMP_IN_TILE;
    if (is_hole) {
        const ui_color light = bed == CONTROL_LAMP_IN_CAP ? control_low_light(metal) : control_seam_light(metal);
        ui_draw_round_rect(target, ui_rect_moved(bulb, 0.0F, HOLE_FALL), round, light);
    }
    ui_draw_round_rect(target, bulb, round, bulb_color(metal, bed));
    if (is_hole) {
        ui_draw_rim(target, bulb, ui_rect_moved(bulb, 0.0F, HOLE_FALL), round, HOLE_BLUR, ui_color_rgb(UI_BLACK, HOLE_SHADE));
    }
}

void control_draw_light(ui_target *target, uint32_t color) {
    const ui_rect bulb = ui_rect_grown(ui_target_area(target), -CONTROL_LAMP_ROOM);
    const float round = fminf(bulb.w, bulb.h) / 2.0F;
    ui_draw_shadow(target, ui_rect_grown(bulb, GLOW_SPREAD), round + GLOW_SPREAD, 0.0F, GLOW_BLUR,
                   ui_color_rgb(color, GLOW_STRENGTH));
    ui_draw_round_rect(target, ui_rect_grown(bulb, EDGE_WIDTH), round + EDGE_WIDTH, ui_color_rgb(UI_BLACK, EDGE_SHADE));
    ui_draw_round_rect(target, bulb, round, ui_color_rgb(color, 1.0F));
    const ui_stop core[] = {{0.0F, ui_color_rgb(UI_WHITE, CORE_STRENGTH)},
                            {CORE_END * sqrtf(bulb.w * bulb.w + bulb.h * bulb.h) / 2.0F, ui_color_rgb(UI_WHITE, 0.0F)}};
    ui_draw_round_light(target, bulb, round, bulb.x + bulb.w / 2.0F, bulb.y + bulb.h / 2.0F, core, UI_COUNT(core));
}
