/**
 * @file inlaid.c
 * @brief The round and the square cap of the settings, up and down. The light comes from straight above.
 */
#include "inlaid.h"
#include "caps.h"
#include "shades.h"

/** @brief How far the face of a round cap lies within it, in points. */
#define ROUND_EDGE 3.0F
/** @brief Where the light on the edge of a round cap has become the lower shade of its face, as a share of its height. */
#define ROUND_EDGE_TURN 0.45F
/** @brief How far the face of a square cap lies within it, in points. */
#define SQUARE_EDGE 2.0F
/** @brief How much of the lowest shade the sides of a square cap have. The rest is the lower shade of its face. */
#define SQUARE_SIDE_SHARE 0.38F

/** @brief Opacity of the shade that the upper edge of the hole throws onto a cap that is down. */
#define PRESS_SHADE 0.302F
/** @brief Blur of that shade in points, twice the standard deviation. */
#define PRESS_BLUR 4.0F
/** @brief How far it falls onto a round cap, in points. */
#define ROUND_PRESS_FALL 3.0F
/** @brief How far the hole around a round cap is wider than the cap, so that hardly any shade lies on its sides. */
#define ROUND_PRESS_BEYOND 1.0F
/** @brief How far the shade falls onto a square cap, in points. */
#define SQUARE_PRESS_FALL 4.0F
/** @brief How far the hole around a square cap is wider than the cap. */
#define SQUARE_PRESS_BEYOND 2.0F
/** @brief How much a square cap that is down is dimmed, evenly. */
#define SQUARE_PRESS_DIM 0.141F

/** @brief Opacity of the shade at the top of a round cap that is down. */
#define HOLLOW_TOP 0.149F
/** @brief Where the shade is weaker, as a share of the height. */
#define HOLLOW_UPPER_AT 0.3F
/** @brief Its opacity there. */
#define HOLLOW_UPPER 0.078F
/** @brief Where it is weaker still, before the light begins. */
#define HOLLOW_LOWER_AT 0.62F
/** @brief Its opacity there. */
#define HOLLOW_LOWER 0.051F
/** @brief How much of the light of a lower edge lies at the bottom of the hollow. */
#define HOLLOW_LIGHT_SHARE 0.32F
/** @brief Width of the thin shade around a round cap that is down, in points. */
#define HOLLOW_RING 1.0F
/** @brief Opacity of that shade. */
#define HOLLOW_RING_SHADE 0.122F
/** @brief How far the light on the lower edge of the hollow reaches, in points. */
#define HOLLOW_EDGE 1.5F
/** @brief Blur of that light in points, twice the standard deviation. */
#define HOLLOW_EDGE_BLUR 1.0F

void control_draw_seam(ui_target *target, ui_rect inside, float corner, control_metal metal) {
    const ui_rect seam = ui_rect_grown(inside, CONTROL_SEAM);
    const float round = corner + CONTROL_SEAM;
    ui_draw_round_rect(target, ui_rect_moved(seam, 0.0F, LIGHT_FALL), round, control_seam_light(metal));
    ui_draw_round_rect(target, seam, round, ui_color_rgb(control_seam_color(metal), 1.0F));
}

void control_draw_press(ui_target *target, ui_rect piece, float corner, float fall, float beyond) {
    const ui_rect hole = ui_rect_grown(ui_rect_moved(piece, 0.0F, fall), beyond);
    ui_draw_rim(target, piece, hole, corner, PRESS_BLUR, ui_color_rgb(UI_BLACK, PRESS_SHADE));
}

/**
 * @brief Paints the flat face of a cap.
 * @param target the target
 * @param face   where it lies
 * @param round  radius of its corners
 * @param colors the shades of the cap
 */
static void draw_face(ui_target *target, ui_rect face, float round, const control_cap_shades *colors) {
    const ui_stop stops[] = {{0.0F, colors->face_top}, {face.h, colors->face_low}};
    ui_draw_round_ramp(target, face, round, stops, UI_COUNT(stops));
}

/**
 * @brief Shades a round cap that is down: its face is hollow then and catches light at the lower edge.
 * @param target the target
 * @param cap    the cap
 * @param round  its radius
 * @param metal  the metal it lies in
 */
static void draw_hollow(ui_target *target, ui_rect cap, float round, control_metal metal) {
    const ui_color light = control_low_light(metal);
    const ui_stop hollow[] = {{0.0F, ui_color_rgb(UI_BLACK, HOLLOW_TOP)},
                              {HOLLOW_UPPER_AT * cap.h, ui_color_rgb(UI_BLACK, HOLLOW_UPPER)},
                              {HOLLOW_LOWER_AT * cap.h, ui_color_rgb(UI_BLACK, HOLLOW_LOWER)},
                              {cap.h, ui_color_faded(light, light.a * HOLLOW_LIGHT_SHARE)}};
    ui_draw_round_ramp(target, cap, round, hollow, UI_COUNT(hollow));
    ui_draw_rim(target, cap, ui_rect_moved(cap, 0.0F, -HOLLOW_EDGE), round, HOLLOW_EDGE_BLUR, light);
    ui_draw_rim(target, cap, ui_rect_grown(cap, -HOLLOW_RING), round, 0.0F, ui_color_rgb(UI_BLACK, HOLLOW_RING_SHADE));
    control_draw_press(target, cap, round + ROUND_PRESS_BEYOND, ROUND_PRESS_FALL, ROUND_PRESS_BEYOND);
}

/**
 * @brief Paints a round cap: its edge catches the light at the top, and the flat face lies on it.
 * @param target the target
 * @param cap    where it lies
 * @param state  its state
 * @param down   whether it is down
 */
static void draw_round(ui_target *target, ui_rect cap, const control_key *state, bool down) {
    const float round = control_cap_corner(state);
    const control_cap_shades colors = control_shades_of_cap(state->color, state->metal);
    const ui_stop edge[] = {{0.0F, colors.edge_top}, {ROUND_EDGE_TURN * cap.h, colors.face_low}, {cap.h, colors.edge_low}};
    ui_draw_round_ramp(target, cap, round, edge, UI_COUNT(edge));
    draw_face(target, ui_rect_grown(cap, -ROUND_EDGE), round, &colors);
    if (down) {
        draw_hollow(target, cap, round, state->metal);
    }
}

/**
 * @brief Paints the sloping edge of a square cap: bright at the top, even at both sides and darkest at the bottom. One shade
 * passes into the next only within the round corners.
 * @param target the target
 * @param cap    the cap
 * @param colors its shades
 */
static void draw_slope(ui_target *target, ui_rect cap, const control_cap_shades *colors) {
    const ui_color side = ui_color_mixed(colors->edge_low, colors->face_low, SQUARE_SIDE_SHARE);
    const float side_end = fmaxf(INLAID_CORNER, cap.h - INLAID_CORNER);
    const ui_stop slope[] = {{SQUARE_EDGE, colors->edge_top},
                             {INLAID_CORNER, side},
                             {side_end, side},
                             {fmaxf(side_end, cap.h - SQUARE_EDGE), colors->edge_low}};
    ui_draw_round_ramp(target, cap, INLAID_CORNER, slope, UI_COUNT(slope));
}

/**
 * @brief Paints a square cap. Down, its slope is gone, because the face lies in the hole.
 * @param target the target
 * @param cap    where it lies
 * @param state  its state
 * @param down   whether it is down
 */
static void draw_square(ui_target *target, ui_rect cap, const control_key *state, bool down) {
    const control_cap_shades colors = control_shades_of_cap(state->color, state->metal);
    if (down) {
        draw_face(target, cap, INLAID_CORNER, &colors);
    } else {
        draw_slope(target, cap, &colors);
    }
    draw_face(target, ui_rect_grown(cap, -SQUARE_EDGE), INLAID_CORNER - SQUARE_EDGE, &colors);
    if (down) {
        ui_draw_round_rect(target, cap, INLAID_CORNER, ui_color_rgb(UI_BLACK, SQUARE_PRESS_DIM));
        control_draw_press(target, cap, INLAID_CORNER, SQUARE_PRESS_FALL, SQUARE_PRESS_BEYOND);
    }
}

void control_draw_inlaid(ui_target *target, ui_rect cap, const control_key *state, bool down) {
    control_draw_seam(target, cap, control_cap_corner(state), state->metal);
    if (state->shape == CONTROL_ROUND) {
        draw_round(target, cap, state, down);
    } else {
        draw_square(target, cap, state, down);
    }
}
