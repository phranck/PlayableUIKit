/**
 * @file shades.c
 * @brief The one place where every shade of the metal and of the keys stands.
 */
#include "shades.h"
#include <math.h>

/** @brief How much darker the cap in the color of a display is on dark metal. */
#define DISPLAY_CAP_LOSS 0.18F
/** @brief How much darker the lower shade of its face is than the upper one. */
#define DISPLAY_CAP_FALL 0.06F
/** @brief How much white its upper edge has. */
#define DISPLAY_CAP_LIGHT 0.45F
/** @brief How much darker its lower edge is. */
#define DISPLAY_CAP_SHADE 0.42F

/** @brief The dark color in every head as 0xRRGGBB. The rest of a head is the metal, so it is as bright as the metal allows. */
#define HEAD_GROUND 0x1C2126U
/** @brief How much of the metal the upper shade of a head has, 0 to 1. */
#define HEAD_TOP_METAL 0.5F
/** @brief The same for its lower shade. */
#define HEAD_LOW_METAL 0.42F
/** @brief Opacity of the name on a dark head. */
#define HEAD_NAME_INK 0.76F

/** @brief The shades of a cap as 0xRRGGBB. */
typedef struct {
    uint32_t face_top; /**< @brief Upper shade of its face. */
    uint32_t face_low; /**< @brief Lower shade of its face. */
    uint32_t edge_top; /**< @brief Its upper edge, which lies in the light. */
    uint32_t edge_low; /**< @brief Its lower edge. */
} cap_colors;

/** @brief Everything that depends on how bright the metal is. */
typedef struct {
    uint32_t plate;     /**< @brief Color of the plate as 0xRRGGBB. */
    uint32_t print;     /**< @brief Color of what is printed on it. */
    uint32_t hollow;    /**< @brief Color of what lies in it without a light. Its lightness in OKLCH is 0.07 below the plate. */
    uint32_t seam;      /**< @brief Color of the seam around what is let into it. */
    uint32_t cap_lamp;  /**< @brief Color of a lamp without its light in a round or square cap. */
    uint32_t tile_lamp; /**< @brief Color of a lamp without its light in a tile. */
    float plate_share;  /**< @brief How much light the plate keeps, 0 to 1. */
    float key_share;    /**< @brief The same for a raised key of the player. */
    float tool_share;   /**< @brief The same for a key of the toolbar. */
    float seam_light;   /**< @brief Opacity of the light on the lower edge of a seam. */
    float low_light;    /**< @brief Opacity of the light on the lower edge of what lies hollow in a cap. */
    float deep;         /**< @brief How much of their dark shades the colored caps have, 0 to 1. */
    cap_colors gray;    /**< @brief The gray cap, which is of the metal itself but lighter. */
    uint32_t tile_top;  /**< @brief Upper shade of a tile. */
    uint32_t tile_low;  /**< @brief Its lower shade. */
    float tile_light;   /**< @brief Opacity of the light on its upper edge. */
    float key_light;    /**< @brief The same for a flat key. */
    float soft_light;   /**< @brief Opacity of the light on the lower edge of a flat key that is down. */
    uint32_t soft_ink;  /**< @brief Color of words on the metal that explain something. */
    uint32_t head_ink;  /**< @brief Color of words on a dark head. */
    uint32_t cap_ink;   /**< @brief Color of words and signs on a gray key. */
} shades;

/** @brief The shades of each metal. */
static const shades SHADES[] = {
    [CONTROL_LIGHT] = {.plate = 0x7C7C7CU,
                       .print = 0xE9EBECU,
                       .hollow = 0x686868U,
                       .seam = 0x404040U,
                       .cap_lamp = 0x474747U,
                       .tile_lamp = 0x5C5C5CU,
                       .plate_share = 1.0F,
                       .key_share = 1.0F,
                       .tool_share = 1.0F,
                       .seam_light = 0.251F,
                       .low_light = 0.451F,
                       .deep = 0.0F,
                       .gray = {0xB4B4B4U, 0xA8A8A8U, 0xDEDEDEU, 0x6E6E6EU},
                       .tile_top = 0x858585U,
                       .tile_low = 0x7A7A7AU,
                       .tile_light = 0.361F,
                       .key_light = 0.522F,
                       .soft_light = 0.322F,
                       .soft_ink = 0xDFE1E2U,
                       .head_ink = 0xEEF0F1U,
                       .cap_ink = 0x15181AU},
    [CONTROL_MEDIUM] = {.plate = 0x5D5D5DU,
                        .print = 0xE2E4E5U,
                        .hollow = 0x4A4A4AU,
                        .seam = 0x2B2B2BU,
                        .cap_lamp = 0x363636U,
                        .tile_lamp = 0x3F3F3FU,
                        .plate_share = 0.75F,
                        .key_share = 1.0F,
                        .tool_share = 0.7F,
                        .seam_light = 0.18F,
                        .low_light = 0.29F,
                        .deep = 0.5F,
                        .gray = {0x7D7D7DU, 0x717171U, 0xB0B0B0U, 0x454545U},
                        .tile_top = 0x656565U,
                        .tile_low = 0x5B5B5BU,
                        .tile_light = 0.259F,
                        .key_light = 0.322F,
                        .soft_light = 0.2F,
                        .soft_ink = 0xD5D7D8U,
                        .head_ink = 0xDADCDDU,
                        .cap_ink = 0xF0F0F0U},
    [CONTROL_DARK] = {.plate = 0x3E3E3EU,
                      .print = 0xC8CACCU,
                      .hollow = 0x2C2C2CU,
                      .seam = 0x181818U,
                      .cap_lamp = 0x242424U,
                      .tile_lamp = 0x222222U,
                      .plate_share = 0.5F,
                      .key_share = 0.9F,
                      .tool_share = 0.52F,
                      .seam_light = 0.122F,
                      .low_light = 0.22F,
                      .deep = 1.0F,
                      .gray = {0x5E5E5EU, 0x545454U, 0x909090U, 0x2E2E2EU},
                      .tile_top = 0x464646U,
                      .tile_low = 0x3C3C3CU,
                      .tile_light = 0.18F,
                      .key_light = 0.22F,
                      .soft_light = 0.141F,
                      .soft_ink = 0xB6B8BAU,
                      .head_ink = 0xC8CACCU,
                      .cap_ink = 0xD0D1D2U},
};

/** @brief A colored cap on light and on dark metal. On medium metal it lies between both. */
typedef struct {
    cap_colors light; /**< @brief Its shades on light metal. */
    cap_colors dark;  /**< @brief Its shades on dark metal, so that it never shines brighter than a lamp. */
} accent;

/** @brief The colors of the metal's own keys. */
static const accent ACCENTS[] = {
    [CONTROL_YELLOW_CAP] = {{0xEFB051U, 0xE2A445U, 0xFFDCA4U, 0x9A6A20U}, {0xCB9340U, 0xBD8737U, 0xECC484U, 0x6D4A14U}},
    [CONTROL_RED_CAP] = {{0xEE585FU, 0xE24D54U, 0xFF9EA2U, 0x9C2F35U}, {0xC9484EU, 0xBB3F45U, 0xE88A8EU, 0x6E1F23U}},
    [CONTROL_GREEN_CAP] = {{0x95C872U, 0x8ABC68U, 0xCDEBB6U, 0x587F3EU}, {0x7AA95BU, 0x6F9C51U, 0xA9D08DU, 0x3B5A28U}},
    [CONTROL_ALARM_CAP] = {{0xD5434AU, 0xC6363DU, 0xFF9EA2U, 0x9C2F35U}, {0xD5434AU, 0xC6363DU, 0xE88A8EU, 0x6E1F23U}},
};

/** @brief The color of a lit dot of each display, from which the caps in its color follow. */
static const uint32_t DOTS[] = {
    [CONTROL_AMBER_DISPLAY_CAP] = UI_AMBER_DOT,
    [CONTROL_BLUE_DISPLAY_CAP] = UI_BLUE_DOT,
    [CONTROL_WHITE_DISPLAY_CAP] = UI_WHITE_DOT,
};

bool control_is_metal(control_metal metal) { return metal == CONTROL_LIGHT || metal == CONTROL_MEDIUM || metal == CONTROL_DARK; }

/**
 * @brief Whether a cap has the color of a display.
 * @param color the color
 * @return true for one of the three
 */
static bool is_display_cap(control_cap_color color) {
    return color == CONTROL_AMBER_DISPLAY_CAP || color == CONTROL_BLUE_DISPLAY_CAP || color == CONTROL_WHITE_DISPLAY_CAP;
}

bool control_is_cap_color(control_cap_color color) {
    return color == CONTROL_GRAY_CAP || color == CONTROL_YELLOW_CAP || color == CONTROL_RED_CAP || color == CONTROL_GREEN_CAP ||
           color == CONTROL_ALARM_CAP || is_display_cap(color);
}

uint32_t control_plate_color(control_metal metal) { return SHADES[metal].plate; }

uint32_t control_print_color(control_metal metal) { return SHADES[metal].print; }

uint32_t control_hollow_color(control_metal metal) { return SHADES[metal].hollow; }

uint32_t control_seam_color(control_metal metal) { return SHADES[metal].seam; }

uint32_t control_cap_lamp_color(control_metal metal) { return SHADES[metal].cap_lamp; }

uint32_t control_tile_lamp_color(control_metal metal) { return SHADES[metal].tile_lamp; }

float control_plate_share(control_metal metal) { return SHADES[metal].plate_share; }

float control_key_share(control_metal metal) { return SHADES[metal].key_share; }

float control_tool_share(control_metal metal) { return SHADES[metal].tool_share; }

ui_color control_seam_light(control_metal metal) { return ui_color_rgb(UI_WHITE, SHADES[metal].seam_light); }

ui_color control_low_light(control_metal metal) { return ui_color_rgb(UI_WHITE, SHADES[metal].low_light); }

control_tile_shades control_shades_of_tile(control_metal metal) {
    const shades *const all = &SHADES[metal];
    return (control_tile_shades){ui_color_rgb(all->tile_top, 1.0F), ui_color_rgb(all->tile_low, 1.0F),
                                 ui_color_rgb(UI_WHITE, all->tile_light)};
}

control_tile_shades control_shades_of_head(control_metal metal) {
    const ui_color plate = ui_color_rgb(SHADES[metal].plate, 1.0F);
    const ui_color ground = ui_color_rgb(HEAD_GROUND, 1.0F);
    return (control_tile_shades){ui_color_mixed(plate, ground, HEAD_TOP_METAL), ui_color_mixed(plate, ground, HEAD_LOW_METAL),
                                 ui_color_rgb(UI_WHITE, 0.0F)};
}

bool control_is_ink(control_ink ink) {
    return ink == CONTROL_PRINT_INK || ink == CONTROL_SOFT_INK || ink == CONTROL_HEAD_INK || ink == CONTROL_HEAD_NAME_INK ||
           ink == CONTROL_CAP_INK;
}

/**
 * @brief The color of words on a key. Only gray and red get dark enough on darker metal for light ones.
 * @param cap   color of the key
 * @param metal the metal around it
 * @return the color as 0xRRGGBB
 */
static uint32_t cap_ink(control_cap_color cap, control_metal metal) {
    if (cap == CONTROL_ALARM_CAP) {
        return UI_WHITE;
    }
    return cap == CONTROL_GRAY_CAP || cap == CONTROL_RED_CAP ? SHADES[metal].cap_ink : SHADES[CONTROL_LIGHT].cap_ink;
}

ui_color control_ink_color(control_ink ink, control_cap_color cap, control_metal metal, bool dimmed) {
    const shades *const all = &SHADES[metal];
    const float kept = dimmed ? DIMMED_SHARE : 1.0F;
    switch (ink) {
    case CONTROL_SOFT_INK:
        return ui_color_rgb(all->soft_ink, kept);
    case CONTROL_HEAD_INK:
        return ui_color_rgb(all->head_ink, kept);
    case CONTROL_HEAD_NAME_INK:
        return ui_color_rgb(all->head_ink, kept * HEAD_NAME_INK);
    case CONTROL_CAP_INK:
        return ui_color_rgb(cap_ink(cap, metal), kept);
    case CONTROL_PRINT_INK:
        break;
    }
    return ui_color_rgb(all->print, kept);
}

bool control_same_color(ui_color one, ui_color other) {
    return !(fabsf(one.r - other.r) > 0.0F || fabsf(one.g - other.g) > 0.0F || fabsf(one.b - other.b) > 0.0F ||
             fabsf(one.a - other.a) > 0.0F);
}

ui_color control_key_light(control_metal metal) { return ui_color_rgb(UI_WHITE, SHADES[metal].key_light); }

ui_color control_soft_light(control_metal metal) { return ui_color_rgb(UI_WHITE, SHADES[metal].soft_light); }

ui_color control_dimmed(uint32_t hex, float share) {
    const ui_color color = ui_color_rgb(hex, 1.0F);
    return (ui_color){color.r * share, color.g * share, color.b * share, 1.0F};
}

uint32_t control_accent(control_cap_color color) { return is_display_cap(color) ? DOTS[color] : ACCENTS[color].light.face_top; }

/**
 * @brief A color between the shade of light and that of dark metal.
 * @param light the shade on light metal as 0xRRGGBB
 * @param dark  the shade on dark metal
 * @param deep  how much of the second one it has, 0 to 1
 * @return the color
 */
static ui_color between(uint32_t light, uint32_t dark, float deep) {
    return ui_color_mixed(ui_color_rgb(dark, 1.0F), ui_color_rgb(light, 1.0F), deep);
}

/**
 * @brief The shades of a cap in the color of a display, all of which follow from its lit dot.
 * @param color its color
 * @param deep  how deep its shades are, 0 on light and 1 on dark metal
 * @return the shades
 */
static control_cap_shades shades_of_display_cap(control_cap_color color, float deep) {
    const float kept = 1.0F - DISPLAY_CAP_LOSS * deep;
    const ui_color top = control_dimmed(DOTS[color], kept);
    return (control_cap_shades){top, control_dimmed(DOTS[color], kept * (1.0F - DISPLAY_CAP_FALL)),
                                ui_color_mixed(ui_color_rgb(UI_WHITE, 1.0F), top, DISPLAY_CAP_LIGHT),
                                control_dimmed(DOTS[color], kept * (1.0F - DISPLAY_CAP_SHADE))};
}

control_cap_shades control_shades_of_cap(control_cap_color color, control_metal metal) {
    const shades *const all = &SHADES[metal];
    if (is_display_cap(color)) {
        return shades_of_display_cap(color, all->deep);
    }
    const cap_colors *const light = color == CONTROL_GRAY_CAP ? &all->gray : &ACCENTS[color].light;
    const cap_colors *const dark = color == CONTROL_GRAY_CAP ? &all->gray : &ACCENTS[color].dark;
    return (control_cap_shades){
        between(light->face_top, dark->face_top, all->deep), between(light->face_low, dark->face_low, all->deep),
        between(light->edge_top, dark->edge_top, all->deep), between(light->edge_low, dark->edge_low, all->deep)};
}
