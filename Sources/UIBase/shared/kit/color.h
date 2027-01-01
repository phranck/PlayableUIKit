/**
 * @file color.h
 * @brief Colors and how strongly two of them differ.
 */
#ifndef KIT_COLOR_H
#define KIT_COLOR_H

#include <math.h>
#include <stdbool.h>
#include <stdint.h>

/** @brief Black as 0xRRGGBB. */
#define UI_BLACK 0x000000U
/** @brief White as 0xRRGGBB. */
#define UI_WHITE 0xFFFFFFU

/** @brief A lit dot of a blue display as 0xRRGGBB. The keys in the color of a display have it too. */
#define UI_BLUE_DOT 0x75B5C5U
/** @brief The same for a white display. */
#define UI_WHITE_DOT 0xCDD6E6U
/** @brief The same for an amber one. */
#define UI_AMBER_DOT 0xD7A84CU

/** @brief How much red counts for the light of a color. The three shares are those of sRGB and add up to 1. */
#define UI_LIGHT_OF_RED 0.2126F
/** @brief How much green counts for the light of a color. */
#define UI_LIGHT_OF_GREEN 0.7152F
/** @brief How much blue counts for the light of a color. */
#define UI_LIGHT_OF_BLUE 0.0722F

/** @brief A color of the sRGB space, not multiplied with its opacity. */
typedef struct {
    float r; /**< @brief Red, 0 to 1. */
    float g; /**< @brief Green, 0 to 1. */
    float b; /**< @brief Blue, 0 to 1. */
    float a; /**< @brief Opacity, from 0 for clear to 1. */
} ui_color;

/** @brief A color in OKLab, where distances match what the eye sees. */
typedef struct {
    float lightness; /**< @brief From 0 for black to 1 for white. */
    float a;         /**< @brief From green below 0 to red above 0. */
    float b;         /**< @brief From blue below 0 to yellow above 0. */
} ui_lab;

/**
 * @brief Light of a channel as sRGB defines it.
 * @param channel strength of the channel, 0 to 1
 * @return its light, 0 to 1
 */
double ui_color_channel_light(float channel);

/**
 * @brief A color in OKLab.
 * @param red   light of its red channel, 0 to 1
 * @param green light of its green channel, 0 to 1
 * @param blue  light of its blue channel, 0 to 1
 * @return the color
 */
ui_lab ui_lab_of_light(double red, double green, double blue);

/**
 * @brief A color of OKLab in sRGB.
 * @param color the color
 * @param shown receives whether sRGB can show it. The channels of another one are cut off
 * @return the color, opaque
 */
ui_color ui_lab_color(ui_lab color, bool *shown);

/**
 * @brief Distance of two colors as the eye sees it.
 * @param first  one color
 * @param second the other color
 * @return 0 for the same color, 1 from black to white
 */
static inline float ui_lab_distance(ui_lab first, ui_lab second) {
    const float light = first.lightness - second.lightness;
    const float a = first.a - second.a;
    const float b = first.b - second.b;
    return sqrtf(light * light + a * a + b * b);
}

/** @brief Colors that are added up for their mean. Without a color all fields are 0. */
typedef struct {
    double lightness; /**< @brief Sum of their lightness. */
    double a;         /**< @brief Sum of their first color axis. */
    double b;         /**< @brief Sum of their second one. */
    int count;        /**< @brief Their number. */
} ui_lab_sum;

/**
 * @brief Adds a color to a sum.
 * @param sum   the sum
 * @param color the color
 */
static inline void ui_lab_sum_add(ui_lab_sum *sum, ui_lab color) {
    sum->lightness += (double)color.lightness;
    sum->a += (double)color.a;
    sum->b += (double)color.b;
    sum->count++;
}

/**
 * @brief The mean of the colors in a sum.
 * @param sum the sum, of at least one color
 * @return their mean
 */
static inline ui_lab ui_lab_sum_mean(const ui_lab_sum *sum) {
    const double count = (double)sum->count;
    return (ui_lab){(float)(sum->lightness / count), (float)(sum->a / count), (float)(sum->b / count)};
}

/**
 * @brief A color from its usual notation.
 * @param hex     the color as 0xRRGGBB
 * @param opacity its opacity, 0 to 1
 * @return the color
 */
ui_color ui_color_rgb(uint32_t hex, float opacity);

/**
 * @brief Black that darkens what lies below.
 * @param opacity 0 to 255
 * @return the color
 */
ui_color ui_color_dark(int opacity);

/**
 * @brief White that lightens what lies below.
 * @param opacity 0 to 255
 * @return the color
 */
ui_color ui_color_light(int opacity);

/**
 * @brief The same color with another opacity.
 * @param color   the color
 * @param opacity the new opacity, 0 to 1
 * @return the color
 */
ui_color ui_color_faded(ui_color color, float opacity);

/**
 * @brief Mixes two opaque colors.
 * @param first  the first color
 * @param second the second color
 * @param share  how much of the first one is in the mixture, 0 to 1
 * @return the mixture, opaque
 */
ui_color ui_color_mixed(ui_color first, ui_color second, float share);

/**
 * @brief Contrast of two opaque colors, as WCAG defines it.
 * @param first  one color
 * @param second the other color
 * @return from 1 for the same luminance to 21 for black and white
 */
float ui_color_contrast(ui_color first, ui_color second);

/**
 * @brief Whether small text reads without effort on a ground.
 *
 * WCAG overrates colored lettering on dark grounds and dark lettering on medium ones. The square of the lightness in OKLab
 * follows the eye there too, so a pair needs a contrast of 4.5 and enough of a difference between these squares.
 * @param ink    color of the lettering, opaque
 * @param ground color behind it, opaque
 * @return true for a pair that is easy to read. Both colors may change places
 */
bool ui_color_reads_well(ui_color ink, ui_color ground);

/**
 * @brief Makes a color lighter or darker, whichever changes it less, until it reads well on a ground. Its hue stays.
 * @param ink    the color. It stays as it is where that would change it too much to be recognized
 * @param ground the color behind it, opaque
 * @return true when `ink` reads well afterwards
 */
bool ui_color_make_readable(ui_color *ink, ui_color ground);

#endif
