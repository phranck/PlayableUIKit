/**
 * @file color.c
 * @brief Colors and their contrast.
 */
#include <kit/color.h>
#include <kit/exact.h>
#include <kit/number.h>
#include <math.h>

ui_color ui_color_rgb(uint32_t hex, float opacity) {
    ui_color color = {(float)((hex >> 16U) & 255U) / 255.0F, (float)((hex >> 8U) & 255U) / 255.0F, (float)(hex & 255U) / 255.0F,
                      opacity};
    return color;
}

ui_color ui_color_dark(int opacity) { return ui_color_rgb(0U, (float)opacity / 255.0F); }

ui_color ui_color_light(int opacity) { return ui_color_rgb(0xFFFFFFU, (float)opacity / 255.0F); }

ui_color ui_color_faded(ui_color color, float opacity) {
    color.a = opacity;
    return color;
}

ui_color ui_color_mixed(ui_color first, ui_color second, float share) {
    const float rest = 1.0F - share;
    return (ui_color){first.r * share + second.r * rest, first.g * share + second.g * rest, first.b * share + second.b * rest,
                      1.0F};
}

/**
 * @brief Light of a channel. A polynomial instead of a power, because that is the same on every system.
 * @param channel strength of the channel, 0 to 1
 * @return its light, 0 to 1
 */
static float light_of(float channel) { return channel * (channel * (channel * 0.305306011F + 0.682171111F) + 0.012522878F); }

/**
 * @brief Luminance of a color.
 * @param color the color, whose opacity is not read
 * @return 0 for black to 1 for white
 */
static float luminance(ui_color color) {
    return UI_LIGHT_OF_RED * light_of(color.r) + UI_LIGHT_OF_GREEN * light_of(color.g) + UI_LIGHT_OF_BLUE * light_of(color.b);
}

/** @brief What WCAG adds to a luminance for the light a screen reflects. */
#define GLARE 0.05

float ui_color_contrast(ui_color first, ui_color second) {
    const float one = luminance(first) + (float)GLARE;
    const float other = luminance(second) + (float)GLARE;
    return fmaxf(one, other) / fminf(one, other);
}

/** @brief Least contrast of WCAG for small text. */
#define LEAST_CONTRAST 4.5
/** @brief The least difference between the squared lightness of lettering and ground. */
#define LEAST_SIGHT 0.55F
/** @brief Below this lightness all colors look equally dark. */
#define DARKEST_SIGHT 0.21F
/** @brief How far one step moves the lightness of a color that is hard to read. */
#define LIGHTNESS_STEP 0.01F
/** @brief The most steps after which it is still recognized. */
#define LIGHTNESS_STEPS 30
/** @brief How much of the chroma goes with each step where sRGB cannot show a color. */
#define CHROMA_STEP 0.02F
/** @brief How far outside of sRGB a channel may lie and still count as shown. */
#define SHOWN_ERROR 0.002

// A power, because the rule for readable text needs it more exact than light_of()
double ui_color_channel_light(float channel) {
    const double value = (double)channel;
    return value <= 0.04045 ? value / 12.92 : ui_exact_power((value + 0.055) / 1.055, 2.4);
}

/**
 * @brief The inverse of ui_color_channel_light().
 * @param light the light. What is outside of 0 to 1 is cut off
 * @return the strength of the channel, 0 to 1
 */
static float channel_of(double light) {
    const double cut = fmin(1.0, fmax(0.0, light));
    return (float)(cut <= 0.0031308 ? 12.92 * cut : 1.055 * ui_exact_power(cut, 1.0 / 2.4) - 0.055);
}

/**
 * @brief Relative luminance of WCAG.
 * @param color the color
 * @return 0 for black to 1 for white
 */
static double exact_luminance(ui_color color) {
    return (double)UI_LIGHT_OF_RED * ui_color_channel_light(color.r) +
           (double)UI_LIGHT_OF_GREEN * ui_color_channel_light(color.g) +
           (double)UI_LIGHT_OF_BLUE * ui_color_channel_light(color.b);
}

// The matrices are those Björn Ottosson published for OKLab. They lead through the cones of the eye for long, middle and short
// waves
ui_lab ui_lab_of_light(double red, double green, double blue) {
    const double far = ui_exact_power(0.4122214708 * red + 0.5363325363 * green + 0.0514459929 * blue, 1.0 / 3.0);
    const double mid = ui_exact_power(0.2119034982 * red + 0.6806995451 * green + 0.1073969566 * blue, 1.0 / 3.0);
    const double near = ui_exact_power(0.0883024619 * red + 0.2817188376 * green + 0.6299787005 * blue, 1.0 / 3.0);
    return (ui_lab){(float)(0.2104542553 * far + 0.7936177850 * mid - 0.0040720468 * near),
                    (float)(1.9779984951 * far - 2.4285922050 * mid + 0.4505937099 * near),
                    (float)(0.0259040371 * far + 0.7827717662 * mid - 0.8086757660 * near)};
}

/**
 * @brief Converts a color.
 * @param color the color
 * @return the same color in OKLab
 */
static ui_lab to_lab(ui_color color) {
    return ui_lab_of_light(ui_color_channel_light(color.r), ui_color_channel_light(color.g), ui_color_channel_light(color.b));
}

ui_color ui_lab_color(ui_lab color, bool *shown) {
    const double lightness = (double)color.lightness;
    const double a = (double)color.a;
    const double b = (double)color.b;
    const double far = lightness + 0.3963377774 * a + 0.2158037573 * b;
    const double mid = lightness - 0.1055613458 * a - 0.0638541728 * b;
    const double near = lightness - 0.0894841775 * a - 1.2914855480 * b;
    const double light[] = {4.0767416621 * far * far * far - 3.3077115913 * mid * mid * mid + 0.2309699292 * near * near * near,
                            -1.2684380046 * far * far * far + 2.6097574011 * mid * mid * mid - 0.3413193965 * near * near * near,
                            -0.0041960863 * far * far * far - 0.7034186147 * mid * mid * mid + 1.7076147010 * near * near * near};
    *shown = true;
    for (int index = 0; index < UI_COUNT(light); index++) {
        *shown = *shown && light[index] >= -SHOWN_ERROR && light[index] <= 1.0 + SHOWN_ERROR;
    }
    return (ui_color){channel_of(light[0]), channel_of(light[1]), channel_of(light[2]), 1.0F};
}

/**
 * @brief A color with another lightness. It keeps as much of its chroma as sRGB can show there.
 * @param color     the color
 * @param lightness the new lightness, 0 to 1
 * @return the color in sRGB
 */
static ui_color at_lightness(ui_lab color, float lightness) {
    bool shown = false;
    ui_color moved = {0.0F, 0.0F, 0.0F, 1.0F};
    for (int step = 0; !shown && (float)step * CHROMA_STEP <= 1.0F; step++) {
        const float share = 1.0F - (float)step * CHROMA_STEP;
        moved = ui_lab_color((ui_lab){lightness, share * color.a, share * color.b}, &shown);
    }
    return moved;
}

bool ui_color_reads_well(ui_color ink, ui_color ground) {
    const double one = exact_luminance(ink) + GLARE;
    const double other = exact_luminance(ground) + GLARE;
    if (fmax(one, other) / fmin(one, other) < LEAST_CONTRAST) {
        return false;
    }
    const float sight = fmaxf(DARKEST_SIGHT, to_lab(ink).lightness);
    const float behind = fmaxf(DARKEST_SIGHT, to_lab(ground).lightness);
    return fabsf(sight * sight - behind * behind) >= LEAST_SIGHT;
}

bool ui_color_make_readable(ui_color *ink, ui_color ground) {
    if (ui_color_reads_well(*ink, ground)) {
        return true;
    }
    const ui_lab color = to_lab(*ink);
    for (int step = 1; step <= LIGHTNESS_STEPS; step++) {
        for (int way = 1; way >= -1; way -= 2) {
            const float lightness = color.lightness + (float)(way * step) * LIGHTNESS_STEP;
            if (lightness < 0.0F || lightness > 1.0F) {
                continue;
            }
            const ui_color moved = at_lightness(color, lightness);
            if (ui_color_reads_well(moved, ground)) {
                *ink = ui_color_faded(moved, ink->a);
                return true;
            }
        }
    }
    return false;
}
