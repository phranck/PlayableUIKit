/**
 * @file mask.c
 * @brief Cuts words out of a cover, and trims and turns their ink.
 */
#include "mask.h"
#include <kit/exact.h>
#include <kit/number.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

/** @brief The fewest rows and columns with ink that can be a word. */
#define LEAST_EDGE 11
/** @brief Room at the sides of a word that was cut out, as a share of #TITLE_HIGH. */
#define SIDE_ROOM 0.10F
/** @brief The same above and below it. */
#define UPPER_ROOM 0.16F
/** @brief The shortest word on a cover in pixels. */
#define LEAST_LENGTH 6.0F
/** @brief The lowest word on a cover in pixels. */
#define LEAST_HEIGHT 5.0F
/** @brief The longest word that was cut out, in pixels. */
#define MOST_LENGTH 2600.0F
/** @brief Steps in which the strength of a channel is turned into light. */
#define LIGHT_STEPS 1024
/** @brief Values of a transformation: the three rows of its matrix, whose last value is 1. */
#define TRANSFORM_VALUES 8
/** @brief Room around a mask that is turned, in pixels beyond what its corners need. */
#define TURN_ROOM 4
/** @brief The least depth of a place in the plane of a word. Far outside of a slanted word the plane would tip over. */
#define LEAST_DEPTH 0.1F

bool title_mask_open(title_mask *mask, int width, int height) {
    *mask = (title_mask){NULL, 0, 0};
    uint8_t *ink = width > 0 && height > 0 ? calloc((size_t)width * (size_t)height, 1U) : NULL;
    if (ink == NULL) {
        return false;
    }
    *mask = (title_mask){ink, width, height};
    return true;
}

void title_mask_close(title_mask *mask) {
    free(mask->ink);
    *mask = (title_mask){NULL, 0, 0};
}

bool title_mask_trim(const title_mask *mask, title_box *box, title_mask *part) {
    title_box tight = {box->right, box->bottom, box->left, box->top};
    int rows = 0;
    for (int y = box->top; y < box->bottom; y++) {
        const uint8_t *row = &mask->ink[(size_t)y * (size_t)mask->width];
        bool found = false;
        for (int x = box->left; x < box->right; x++) {
            if (row[x] >= TITLE_INK) {
                found = true;
                tight.left = x < tight.left ? x : tight.left;
                tight.right = x + 1 > tight.right ? x + 1 : tight.right;
            }
        }
        if (found) {
            rows++;
            tight.top = y < tight.top ? y : tight.top;
            tight.bottom = y + 1;
        }
    }
    *part = (title_mask){NULL, 0, 0};
    if (rows < LEAST_EDGE || tight.right - tight.left < LEAST_EDGE ||
        !title_mask_open(part, tight.right - tight.left, tight.bottom - tight.top)) {
        return false;
    }
    for (int y = 0; y < part->height; y++) {
        memcpy(&part->ink[(size_t)y * (size_t)part->width],
               &mask->ink[(size_t)(y + tight.top) * (size_t)mask->width + (size_t)tight.left], (size_t)part->width);
    }
    *box = tight;
    return true;
}

/**
 * @brief Reads a mask between its pixels.
 * @param mask the mask
 * @param x    distance from the left edge, from the middle of the first pixel
 * @param y    the same from the upper edge
 * @return the ink there, 0 outside of the mask
 */
static float ink_at(const title_mask *mask, float x, float y) {
    const int left = (int)floorf(x);
    const int top = (int)floorf(y);
    float sum = 0.0F;
    for (int corner = 0; corner < 4; corner++) {
        const int column = left + corner % 2;
        const int row = top + corner / 2;
        if (column >= 0 && column < mask->width && row >= 0 && row < mask->height) {
            const float across = corner % 2 == 0 ? 1.0F - (x - (float)left) : x - (float)left;
            const float down = corner / 2 == 0 ? 1.0F - (y - (float)top) : y - (float)top;
            sum += across * down * (float)mask->ink[(size_t)row * (size_t)mask->width + (size_t)column];
        }
    }
    return sum;
}

bool title_mask_turn(const title_mask *mask, float degrees, title_mask *turned) {
    const double angle = ui_exact_radians(degrees);
    const float sine = (float)ui_exact_sine(angle);
    const float cosine = (float)ui_exact_cosine(angle);
    const int room = (int)((float)mask->width * fabsf(sine) / 2.0F) + TURN_ROOM;
    title_mask whole = {NULL, 0, 0};
    if (!title_mask_open(&whole, mask->width + 2 * room, mask->height + 2 * room)) {
        *turned = whole;
        return false;
    }
    for (int y = 0; y < whole.height; y++) {
        for (int x = 0; x < whole.width; x++) {
            const float across = (float)x - (float)whole.width / 2.0F;
            const float down = (float)y - (float)whole.height / 2.0F;
            whole.ink[(size_t)y * (size_t)whole.width + (size_t)x] =
                (uint8_t)(ink_at(mask, cosine * across - sine * down + (float)mask->width / 2.0F,
                                 sine * across + cosine * down + (float)mask->height / 2.0F) +
                          0.5F);
        }
    }
    title_box box = {0, 0, whole.width, whole.height};
    const bool ok = title_mask_trim(&whole, &box, turned);
    title_mask_close(&whole);
    return ok;
}

/**
 * @brief Distance of two corners of a word.
 * @param picture the cover
 * @param corners the corners of the word
 * @param first   place of a corner in the list
 * @param second  place of another one
 * @return the distance in pixels
 */
static float corner_distance(const title_picture *picture, const float corners[TITLE_CORNERS], int first, int second) {
    const float x = (corners[first] - corners[second]) * (float)picture->width;
    const float y = (corners[first + 1] - corners[second + 1]) * (float)picture->height;
    return sqrtf(x * x + y * y);
}

float title_word_height(const title_picture *picture, const float corners[TITLE_CORNERS]) {
    return (corner_distance(picture, corners, 0, 6) + corner_distance(picture, corners, 2, 4)) / 2.0F;
}

/**
 * @brief Finds the transformation that brings a unit square onto a quadrangle.
 * @param corners   x and y of the corners that belong to (0, 0), (1, 0), (1, 1) and (0, 1)
 * @param transform receives its values
 * @return false for a quadrangle without an area
 */
static bool find_transform(const float corners[TITLE_CORNERS], float transform[TRANSFORM_VALUES]) {
    const float dx1 = corners[2] - corners[4];
    const float dy1 = corners[3] - corners[5];
    const float dx2 = corners[6] - corners[4];
    const float dy2 = corners[7] - corners[5];
    const float sum_x = corners[0] - corners[2] + corners[4] - corners[6];
    const float sum_y = corners[1] - corners[3] + corners[5] - corners[7];
    const float area = dx1 * dy2 - dx2 * dy1;
    if (!(fabsf(area) > 1.0F)) {
        return false;
    }
    const float across = (sum_x * dy2 - dx2 * sum_y) / area;
    const float down = (dx1 * sum_y - sum_x * dy1) / area;
    transform[0] = corners[2] - corners[0] + across * corners[2];
    transform[1] = corners[6] - corners[0] + down * corners[6];
    transform[2] = corners[0];
    transform[3] = corners[3] - corners[1] + across * corners[3];
    transform[4] = corners[7] - corners[1] + down * corners[7];
    transform[5] = corners[1];
    transform[6] = across;
    transform[7] = down;
    return true;
}

/**
 * @brief Weights of the four pixels around a place for a smooth curve through them, after Catmull and Rom.
 * @param place   the place behind the second pixel, 0 to 1
 * @param weights receives the weights, which add up to 1
 */
static void curve_weights(float place, float weights[4]) {
    const float square = place * place;
    const float cube = square * place;
    weights[0] = (-cube + 2.0F * square - place) / 2.0F;
    weights[1] = (3.0F * cube - 5.0F * square + 2.0F) / 2.0F;
    weights[2] = (-3.0F * cube + 4.0F * square + place) / 2.0F;
    weights[3] = (cube - square) / 2.0F;
}

/**
 * @brief Reads a cover between its pixels. Its edges go on outside of it.
 * @param picture the cover
 * @param x       distance from the left edge in pixels
 * @param y       distance from the upper edge in pixels
 * @param channels receives red, green and blue, 0 to 255
 */
static void color_at(const title_picture *picture, float x, float y, float channels[3]) {
    const float left = floorf(x - 0.5F);
    const float top = floorf(y - 0.5F);
    float across[4];
    float down[4];
    curve_weights(x - 0.5F - left, across);
    curve_weights(y - 0.5F - top, down);
    memset(channels, 0, 3U * sizeof channels[0]);
    for (int row = 0; row < 4; row++) {
        const int from = (int)ui_number_within(top + (float)row - 1.0F, (float)(picture->height - 1));
        for (int column = 0; column < 4; column++) {
            const int at = (int)ui_number_within(left + (float)column - 1.0F, (float)(picture->width - 1));
            const uint8_t *pixel = &picture->pixels[((size_t)from * (size_t)picture->width + (size_t)at) * TITLE_PIXEL_BYTES];
            const float weight = down[row] * across[column];
            for (int channel = 0; channel < 3; channel++) {
                channels[channel] += weight * (float)pixel[channel];
            }
        }
    }
}

/**
 * @brief Fills the colors of a word that was cut out.
 * @param crop      the word with its size
 * @param picture   the cover
 * @param transform from the place of the word to the pixels of the cover
 * @param samples   how many places are read per pixel in each direction, more than 1 for lettering that becomes smaller
 */
static void fill_crop(title_crop *crop, const title_picture *picture, const float transform[TRANSFORM_VALUES], int samples) {
    double light[LIGHT_STEPS + 1];
    for (int step = 0; step <= LIGHT_STEPS; step++) {
        light[step] = ui_color_channel_light((float)step / (float)LIGHT_STEPS);
    }
    const float width = (float)(crop->word.right - crop->word.left);
    const float height = (float)(crop->word.bottom - crop->word.top);
    for (int index = 0; index < crop->width * crop->height; index++) {
        float sums[3] = {0.0F};
        const int column = index % crop->width - crop->word.left;
        const int row = index / crop->width - crop->word.top;
        for (int sample = 0; sample < samples * samples; sample++) {
            const int across = sample % samples;
            const int down = sample / samples;
            const float x = ((float)column + ((float)across + 0.5F) / (float)samples) / width;
            const float y = ((float)row + ((float)down + 0.5F) / (float)samples) / height;
            const float depth = fmaxf(LEAST_DEPTH, transform[6] * x + transform[7] * y + 1.0F);
            float channels[3];
            color_at(picture, (transform[0] * x + transform[1] * y + transform[2]) / depth,
                     (transform[3] * x + transform[4] * y + transform[5]) / depth, channels);
            for (int channel = 0; channel < 3; channel++) {
                sums[channel] += channels[channel];
            }
        }
        double shares[3];
        for (int channel = 0; channel < 3; channel++) {
            const float strength = sums[channel] / (float)(samples * samples * UINT8_MAX);
            shares[channel] = light[(int)(ui_number_share(strength) * (float)LIGHT_STEPS + 0.5F)];
        }
        crop->colors[index] = ui_lab_of_light(shares[0], shares[1], shares[2]);
    }
}

bool title_crop_open(title_crop *crop, const title_picture *picture, const float corners[TITLE_CORNERS]) {
    memset(crop, 0, sizeof *crop);
    const float length = (corner_distance(picture, corners, 0, 2) + corner_distance(picture, corners, 4, 6)) / 2.0F;
    const float height = title_word_height(picture, corners);
    if (!(length >= LEAST_LENGTH && height >= LEAST_HEIGHT && length * (float)TITLE_HIGH <= MOST_LENGTH * height)) {
        return false;
    }
    float places[TITLE_CORNERS];
    for (int index = 0; index < TITLE_CORNERS; index++) {
        places[index] = corners[index] * (float)(index % 2 == 0 ? picture->width : picture->height);
    }
    float transform[TRANSFORM_VALUES];
    if (!find_transform(places, transform)) {
        return false;
    }
    const int left = (int)((float)TITLE_HIGH * SIDE_ROOM);
    const int top = (int)((float)TITLE_HIGH * UPPER_ROOM);
    const int width = (int)roundf(length * (float)TITLE_HIGH / height);
    crop->word = (title_box){left, top, left + width, top + TITLE_HIGH};
    crop->width = width + 2 * left;
    crop->height = TITLE_HIGH + 2 * top;
    crop->colors = calloc((size_t)crop->width * (size_t)crop->height, sizeof *crop->colors);
    if (crop->colors == NULL) {
        return false;
    }
    fill_crop(crop, picture, transform, (int)fmaxf(1.0F, ceilf(height / (float)TITLE_HIGH)));
    return true;
}

void title_crop_close(title_crop *crop) {
    free(crop->colors);
    memset(crop, 0, sizeof *crop);
}
