/**
 * @file openings.c
 * @brief Openings in the metal, darker than it, with light on the edge that faces upwards.
 */
#include "openings.h"
#include "shades.h"

/** @brief Opacity of the light on the lower edge of a groove. */
#define TRACK_SHINE 0.28F
/** @brief Opacity of the shadow its upper edge throws into it. */
#define TRACK_SHADE 0.75F
/** @brief How far both reach, in points. */
#define TRACK_EDGE 0.5F

void control_draw_track(ui_target *target, ui_rect track, control_metal metal) {
    const float round = fminf(track.w, track.h) / 2.0F;
    const ui_rect below = ui_rect_moved(track, 0.0F, TRACK_EDGE);
    ui_draw_round_rect(target, below, round, ui_color_faded(control_dimmed(UI_WHITE, control_plate_share(metal)), TRACK_SHINE));
    ui_draw_round_rect(target, track, round, ui_color_rgb(control_hollow_color(metal), 1.0F));
    ui_draw_rim(target, track, below, round, 0.0F, ui_color_rgb(UI_BLACK, TRACK_SHADE));
}
