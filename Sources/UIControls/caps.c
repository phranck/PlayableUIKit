/**
 * @file caps.c
 * @brief What a hand takes hold of: the key with a dish and the oval of the toolbar, up and down, the cap of a fader and the
 * slider of a scroll bar. The light comes from straight above.
 */
#include "caps.h"
#include "inlaid.h"
#include "openings.h"
#include "picture-key.h"
#include "shades.h"
#include "slabs.h"

/** @brief Upper shade of the face of a key, as a level of gray. A colored key has its own color there. */
#define FACE_TOP 0x9D
/** @brief Lower shade of the face. */
#define FACE_LOW 0x90
/** @brief How much lighter a gray key is than the shades it is drawn from. */
#define GRAY_LIGHTNESS 1.22F
/** @brief The brightest level of gray. */
#define LEVEL_MOST 255.0F

/** @brief Diameter of the dish in points. */
#define DISH_SIZE 31.111F
/** @brief How far below the middle the light of the dish lies, as a share of its diameter. */
#define DISH_LIGHT_DOWN 0.449F
/** @brief Where that light ends, as a share of the diameter. */
#define DISH_LIGHT_REACH 0.606F
/** @brief Opacity of the light on the upper edge of the face. */
#define EDGE_LIGHT 0.3F
/** @brief The same for its lower edge. */
#define EDGE_LIGHT_LOW 0.08F
/** @brief The same for both sides. */
#define EDGE_LIGHT_SIDE 0.07F
/** @brief Width of the light on the edges in points. */
#define EDGE_WIDTH 1.0F
/** @brief How much light a gray key keeps when it is down. The gray is lighter, so it takes more shade to look as deep. */
#define DOWN_GRAY_SHARE 0.75F
/** @brief The same for a colored one. */
#define DOWN_COLOR_SHARE 0.82F
/** @brief Opacity of the shadow the plate throws onto a key that is down. */
#define DOWN_SHADE 0.55F
/** @brief How far that shadow reaches, in points. */
#define DOWN_FALL 3.5F
/** @brief Its blur in points, twice the standard deviation. */
#define DOWN_BLUR 6.0F
/** @brief How far the shape that throws it is wider than the key, so that only its upper edge does. */
#define DOWN_BEYOND 20.0F

/** @brief Points around an oval for its groove and the light below it. */
#define OVAL_ROOM 2.0F
/** @brief Width of the groove around an oval in points. */
#define GROOVE_WIDTH 1.0F
/** @brief Width of the light and the shade on the edges of an oval in points. */
#define OVAL_EDGE 0.5F
/** @brief Opacity of the light on its upper edge. */
#define OVAL_LIGHT 0.5F
/** @brief Opacity of the shade on its lower edge. */
#define OVAL_SHADE 0.75F
/** @brief Upper color of an oval that is down, as 0xRRGGBB. */
#define OVAL_DOWN_TOP 0x8E8E8EU
/** @brief Its lower color. */
#define OVAL_DOWN_LOW 0x858585U
/** @brief Color of its lower edge. */
#define OVAL_DOWN_EDGE 0x1F1F1FU
/** @brief Width of that edge in points. */
#define OVAL_DOWN_EDGE_WIDTH 0.6F
/** @brief Opacity of the shadow the plate throws onto it. */
#define OVAL_DOWN_SHADE 0.65F
/** @brief How far that shadow reaches, in points. */
#define OVAL_DOWN_FALL 2.0F
/** @brief Its blur in points, twice the standard deviation. */
#define OVAL_DOWN_BLUR 2.0F

/** @brief How much the round ends count for the bend to the side. The whole width counts for the rest. */
#define DOME_END_SHARE 0.55F
/** @brief How much weaker the light gets where the face bends to the side. */
#define DOME_SIDE_LOSS 0.35F
/** @brief Share of the light the face has where it hardly bends. */
#define DOME_FLAT_LIGHT 0.55F
/** @brief Opacity of the strongest light on the bulge, 0 to 255. */
#define DOME_LIGHT 92.0F
/** @brief Opacity of its strongest shade, 0 to 255. */
#define DOME_SHADE 50.0F

/** @brief Opacity of the light and the shade around the hole of a lamp. */
#define HOLE_EDGE 0.72F
/** @brief Their width in points. */
#define HOLE_EDGE_WIDTH 0.7F

/** @brief How far the wide shadow of the cap of a fader falls, in points. */
#define FADER_FALL 3.4F
/** @brief Its blur in points, twice the standard deviation. */
#define FADER_BLUR 4.5F
/** @brief Its opacity. */
#define FADER_SHADE 0.25F
/** @brief How far the shadow close to the cap falls, in points. */
#define FADER_NEAR_FALL 0.9F
/** @brief Its blur in points, twice the standard deviation. */
#define FADER_NEAR_BLUR 1.5F
/** @brief Its opacity. */
#define FADER_NEAR_SHADE 0.28F
/** @brief Width of the dark edge around the cap in points. */
#define FADER_EDGE 0.5F
/** @brief Opacity of that edge. */
#define FADER_EDGE_SHADE 0.55F
/** @brief Radius of the dot on the cap in points. */
#define FADER_DOT 3.25F

/** @brief Number of ridges across the middle of a slider. */
#define RIDGES 7
/** @brief Distance from one ridge to the next in points. */
#define RIDGE_STEP 3.0F
/** @brief How far a ridge stays away from the sides, in points. */
#define RIDGE_WALL 3.0F
/** @brief Width of the light on a ridge, and of the shade below it, in points. */
#define RIDGE_WIDTH 1.0F
/** @brief Opacity of that light. */
#define RIDGE_LIGHT 0.3F
/** @brief Opacity of that shade. */
#define RIDGE_SHADE 0.42F

/** @brief Shades of the dish from its top to its bottom, as levels of gray. */
static const int DISH_LEVELS[] = {0x82, 0x86, 0x8B, 0x8F, 0x95, 0x9B, 0xA3, 0xAA, 0xB0, 0xB5, 0xBA};

/** @brief A place in the light of the dish. */
typedef struct {
    float at;      /**< @brief Share of the way from the middle of the light to its end. */
    float opacity; /**< @brief Opacity of white there. */
} glint;

/** @brief How the light of the dish fades from its middle to its end. */
static const glint DISH_LIGHT[] = {{0.0F, 0.3F},    {0.333F, 0.182F}, {0.5F, 0.098F},
                                   {0.667F, 0.04F}, {0.833F, 0.013F}, {1.0F, 0.0F}};

float control_cap_room(control_key_shape shape) {
    switch (shape) {
    case CONTROL_OVAL:
        return OVAL_ROOM;
    case CONTROL_ROUND:
    case CONTROL_SQUARE:
        return INLAID_ROOM;
    case CONTROL_PICTURE_KEY:
        return PICTURE_KEY_ROOM;
    case CONTROL_DISH:
    case CONTROL_FLAT:
    case CONTROL_TILE_KEY:
        break;
    }
    return 0.0F;
}

float control_cap_corner(const control_key *state) {
    switch (state->shape) {
    case CONTROL_OVAL:
    case CONTROL_ROUND:
        return fminf(state->width, state->height) / 2.0F;
    case CONTROL_SQUARE:
        return INLAID_CORNER;
    case CONTROL_PICTURE_KEY:
        return PICTURE_KEY_CORNER;
    case CONTROL_FLAT:
    case CONTROL_TILE_KEY:
        return fmaxf(state->left_corner, state->right_corner);
    case CONTROL_DISH:
        break;
    }
    return CONTROL_DISH_CORNER;
}

/**
 * @brief A shade of a key in its color. Gray is lifted as a whole. A color goes to black below the upper shade of the face and to
 * white above it.
 * @param color color of the key
 * @param level the shade as a level of gray, 0 to 255
 * @return the color
 */
static ui_color shade_of(control_cap_color color, int level) {
    const float gray = (float)level;
    const float top = (float)FACE_TOP;
    if (color == CONTROL_GRAY_CAP) {
        return control_dimmed(UI_WHITE, gray * GRAY_LIGHTNESS / LEVEL_MOST);
    }
    if (level <= FACE_TOP) {
        return control_dimmed(control_accent(color), gray / top);
    }
    return ui_color_mixed(ui_color_rgb(UI_WHITE, 1.0F), ui_color_rgb(control_accent(color), 1.0F),
                          (gray - top) / (LEVEL_MOST - top));
}

/**
 * @brief Fills a key with the gradient of its face.
 * @param target the target
 * @param cap    the key
 * @param round  radius of its corners
 * @param color  its color
 */
static void fill_face(ui_target *target, ui_rect cap, float round, control_cap_color color) {
    const ui_stop face[] = {{0.0F, shade_of(color, FACE_TOP)}, {cap.h, shade_of(color, FACE_LOW)}};
    ui_draw_round_ramp(target, cap, round, face, UI_COUNT(face));
}

/**
 * @brief Paints the dish of a key. It is hollow: darkest at the top and brightest at the bottom, where the light falls on it.
 * @param target the target
 * @param cap    the key
 * @param color  its color
 */
static void draw_dish(ui_target *target, ui_rect cap, control_cap_color color) {
    const float round = DISH_SIZE / 2.0F;
    const float middle_x = cap.x + cap.w / 2.0F;
    const float middle_y = cap.y + cap.h / 2.0F;
    const ui_rect dish = {middle_x - round, middle_y - round, DISH_SIZE, DISH_SIZE};
    ui_stop hollow[UI_COUNT(DISH_LEVELS)];
    for (int index = 0; index < UI_COUNT(DISH_LEVELS); index++) {
        hollow[index].at = dish.h * (float)index / (float)(UI_COUNT(DISH_LEVELS) - 1);
        hollow[index].color = shade_of(color, DISH_LEVELS[index]);
    }
    ui_draw_round_ramp(target, dish, round, hollow, UI_COUNT(hollow));
    ui_stop light[UI_COUNT(DISH_LIGHT)];
    for (int index = 0; index < UI_COUNT(DISH_LIGHT); index++) {
        light[index].at = DISH_LIGHT[index].at * DISH_LIGHT_REACH * DISH_SIZE;
        light[index].color = ui_color_rgb(UI_WHITE, DISH_LIGHT[index].opacity);
    }
    ui_draw_round_light(target, dish, round, middle_x, middle_y + DISH_LIGHT_DOWN * DISH_SIZE, light, UI_COUNT(light));
}

/**
 * @brief Paints a square key with a dish.
 * @param target the target
 * @param cap    where it lies
 * @param state  its state
 * @param down   whether it is down. It then looks the same on every metal, so what it lacks already while it is up counts
 */
static void draw_dish_key(ui_target *target, ui_rect cap, const control_key *state, bool down) {
    const float raised = control_key_share(state->metal);
    fill_face(target, cap, CONTROL_DISH_CORNER, state->color);
    ui_draw_rim(target, cap, ui_rect_moved(cap, 0.0F, EDGE_WIDTH), CONTROL_DISH_CORNER, 0.0F, ui_color_rgb(UI_WHITE, EDGE_LIGHT));
    ui_draw_rim(target, cap, ui_rect_moved(cap, 0.0F, -EDGE_WIDTH), CONTROL_DISH_CORNER, 0.0F,
                ui_color_rgb(UI_WHITE, EDGE_LIGHT_LOW));
    ui_draw_rim(target, cap, ui_rect_moved(cap, EDGE_WIDTH, 0.0F), CONTROL_DISH_CORNER, 0.0F,
                ui_color_rgb(UI_WHITE, EDGE_LIGHT_SIDE));
    ui_draw_rim(target, cap, ui_rect_moved(cap, -EDGE_WIDTH, 0.0F), CONTROL_DISH_CORNER, 0.0F,
                ui_color_rgb(UI_WHITE, EDGE_LIGHT_SIDE));
    draw_dish(target, cap, state->color);
    if (!down) {
        ui_draw_round_rect(target, cap, CONTROL_DISH_CORNER, ui_color_rgb(UI_BLACK, 1.0F - raised));
        return;
    }
    const float kept = state->color == CONTROL_GRAY_CAP ? DOWN_GRAY_SHARE : DOWN_COLOR_SHARE;
    ui_draw_round_rect(target, cap, CONTROL_DISH_CORNER, ui_color_rgb(UI_BLACK, 1.0F - kept));
    const ui_rect beyond = {cap.x - DOWN_BEYOND, cap.y + DOWN_FALL, cap.w + 2.0F * DOWN_BEYOND, cap.h + DOWN_BEYOND};
    ui_draw_rim(target, cap, beyond, CONTROL_DISH_CORNER, DOWN_BLUR, ui_color_rgb(UI_BLACK, DOWN_SHADE));
}

/**
 * @brief How strongly the light from above falls on a place of the bulge.
 * @param cap    the oval
 * @param across distance of the place from its middle to the right, in points
 * @param below  distance from its middle downwards
 * @return from -1 for the deepest shade to 1 for the brightest light
 */
static float dome_light(ui_rect cap, float across, float below) {
    const float round = cap.h / 2.0F;
    const float end = copysignf(fmaxf(0.0F, fabsf(across) - (cap.w / 2.0F - round)), across) / round;
    const float side = DOME_END_SHARE * end + (1.0F - DOME_END_SHARE) * across / (cap.w / 2.0F);
    const float down = below / round;
    const float slope = -down * (1.0F - DOME_SIDE_LOSS * side * side);
    return slope * (DOME_FLAT_LIGHT + (1.0F - DOME_FLAT_LIGHT) * fminf(1.0F, sqrtf(side * side + down * down)));
}

/**
 * @brief Paints the light and the shade on the bulge of an oval. A noise finer than a step of gray hides those steps.
 * @param target the target, in which the oval is painted already
 * @param cap    the oval
 */
static void draw_dome(ui_target *target, ui_rect cap) {
    const ui_cells cells = ui_target_cells(target, cap);
    uint32_t number = UI_NUMBER_START;
    for (int row = cells.top; row < cells.bottom; row++) {
        for (int column = cells.left; column < cells.right; column++) {
            const float x = ui_cell_center(column, target->scale);
            const float y = ui_cell_center(row, target->scale);
            const float light = dome_light(cap, x - cap.x - cap.w / 2.0F, y - cap.y - cap.h / 2.0F);
            number = ui_number_after(number);
            const float noise = ui_number_as_share(number) - 0.5F;
            const float strength = (fabsf(light) * (light > 0.0F ? DOME_LIGHT : DOME_SHADE) + noise) / LEVEL_MOST;
            const float share = ui_rect_share(cap, cap.h / 2.0F, x, y, target->scale);
            ui_pixel_blend(ui_target_pixel(target, column, row),
                           ui_pixel_of(ui_color_rgb(light > 0.0F ? UI_WHITE : UI_BLACK, ui_number_share(strength) * share)));
        }
    }
}

/**
 * @brief Paints the edges of the hole a lamp lies in: shade above it and light below.
 * @param target the target
 * @param cap    the oval
 */
static void draw_hole(ui_target *target, ui_rect cap) {
    const ui_rect hole = {cap.x + (cap.w - CONTROL_OVAL_LAMP_WIDTH) / 2.0F, cap.y + (cap.h - CONTROL_OVAL_LAMP_HEIGHT) / 2.0F,
                          CONTROL_OVAL_LAMP_WIDTH, CONTROL_OVAL_LAMP_HEIGHT};
    const float round = CONTROL_OVAL_LAMP_HEIGHT / 2.0F;
    ui_draw_rim(target, ui_rect_moved(hole, 0.0F, -HOLE_EDGE_WIDTH), hole, round, 0.0F, ui_color_rgb(UI_BLACK, HOLE_EDGE));
    ui_draw_rim(target, ui_rect_moved(hole, 0.0F, HOLE_EDGE_WIDTH), hole, round, 0.0F, ui_color_rgb(UI_WHITE, HOLE_EDGE));
}

/**
 * @brief Paints a gray piece with round ends that stands in a track. Its edge is that of the track the other way round: light at
 * the top and shade at the bottom.
 * @param target the target
 * @param piece  where it lies
 */
static void draw_gray_oval(ui_target *target, ui_rect piece) {
    const float round = fminf(piece.w, piece.h) / 2.0F;
    fill_face(target, piece, round, CONTROL_GRAY_CAP);
    ui_draw_rim(target, piece, ui_rect_moved(piece, 0.0F, OVAL_EDGE), round, 0.0F, ui_color_rgb(UI_WHITE, OVAL_LIGHT));
    ui_draw_rim(target, piece, ui_rect_moved(piece, 0.0F, -OVAL_EDGE), round, 0.0F, ui_color_rgb(UI_BLACK, OVAL_SHADE));
}

/**
 * @brief Paints a key of the toolbar with its groove. All of it follows the metal.
 * @param target the target
 * @param cap    where it lies, without the groove
 * @param metal  the metal it lies in
 * @param down   whether it is down
 */
static void draw_oval_key(ui_target *target, ui_rect cap, control_metal metal, bool down) {
    const float round = cap.h / 2.0F;
    const ui_rect groove = ui_rect_grown(cap, GROOVE_WIDTH);
    control_draw_track(target, groove, metal);
    if (down) {
        const ui_stop face[] = {{0.0F, ui_color_rgb(OVAL_DOWN_TOP, 1.0F)}, {cap.h, ui_color_rgb(OVAL_DOWN_LOW, 1.0F)}};
        ui_draw_round_ramp(target, cap, round, face, UI_COUNT(face));
        ui_draw_rim(target, cap, ui_rect_moved(cap, 0.0F, OVAL_DOWN_FALL), round, OVAL_DOWN_BLUR,
                    ui_color_rgb(UI_BLACK, OVAL_DOWN_SHADE));
        ui_draw_rim(target, cap, ui_rect_moved(cap, 0.0F, -OVAL_DOWN_EDGE_WIDTH), round, 0.0F,
                    ui_color_rgb(OVAL_DOWN_EDGE, 1.0F));
    } else {
        draw_gray_oval(target, cap);
    }
    draw_dome(target, cap);
    draw_hole(target, cap);
    ui_draw_round_rect(target, groove, groove.h / 2.0F, ui_color_rgb(UI_BLACK, 1.0F - control_tool_share(metal)));
}

void control_draw_cap(ui_target *target, ui_rect cap, const control_key *state, bool down) {
    switch (state->shape) {
    case CONTROL_DISH:
        draw_dish_key(target, cap, state, down);
        break;
    case CONTROL_OVAL:
        draw_oval_key(target, cap, state->metal, down);
        break;
    case CONTROL_ROUND:
    case CONTROL_SQUARE:
        control_draw_inlaid(target, cap, state, down);
        break;
    case CONTROL_FLAT:
        control_draw_flat_key(target, cap, state, down);
        break;
    case CONTROL_TILE_KEY:
        control_draw_tile_key(target, cap, state, down);
        break;
    case CONTROL_PICTURE_KEY:
        control_draw_picture_key(target, cap, state, down);
        break;
    }
}

void control_draw_fader_cap(ui_target *target, ui_rect cap) {
    const float round = cap.h / 2.0F;
    ui_draw_shadow(target, ui_rect_moved(cap, 0.0F, FADER_FALL), round, 0.0F, FADER_BLUR, ui_color_rgb(UI_BLACK, FADER_SHADE));
    ui_draw_shadow(target, ui_rect_moved(cap, 0.0F, FADER_NEAR_FALL), round, 0.0F, FADER_NEAR_BLUR,
                   ui_color_rgb(UI_BLACK, FADER_NEAR_SHADE));
    const ui_rect around = ui_rect_grown(cap, FADER_EDGE);
    ui_draw_round_rect(target, around, around.h / 2.0F, ui_color_rgb(UI_BLACK, FADER_EDGE_SHADE));
    fill_face(target, cap, round, CONTROL_GRAY_CAP);
    ui_draw_round_rect(target, ui_rect_grown(cap, FADER_DOT - round), FADER_DOT, ui_color_rgb(PAINT_RED, 1.0F));
}

void control_draw_slider(ui_target *target, ui_rect slider) {
    draw_gray_oval(target, slider);
    const float first = slider.y + slider.h / 2.0F - (float)(RIDGES - 1) / 2.0F * RIDGE_STEP;
    for (int index = 0; index < RIDGES; index++) {
        const float middle = first + (float)index * RIDGE_STEP;
        const ui_rect light = {slider.x + RIDGE_WALL, middle - RIDGE_WIDTH, slider.w - 2.0F * RIDGE_WALL, RIDGE_WIDTH};
        ui_draw_rect(target, light, ui_color_rgb(UI_WHITE, RIDGE_LIGHT));
        ui_draw_rect(target, ui_rect_moved(light, 0.0F, RIDGE_WIDTH), ui_color_rgb(UI_BLACK, RIDGE_SHADE));
    }
}
