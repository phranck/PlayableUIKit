/**
 * @file matrix.c
 * @brief A color matrix sampled from a square picture, with light from nearby dots in the gaps.
 */
#include <displays/matrix.h>
#include <math.h>

/** @brief Number of samples across each axis. */
#define DOTS 45
/** @brief Two lit pixels follow each gap. */
#define PITCH 3
/** @brief Color channels in BGRA order, excluding opacity. */
#define CHANNELS 3

_Static_assert(DISPLAY_MATRIX_SIDE == DOTS * PITCH + 1, "The matrix begins and ends with a gap.");

/** @brief The light of one dot before the glass. */
typedef struct {
    float color[CHANNELS]; /**< @brief Mean blue, green and red values in byte units. */
} sample;

/**
 * @brief Averages a square of the picture. Each source pixel contributes in proportion to the area it covers.
 * @param source top row first, with no padding
 * @param side   length of a row in pixels
 * @param column zero-based dot column
 * @param row    zero-based dot row
 * @return the light of that dot
 */
static sample sample_dot(const uint8_t *source, int side, int column, int row) {
    const double step = (double)side / DOTS;
    const double left = column * step;
    const double top = row * step;
    const double right = fmin((column + 1) * step, side);
    const double bottom = fmin((row + 1) * step, side);
    sample dot = {0};
    for (int y = (int)top; y < bottom; y++) {
        const double height = fmin(y + 1, bottom) - fmax(y, top);
        for (int x = (int)left; x < right; x++) {
            const double width = fmin(x + 1, right) - fmax(x, left);
            const double area = width * height / (step * step);
            const uint8_t *const pixel = &source[(size_t)(y * side + x) * UI_PIXEL_BYTES];
            for (int channel = 0; channel < CHANNELS; channel++) {
                dot.color[channel] = (float)(dot.color[channel] + area * pixel[channel]);
            }
        }
    }
    return dot;
}

/** @brief A pixel's share of the light from the nearest dot and its two neighbors along one axis. */
typedef struct {
    int first;        /**< @brief Index of the first contributing dot. */
    int count;        /**< @brief Number of dots within the display, from one to three. */
    double weight[3]; /**< @brief Weights normalized over the dots that are present. */
} spread;

/**
 * @brief Finds the Gaussian weights along one axis. A gap uses the dot to its right or below as the nearest one.
 * @param pixel column or row in the output
 * @return the clipped and normalized weights
 */
static spread spread_at(int pixel) {
    const int nearest = pixel / PITCH;
    const int first = nearest > 0 ? nearest - 1 : 0;
    const int end = nearest + 2 < DOTS ? nearest + 2 : DOTS;
    spread light = {.first = first, .count = end - first};
    double total = 0.0;
    for (int index = 0; index < light.count; index++) {
        const double distance = (double)pixel / PITCH - 0.5 - (first + index);
        light.weight[index] = exp(-1.85 * distance * distance);
        total += light.weight[index];
    }
    for (int index = 0; index < light.count; index++) {
        light.weight[index] /= total;
    }
    return light;
}

/**
 * @brief Measures the shadow of the rounded edge in the glass.
 * @param x pixel column from the left
 * @param y pixel row from the top
 * @return fraction of light that reaches the viewer
 */
static double transmission(int x, int y) {
    const double center = (DISPLAY_MATRIX_SIDE - 1) * 0.5;
    const double radius = 10.0;
    const double straight = DISPLAY_MATRIX_SIDE * 0.5 - radius;
    const double dx = fmax(0.0, fabs(x - center) - straight);
    const double dy = fmax(0.0, fabs(y - center) - straight);
    const double depth = fmax(0.0, radius - sqrt(dx * dx + dy * dy));
    return 1.0 - 0.49 * exp(-depth / 3.7);
}

/**
 * @brief Paints one pixel, combining the local light with the reflection from above.
 * @param dots       samples in row order
 * @param axis       weights shared by rows and columns
 * @param x          pixel column
 * @param y          pixel row
 * @param reflection fraction of reflected light on this row
 * @param pixel      receives four opaque BGRA bytes
 */
static void paint_pixel(const sample *dots, const spread *axis, int x, int y, double reflection, uint8_t *pixel) {
    static const double dark[CHANNELS] = {28.0, 22.0, 16.0};
    static const double gap[CHANNELS] = {9.0, 6.0, 3.0};
    const spread *const across = &axis[x];
    const spread *const down = &axis[y];
    double halo[CHANNELS] = {0};
    for (int row = 0; row < down->count; row++) {
        for (int column = 0; column < across->count; column++) {
            const sample *const neighbor = &dots[(down->first + row) * DOTS + across->first + column];
            const double weight = down->weight[row] * across->weight[column];
            for (int channel = 0; channel < CHANNELS; channel++) {
                halo[channel] += weight * neighbor->color[channel];
            }
        }
    }
    const double shade = transmission(x, y);
    for (int channel = 0; channel < CHANNELS; channel++) {
        const double glow = halo[channel];
        double light = gap[channel] + 0.56 * glow;
        if (x % PITCH != 0 && y % PITCH != 0) {
            const double paint = dots[(y / PITCH) * DOTS + x / PITCH].color[channel];
            const double energy = fmax(0.0, fmin(255.0, 1.53 * paint - 0.53 * glow));
            light = dark[channel] + (255.0 - dark[channel]) * pow(energy / 255.0, 0.9) + 0.055 * glow;
        }
        const double value = shade * (light * (1.0 - reflection) + reflection * 235.0);
        pixel[channel] = (uint8_t)fmin(255.0, value + 0.5);
    }
    pixel[3] = UINT8_MAX;
}

bool display_paint_color_matrix(const uint8_t *source, size_t source_bytes, int side, uint8_t *pixels, size_t room) {
    if (source == NULL || pixels == NULL || side < 1 || side > UI_PICTURE_LONGEST ||
        source_bytes < (size_t)side * (size_t)side * UI_PIXEL_BYTES || room < DISPLAY_MATRIX_BYTES) {
        return false;
    }
    sample dots[DOTS * DOTS];
    for (int row = 0; row < DOTS; row++) {
        for (int column = 0; column < DOTS; column++) {
            dots[row * DOTS + column] = sample_dot(source, side, column, row);
        }
    }
    spread axis[DISPLAY_MATRIX_SIDE];
    for (int index = 0; index < DISPLAY_MATRIX_SIDE; index++) {
        axis[index] = spread_at(index);
    }
    for (int y = 0; y < DISPLAY_MATRIX_SIDE; y++) {
        const double reflection = 0.105 * pow(1.0 - (double)y / DISPLAY_MATRIX_SIDE, 2.8);
        for (int x = 0; x < DISPLAY_MATRIX_SIDE; x++) {
            paint_pixel(dots, axis, x, y, reflection, &pixels[(size_t)(y * DISPLAY_MATRIX_SIDE + x) * UI_PIXEL_BYTES]);
        }
    }
    return true;
}
