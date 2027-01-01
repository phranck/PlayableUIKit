/**
 * @file ink.c
 * @brief Gathers the colors of a word and takes one or two of them for ink, in every way that could be lettering.
 */
#include "ink.h"
#include <float.h>
#include <kit/number.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

/** @brief About how many pixels the colors are gathered from. */
#define SAMPLES 2500
/** @brief The most rounds in which the colors find their middle. */
#define ROUNDS 25
/** @brief How little the middle of every color moves in a round that ends the search. */
#define SETTLED 1e-3F
/** @brief How different ink and ground are at least. */
#define LEAST_DIFFERENCE 0.05F
/** @brief The least part of a word that is ink. */
#define LEAST_INK 0.03F
/** @brief The greatest part of a word that is ink. */
#define MOST_INK 0.75F
/** @brief The lowest ink as a share of the place of the word. */
#define LEAST_HIGH 0.45F
/** @brief How different two masks are on average, 0 to 255, from where on they count as two. */
#define SAME_MASK 6
/** @brief The most ink a pixel has. */
#define FULL_INK 255.0F
/** @brief Share of an edge pixel, 0 to 255, below which it is ground. */
#define EDGE_FROM 25.0F
/** @brief Range above that in which it becomes ink. */
#define EDGE_RANGE 205.0F
/** @brief The smallest piece of ink that is no speck, as a share of the squared height. */
#define LEAST_PIECE 0.0024F
/** @brief The lowest piece of ink that is no speck, as a share of the height. */
#define LOWEST_PIECE 0.04F
/** @brief How far the middle of a piece may lie beside the place of the word, as a share of the height. */
#define BESIDE 0.04F
/** @brief How far it may lie above or below. */
#define ABOVE 0.12F
/** @brief How near to the edge of the place the middle of a piece is that comes in from outside. */
#define FROM_OUTSIDE 0.10F
/** @brief How many pixels around a piece belong to its soft edge. */
#define SOFT_EDGE 2

/** @brief What a piece of connected ink looks like. */
typedef struct {
    title_box box; /**< @brief The box around it. */
    int area;      /**< @brief Number of its pixels. */
    double sum_x;  /**< @brief Sum of the columns of its pixels. */
    double sum_y;  /**< @brief Sum of the rows of its pixels. */
} ink_piece;

/** @brief Memory for the work on one word. All lists have a value for each pixel. */
typedef struct {
    float *distances; /**< @brief Distance of every pixel to every color, one color after the other. */
    uint8_t *raw;     /**< @brief Ink before it is tidied. */
    bool *visited;    /**< @brief Whether a pixel belongs to a piece that was already followed. */
    int *stack;       /**< @brief The pixels of the present piece. The neighbors of the last ones are still to be visited. */
    int from;         /**< @brief The first pixel that can be ink. */
    int behind;       /**< @brief The one behind the last. */
} workspace;

/**
 * @brief Compares two numbers for sorting.
 * @param first  pointer to a number
 * @param second pointer to another one
 * @return below, equal to or above 0
 */
static int by_value(const void *first, const void *second) {
    const float one = *(const float *)first;
    const float other = *(const float *)second;
    return (one > other) - (one < other);
}

/**
 * @brief The middle color of many, channel by channel.
 * @param samples the colors
 * @param count   their number
 * @return their median, or the first of them when memory runs out
 */
static ui_lab middle_color(const ui_lab *samples, int count) {
    float *values = calloc((size_t)count, sizeof *values);
    if (values == NULL) {
        return samples[0];
    }
    float middle[3];
    for (int channel = 0; channel < 3; channel++) {
        for (int index = 0; index < count; index++) {
            const float channels[3] = {samples[index].lightness, samples[index].a, samples[index].b};
            values[index] = channels[channel];
        }
        qsort(values, (size_t)count, sizeof *values, by_value);
        middle[channel] = values[count / 2];
    }
    free(values);
    return (ui_lab){middle[0], middle[1], middle[2]};
}

/**
 * @brief Number of the color next to another one.
 * @param color  the color
 * @param colors the list
 * @param count  length of the list
 * @param far    receives the distance to it
 * @return its number
 */
static int nearest(ui_lab color, const ui_lab *colors, int count, float *far) {
    int best = 0;
    *far = FLT_MAX;
    for (int index = 0; index < count; index++) {
        const float distance = ui_lab_distance(color, colors[index]);
        if (distance < *far) {
            *far = distance;
            best = index;
        }
    }
    return best;
}

/**
 * @brief Moves every color into the middle of the samples next to it.
 * @param samples the samples
 * @param count   their number
 * @param colors  the colors
 * @param wanted  number of colors
 * @return the greatest distance a color was moved
 */
static float settle(const ui_lab *samples, int count, ui_lab *colors, int wanted) {
    ui_lab_sum sums[TITLE_COLORS] = {{0.0, 0.0, 0.0, 0}};
    for (int index = 0; index < count; index++) {
        float far = 0.0F;
        ui_lab_sum_add(&sums[nearest(samples[index], colors, wanted, &far)], samples[index]);
    }
    float moved = 0.0F;
    for (int index = 0; index < wanted; index++) {
        if (sums[index].count > 0) {
            const ui_lab mean = ui_lab_sum_mean(&sums[index]);
            moved = fmaxf(moved, ui_lab_distance(mean, colors[index]));
            colors[index] = mean;
        }
    }
    return moved;
}

/**
 * @brief Gathers the main colors of a word.
 * @param samples the colors of some of its pixels
 * @param count   their number
 * @param colors  receives the main colors
 * @param wanted  how many
 */
static void gather(const ui_lab *samples, int count, ui_lab *colors, int wanted) {
    colors[0] = middle_color(samples, count);
    for (int index = 1; index < wanted; index++) {
        float farthest = -1.0F;
        for (int sample = 0; sample < count; sample++) {
            float far = 0.0F;
            (void)nearest(samples[sample], colors, index, &far);
            if (far > farthest) {
                farthest = far;
                colors[index] = samples[sample];
            }
        }
    }
    for (int round = 0; round < ROUNDS && settle(samples, count, colors, wanted) >= SETTLED; round++) {
    }
}

/**
 * @brief Puts the ink around a pixel that nobody visited on the stack.
 * @param work   the workspace
 * @param width  pixels in a row
 * @param height number of rows
 * @param pixel  the pixel
 * @param found  number of pixels on the stack
 * @return their number afterwards
 */
static int visit_around(workspace *work, int width, int height, int pixel, int found) {
    const int x = pixel % width;
    const int y = pixel / width;
    for (int row = y > 0 ? y - 1 : 0; row <= y + 1 && row < height; row++) {
        for (int column = x > 0 ? x - 1 : 0; column <= x + 1 && column < width; column++) {
            const int neighbor = row * width + column;
            if (!work->visited[neighbor] && work->raw[neighbor] >= TITLE_INK) {
                work->visited[neighbor] = true;
                work->stack[found++] = neighbor;
            }
        }
    }
    return found;
}

/**
 * @brief Follows connected ink from one of its pixels and marks it as visited.
 * @param work   the workspace. Its stack holds the pixels of the piece afterwards
 * @param width  pixels in a row
 * @param height number of rows
 * @param start  the first pixel
 * @return the piece
 */
static ink_piece follow(workspace *work, int width, int height, int start) {
    ink_piece piece = {.box = {width, height, 0, 0}};
    int found = 0;
    work->stack[found++] = start;
    work->visited[start] = true;
    for (int next = 0; next < found; next++) {
        const int x = work->stack[next] % width;
        const int y = work->stack[next] / width;
        piece.area++;
        piece.sum_x += (double)x;
        piece.sum_y += (double)y;
        piece.box =
            (title_box){x < piece.box.left ? x : piece.box.left, y < piece.box.top ? y : piece.box.top,
                        x + 1 > piece.box.right ? x + 1 : piece.box.right, y + 1 > piece.box.bottom ? y + 1 : piece.box.bottom};
        found = visit_around(work, width, height, work->stack[next], found);
    }
    return piece;
}

/**
 * @brief Whether a piece of ink belongs to a word.
 * @param piece the piece
 * @param crop  the word
 * @return false for specks, for pieces beside its place, and for those that reach into it from outside
 */
static bool belongs(const ink_piece *piece, const title_crop *crop) {
    const float high = (float)crop->height;
    const float x = (float)(piece->sum_x / (double)piece->area);
    const float y = (float)(piece->sum_y / (double)piece->area);
    const float tall = (float)(piece->box.bottom - piece->box.top);
    if ((float)piece->area < LEAST_PIECE * high * high || tall < LOWEST_PIECE * high) {
        return false;
    }
    const title_box *word = &crop->word;
    if (x < (float)word->left - BESIDE * high || x > (float)word->right + BESIDE * high || y < (float)word->top - ABOVE * high ||
        y > (float)word->bottom + ABOVE * high) {
        return false;
    }
    return piece->box.bottom - piece->box.top < crop->height - 1 &&
           !(piece->box.top == 0 && y < (float)word->top + FROM_OUTSIDE * high) &&
           !(piece->box.bottom == crop->height && y > (float)word->bottom - FROM_OUTSIDE * high);
}

/**
 * @brief Removes from the raw ink what does not belong to a word, and trims the rest.
 * @param work the workspace with the raw ink
 * @param crop the word
 * @param way  receives mask and place
 * @return false when too little is left
 */
static bool tidy(workspace *work, const title_crop *crop, title_ink *way) {
    const int count = crop->width * crop->height;
    memset(work->visited, 0, (size_t)count * sizeof *work->visited);
    title_mask clean = {NULL, 0, 0};
    if (!title_mask_open(&clean, crop->width, crop->height)) {
        return false;
    }
    for (int start = 0; start < count; start++) {
        if (work->visited[start] || work->raw[start] < TITLE_INK) {
            continue;
        }
        const ink_piece piece = follow(work, crop->width, crop->height, start);
        const int kept = belongs(&piece, crop) ? piece.area : 0;
        for (int index = 0; index < kept; index++) {
            const int x = work->stack[index] % crop->width;
            const int y = work->stack[index] / crop->width;
            for (int row = y - SOFT_EDGE; row <= y + SOFT_EDGE; row++) {
                for (int column = x - SOFT_EDGE; column <= x + SOFT_EDGE; column++) {
                    if (row >= 0 && row < crop->height && column >= 0 && column < crop->width) {
                        clean.ink[row * crop->width + column] = work->raw[row * crop->width + column];
                    }
                }
            }
        }
    }
    way->place = (title_box){0, 0, crop->width, crop->height};
    const bool ok = title_mask_trim(&clean, &way->place, &way->mask);
    title_mask_close(&clean);
    return ok;
}

/**
 * @brief Whether two masks show nearly the same.
 * @param first  a mask
 * @param second another one
 * @return true for the same size and nearly the same ink
 */
static bool is_same(const title_mask *first, const title_mask *second) {
    if (first->width != second->width || first->height != second->height) {
        return false;
    }
    long apart = 0;
    const int count = first->width * first->height;
    for (int index = 0; index < count; index++) {
        const int difference = (int)first->ink[index] - (int)second->ink[index];
        apart += difference < 0 ? -difference : difference;
    }
    return apart < (long)SAME_MASK * (long)count;
}

/**
 * @brief Turns the distances to the colors into ink.
 * @param work   the workspace with the distances. It receives the raw ink
 * @param count  number of pixels
 * @param colors number of colors
 * @param inks   a bit for each color that is ink
 * @return the part of the pixels that is ink
 */
static float draw_ink(workspace *work, int count, int colors, uint32_t inks) {
    int covered = 0;
    memset(work->raw, 0, (size_t)count);
    for (int index = work->from; index < work->behind; index++) {
        float to_ink = FLT_MAX;
        float to_ground = FLT_MAX;
        for (int color = 0; color < colors; color++) {
            const float distance = work->distances[(size_t)color * (size_t)count + (size_t)index];
            if ((inks >> (uint32_t)color & 1U) != 0U) {
                to_ink = fminf(to_ink, distance);
            } else {
                to_ground = fminf(to_ground, distance);
            }
        }
        const float share = FULL_INK * to_ground / (to_ground + to_ink + FLT_EPSILON);
        work->raw[index] = (uint8_t)ui_number_within((share - EDGE_FROM) * FULL_INK / EDGE_RANGE, FULL_INK);
        covered += work->raw[index] > UINT8_MAX / 2 ? 1 : 0;
    }
    return (float)covered / (float)count;
}

/**
 * @brief Takes some of the colors of a word for ink.
 * @param work   the workspace with the distances to all colors
 * @param crop   the word
 * @param colors the colors
 * @param number number of colors
 * @param inks   a bit for each color that is ink
 * @param way    receives the result
 * @return false when that cannot be lettering
 */
static bool try_inks(workspace *work, const title_crop *crop, const ui_lab *colors, int number, uint32_t inks, title_ink *way) {
    memset(way, 0, sizeof *way);
    float least = FLT_MAX;
    for (int color = 0; color < number; color++) {
        if ((inks >> (uint32_t)color & 1U) == 0U) {
            continue;
        }
        way->inks[way->ink_count++] = colors[color];
        for (int other = 0; other < number; other++) {
            if ((inks >> (uint32_t)other & 1U) == 0U) {
                least = fminf(least, ui_lab_distance(colors[color], colors[other]));
            }
        }
    }
    if (least < LEAST_DIFFERENCE) {
        return false;
    }
    const float share = draw_ink(work, crop->width * crop->height, number, inks);
    if (share <= LEAST_INK || share >= MOST_INK || !tidy(work, crop, way)) {
        return false;
    }
    if ((float)way->mask.height < LEAST_HIGH * (float)(crop->word.bottom - crop->word.top)) {
        title_mask_close(&way->mask);
        return false;
    }
    return true;
}

/**
 * @brief Number of colors that are ink.
 * @param inks a bit for each of them
 * @return the number of bits
 */
static int count_inks(uint32_t inks) {
    int count = 0;
    for (uint32_t rest = inks; rest != 0U; rest >>= 1U) {
        count += (int)(rest & 1U);
    }
    return count;
}

/**
 * @brief Finds the ways to part a word with a number of colors.
 * @param work   the workspace
 * @param crop   the word
 * @param colors the colors
 * @param number number of colors
 * @param ways   the ways so far, which receive the new ones
 * @param found  number of ways so far
 * @return number of ways
 */
static int part_with(workspace *work, const title_crop *crop, const ui_lab *colors, int number, title_ink *ways, int found) {
    const int count = crop->width * crop->height;
    for (int color = 0; color < number; color++) {
        float *distances = &work->distances[(size_t)color * (size_t)count];
        for (int index = 0; index < count; index++) {
            distances[index] = ui_lab_distance(crop->colors[index], colors[color]);
        }
    }
    for (uint32_t inks = 1U; inks < (1U << (uint32_t)number) - 1U && found < TITLE_WAYS; inks++) {
        title_ink way;
        if (count_inks(inks) > TITLE_INKS || !try_inks(work, crop, colors, number, inks, &way)) {
            continue;
        }
        bool known = false;
        for (int index = 0; index < found && !known; index++) {
            known = is_same(&ways[index].mask, &way.mask);
        }
        if (known) {
            title_mask_close(&way.mask);
        } else {
            ways[found++] = way;
        }
    }
    return found;
}

int title_ink_ways(const title_crop *crop, bool within, title_ink ways[TITLE_WAYS]) {
    const int count = crop->width * crop->height;
    const int step = count / SAMPLES > 1 ? count / SAMPLES : 1;
    const int sample_count = (count + step - 1) / step;
    ui_lab *samples = calloc((size_t)sample_count, sizeof *samples);
    workspace work = {calloc((size_t)count * TITLE_COLORS, sizeof *work.distances),
                      calloc((size_t)count, 1U),
                      calloc((size_t)count, sizeof *work.visited),
                      calloc((size_t)count, sizeof *work.stack),
                      0,
                      count};
    if (within) {
        work.from = (crop->word.top > 0 ? crop->word.top : 0) * crop->width;
        work.behind = (crop->word.bottom < crop->height ? crop->word.bottom : crop->height) * crop->width;
    }
    int found = 0;
    if (samples != NULL && work.distances != NULL && work.raw != NULL && work.visited != NULL && work.stack != NULL) {
        for (int index = 0; index < sample_count; index++) {
            samples[index] = crop->colors[(size_t)index * (size_t)step];
        }
        for (int number = 2; number <= TITLE_COLORS; number++) {
            ui_lab colors[TITLE_COLORS] = {{0.0F, 0.0F, 0.0F}};
            gather(samples, sample_count, colors, number);
            found = part_with(&work, crop, colors, number, ways, found);
        }
    }
    free(samples);
    free(work.distances);
    free(work.raw);
    free(work.visited);
    free(work.stack);
    return found;
}
