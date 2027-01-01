/**
 * @file faces.c
 * @brief Keeps the fonts with their letters, and lays a word in a font over the ink of a cover.
 */
#include "faces.h"
#include <limits.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

/** @brief Number of characters a cache grows by. */
#define CACHE_STEP 32
/** @brief The least width of an i as a share of that of an m in the font of a typewriter, whose worn letters differ a little. */
#define EVEN_WIDTH 0.8F
/** @brief The lowest word that is compared, in pixels. */
#define LEAST_HEIGHT 8
/** @brief The narrowest word that is compared, in pixels. */
#define LEAST_WIDTH 6
/** @brief The widest word that is compared, in pixels. */
#define MOST_WIDTH 3000
/** @brief How far letters may be moved together, as a share of the size of the font. */
#define TIGHTEST 0.12F
/** @brief How far they may be moved apart. */
#define WIDEST 0.7F
/** @brief How far a letter may lie beside its place, as a share of the size of the font. */
#define ACROSS 0.05F
/** @brief How far it may lie above or below, in pixels. */
#define DOWN 3
/** @brief What a pixel beside its place costs a letter. */
#define ACROSS_COST 40
/** @brief What a pixel above or below costs it. */
#define DOWN_COST 30
/** @brief How much of the way a letter was moved the next ones follow. */
#define DRIFT 0.7F
/** @brief How much higher a word becomes when some of its letters may stand higher or lower than usual. */
#define DANCING 1.14F
/** @brief How much further than half of that additional height a letter may be moved then, in pixels. */
#define DANCING_ROOM 2
/** @brief What it costs to believe that letters stand that way. */
#define DANCING_COST 0.02F
/** @brief How much it counts that a font has more or less ink. */
#define INK_WEIGHT 0.35F
/** @brief How much it counts that letters are closer than the font wants them. */
#define TIGHT_WEIGHT 2.2F
/** @brief How much it counts that they are further apart. */
#define WIDE_WEIGHT 0.5F

/** @brief Size of the letters of each grade in pixels. */
static const float sizes[TITLE_GRADES] = {[TITLE_COARSE] = 40.0F, [TITLE_FINE] = 80.0F};

/** @brief The word in the font as it is laid over the ink. */
typedef struct {
    const uint8_t *seen; /**< @brief The ink of the cover in the size of the font. */
    uint8_t *drawn;      /**< @brief The letters of the font. */
    int width;           /**< @brief Pixels in a row of both. */
    int height;          /**< @brief Number of rows. */
    int top;             /**< @brief Upper edge below the baseline. */
    int play;            /**< @brief How far a letter may lie above or below its place. */
} overlay;

title_fonts *title_fonts_open(void) { return calloc(1U, sizeof(title_fonts)); }

/**
 * @brief Releases the pictures of letters.
 * @param cache the letters
 */
static void close_cache(title_cache *cache) {
    for (int index = 0; index < cache->count; index++) {
        ui_glyph_close(&cache->glyphs[index]);
    }
    free(cache->characters);
    free(cache->glyphs);
    free(cache->present);
}

void title_fonts_close(title_fonts *fonts) {
    if (fonts == NULL) {
        return;
    }
    for (int number = 0; number <= TITLE_FONTS; number++) {
        for (int grade = 0; grade < TITLE_GRADES; grade++) {
            close_cache(&fonts->faces[number].caches[grade]);
        }
        ui_font_close(fonts->faces[number].font);
    }
    free(fonts);
}

/**
 * @brief Makes room for one more letter in a cache.
 * @param cache the cache
 * @return false when memory runs out
 */
static bool grow_cache(title_cache *cache) {
    if (cache->count < cache->room) {
        return true;
    }
    const size_t room = (size_t)cache->room + CACHE_STEP;
    title_cache larger = {calloc(room, sizeof *larger.characters), calloc(room, sizeof *larger.glyphs),
                          calloc(room, sizeof *larger.present), cache->count, (int)room};
    if (larger.characters == NULL || larger.glyphs == NULL || larger.present == NULL) {
        free(larger.characters);
        free(larger.glyphs);
        free(larger.present);
        return false;
    }
    if (cache->count > 0) {
        const size_t count = (size_t)cache->count;
        memcpy(larger.characters, cache->characters, count * sizeof *larger.characters);
        memcpy(larger.glyphs, cache->glyphs, count * sizeof *larger.glyphs);
        memcpy(larger.present, cache->present, count * sizeof *larger.present);
    }
    free(cache->characters);
    free(cache->glyphs);
    free(cache->present);
    *cache = larger;
    return true;
}

/**
 * @brief The picture of a letter, which is drawn once and kept.
 * @param face      the font
 * @param grade     its size
 * @param character the letter
 * @return its picture, or NULL when the font lacks it or memory runs out
 */
static const ui_glyph *letter_of(title_face *face, title_grade grade, uint32_t character) {
    title_cache *cache = &face->caches[grade];
    for (int index = 0; index < cache->count; index++) {
        if (cache->characters[index] == character) {
            return cache->present[index] ? &cache->glyphs[index] : NULL;
        }
    }
    if (!grow_cache(cache)) {
        return NULL;
    }
    const int index = cache->count++;
    cache->characters[index] = character;
    cache->present[index] = ui_font_glyph(face->font, (int)character, sizes[grade], &cache->glyphs[index]);
    return cache->present[index] ? &cache->glyphs[index] : NULL;
}

bool title_fonts_add(title_fonts *fonts, int number, const uint8_t *data, size_t size, title_kind kind, bool guide) {
    if (number < 1 || number > TITLE_FONTS || fonts->faces[number].font != NULL || data == NULL || size == 0U) {
        return false;
    }
    title_face *face = &fonts->faces[number];
    face->font = ui_font_open(data, size);
    if (face->font == NULL) {
        return false;
    }
    face->kind = kind;
    face->guide = guide;
    const ui_glyph *narrow = letter_of(face, TITLE_COARSE, 'i');
    const float advance = narrow != NULL ? narrow->advance : 0.0F;
    const ui_glyph *wide = letter_of(face, TITLE_COARSE, 'm');
    face->even = wide != NULL && advance >= EVEN_WIDTH * wide->advance;
    return true;
}

/**
 * @brief Shrinks or enlarges a row of values, each new one the mean of those it covers.
 * @param from   the first value
 * @param stride distance from one value to the next
 * @param count  number of values
 * @param into   receives the first new value
 * @param step   distance from one new value to the next
 * @param wanted number of new values
 */
static void resize_row(const float *from, int stride, int count, float *into, int step, int wanted) {
    for (int index = 0; index < wanted; index++) {
        const float start = (float)index * (float)count / (float)wanted;
        const float end = (float)(index + 1) * (float)count / (float)wanted;
        float sum = 0.0F;
        for (int at = (int)start; (float)at < end && at < count; at++) {
            sum += (fminf(end, (float)(at + 1)) - fmaxf(start, (float)at)) * from[(size_t)at * (size_t)stride];
        }
        into[(size_t)index * (size_t)step] = sum / (end - start);
    }
}

/**
 * @brief Brings the ink of a cover to the size of the font.
 * @param mask   the ink
 * @param width  the new width
 * @param height the new height
 * @return the ink in that size, which free() releases, or NULL when memory runs out
 */
static uint8_t *resize_ink(const title_mask *mask, int width, int height) {
    const size_t count = (size_t)mask->width * (size_t)mask->height;
    float *values = calloc(count, sizeof *values);
    float *rows = calloc((size_t)width * (size_t)mask->height, sizeof *rows);
    float *column = calloc((size_t)height, sizeof *column);
    uint8_t *resized = calloc((size_t)width * (size_t)height, 1U);
    if (values != NULL && rows != NULL && column != NULL && resized != NULL) {
        for (size_t index = 0U; index < count; index++) {
            values[index] = (float)mask->ink[index];
        }
        for (int y = 0; y < mask->height; y++) {
            resize_row(&values[(size_t)y * (size_t)mask->width], 1, mask->width, &rows[(size_t)y * (size_t)width], 1, width);
        }
        for (int x = 0; x < width; x++) {
            resize_row(&rows[x], width, mask->height, column, 1, height);
            for (int y = 0; y < height; y++) {
                resized[(size_t)y * (size_t)width + (size_t)x] = (uint8_t)(column[y] + 0.5F);
            }
        }
    } else {
        free(resized);
        resized = NULL;
    }
    free(values);
    free(rows);
    free(column);
    return resized;
}

title_scaled title_scaled_open(const title_mask *mask) { return (title_scaled){.mask = mask}; }

void title_scaled_close(title_scaled *scaled) {
    for (int height = 0; height <= TITLE_HIGHEST; height++) {
        free(scaled->sizes[height]);
        scaled->sizes[height] = NULL;
    }
}

/**
 * @brief How much a letter differs from the ink at a place.
 * @param lay   the overlay
 * @param glyph the letter
 * @param left  its left edge
 * @param top   its upper edge
 * @return the sum of the differences. What lies outside of the ink counts in full
 */
static long misfit(const overlay *lay, const ui_glyph *glyph, int left, int top) {
    long sum = 0;
    const int from = left < 0 ? -left : 0;
    const int to = left + glyph->width > lay->width ? lay->width - left : glyph->width;
    for (int y = 0; y < glyph->height; y++) {
        const uint8_t *own = &glyph->ink[(size_t)y * (size_t)glyph->width];
        const int row = top + y;
        int part = 0;
        if (row < 0 || row >= lay->height || from >= to) {
            for (int x = 0; x < glyph->width; x++) {
                part += (int)own[x];
            }
            sum += part;
            continue;
        }
        const uint8_t *seen = &lay->seen[(size_t)row * (size_t)lay->width];
        for (int x = 0; x < from; x++) {
            part += (int)own[x];
        }
        for (int x = from; x < to; x++) {
            const int difference = (int)own[x] - (int)seen[left + x];
            part += difference < 0 ? -difference : difference;
        }
        for (int x = to; x < glyph->width; x++) {
            part += (int)own[x];
        }
        sum += part;
    }
    return sum;
}

/**
 * @brief Finds the place near the expected one where a letter fits best.
 * @param lay   the overlay
 * @param glyph the letter
 * @param left  expected left edge. It receives the one that was found
 * @param reach how far it may lie to either side
 * @return its upper edge
 */
static int settle_letter(const overlay *lay, const ui_glyph *glyph, int *left, int reach) {
    const int top = glyph->top - lay->top;
    const int expected = *left;
    long least = LONG_MAX;
    for (int shift = -reach; shift <= reach; shift++) {
        const long cost = misfit(lay, glyph, expected + shift, top) + (long)ACROSS_COST * (shift < 0 ? -shift : shift);
        if (cost < least) {
            least = cost;
            *left = expected + shift;
        }
    }
    int best = top;
    least = LONG_MAX;
    for (int shift = -lay->play; shift <= lay->play; shift++) {
        const long cost = misfit(lay, glyph, *left, top + shift) + (long)DOWN_COST * (shift < 0 ? -shift : shift);
        if (cost < least) {
            least = cost;
            best = top + shift;
        }
    }
    return best;
}

/**
 * @brief Draws a letter over those already there.
 * @param lay   the overlay
 * @param glyph the letter
 * @param left  its left edge
 * @param top   its upper edge
 */
static void draw_letter(overlay *lay, const ui_glyph *glyph, int left, int top) {
    for (int y = 0; y < glyph->height; y++) {
        for (int x = 0; x < glyph->width; x++) {
            const int row = top + y;
            const int column = left + x;
            if (row >= 0 && row < lay->height && column >= 0 && column < lay->width) {
                uint8_t *pixel = &lay->drawn[(size_t)row * (size_t)lay->width + (size_t)column];
                const uint8_t ink = glyph->ink[(size_t)y * (size_t)glyph->width + (size_t)x];
                *pixel = ink > *pixel ? ink : *pixel;
            }
        }
    }
}

/**
 * @brief Compares the letters that were drawn with the ink of the cover.
 * @param lay     the overlay
 * @param spacing how much further apart the letters are than the font wants them, as a share of its size
 * @return the difference, or #TITLE_FAR where there is nothing
 */
static float rate(const overlay *lay, float spacing) {
    long apart = 0;
    long together = 0;
    long seen = 0;
    long drawn = 0;
    const long count = (long)lay->width * (long)lay->height;
    for (long index = 0; index < count; index++) {
        const int one = (int)lay->seen[index];
        const int other = (int)lay->drawn[index];
        apart += one > other ? one - other : other - one;
        together += one > other ? one : other;
        seen += one;
        drawn += other;
    }
    if (seen == 0 || drawn == 0) {
        return TITLE_FAR;
    }
    // Close to the logarithm of the ratio of both
    const float ink = 2.0F * fabsf((float)(seen - drawn)) / (float)(seen + drawn);
    return (float)apart / (float)together + INK_WEIGHT * ink + (spacing < 0.0F ? -TIGHT_WEIGHT * spacing : WIDE_WEIGHT * spacing);
}

/** @brief The letters of a word in a font with their measures. */
typedef struct {
    const ui_glyph *glyphs[TITLE_WORD]; /**< @brief Their pictures. */
    int length;                         /**< @brief Number of letters. */
    float size;                         /**< @brief Size of the font. */
    int top;                            /**< @brief Upper edge of the highest one below the baseline. */
    int bottom;                         /**< @brief Lower edge of the lowest one. */
    float left;                         /**< @brief Left edge of the first one with ink. */
    float right;                        /**< @brief Right edge of the last one with ink. */
} set_word;

/**
 * @brief Lays the letters over the ink one after the other.
 * @param word    the word
 * @param lay     the overlay
 * @param spacing additional distance of two letters
 * @param spans   receives the places of the letters, or NULL
 */
static void lay_letters(const set_word *word, overlay *lay, float spacing, title_span *spans) {
    const int reach = (int)(word->size * ACROSS) + 1;
    float x = -word->left;
    float drift = 0.0F;
    for (int index = 0; index < word->length; index++) {
        const ui_glyph *glyph = word->glyphs[index];
        title_span span = {0.0F, 0.0F, false};
        if (glyph->width > 0) {
            const int expected = (int)lroundf(x + (float)glyph->left + drift);
            int left = expected;
            const int top = settle_letter(lay, glyph, &left, reach);
            drift += (float)(left - expected) * DRIFT;
            draw_letter(lay, glyph, left, top);
            span = (title_span){(float)left / (float)lay->width, (float)(left + glyph->width) / (float)lay->width, true};
        }
        if (spans != NULL) {
            spans[index] = span;
        }
        x += glyph->advance + spacing;
    }
}

/**
 * @brief How much further apart the letters of a word are on a cover than the font wants them.
 * @param word  the word
 * @param width width of its ink in the size of the font
 * @return the additional distance of two letters in pixels
 */
static float spacing_of(const set_word *word, float width) {
    return word->length > 1 ? (width - (word->right - word->left)) / (float)(word->length - 1) : 0.0F;
}

/**
 * @brief Compares a word with ink.
 * @param word  the word
 * @param ink   the ink
 * @param grow  1 for letters that stand on one line, #DANCING for others
 * @param spans as in title_compare()
 * @return as in title_compare()
 */
static float compare_set(const set_word *word, title_scaled *ink, float grow, title_span *spans) {
    const title_mask *mask = ink->mask;
    const int height = (int)lroundf((float)(word->bottom - word->top) * grow);
    const int more = (height - (word->bottom - word->top)) / 2;
    if (height < LEAST_HEIGHT || height > TITLE_HIGHEST) {
        return TITLE_FAR;
    }
    const int width = (int)lroundf((float)mask->width * (float)height / (float)mask->height);
    if (width < LEAST_WIDTH || width > MOST_WIDTH) {
        return TITLE_FAR;
    }
    const float spacing = spacing_of(word, (float)width);
    if (spacing < -TIGHTEST * word->size || spacing > WIDEST * word->size) {
        return TITLE_FAR;
    }
    // The width follows from the height, so the height alone names the size
    if (ink->sizes[height] == NULL) {
        ink->sizes[height] = resize_ink(mask, width, height);
    }
    overlay lay = {ink->sizes[height], calloc((size_t)width * (size_t)height, 1U), width, height,
                   word->top - more,   more > 0 ? more + DANCING_ROOM : DOWN};
    float difference = TITLE_FAR;
    if (lay.seen != NULL && lay.drawn != NULL) {
        lay_letters(word, &lay, spacing, spans);
        difference = rate(&lay, spacing / word->size);
    }
    free(lay.drawn);
    return difference;
}

/**
 * @brief Collects the letters of a word.
 * @param face   the font
 * @param grade  their size
 * @param word   the characters
 * @param length their number
 * @param set    receives the letters
 * @return false when one is missing or none has ink
 */
static bool set_letters(title_face *face, title_grade grade, const uint32_t *word, int length, set_word *set) {
    if (length < 1 || length > TITLE_WORD) {
        return false;
    }
    // Growing the cache moves the pictures, so all letters are asked for before one of them is used
    for (int index = 0; index < length; index++) {
        if (letter_of(face, grade, word[index]) == NULL) {
            return false;
        }
    }
    *set = (set_word){.length = length, .size = sizes[grade], .top = TITLE_HIGHEST, .bottom = -TITLE_HIGHEST};
    float x = 0.0F;
    bool first = true;
    for (int index = 0; index < length; index++) {
        const ui_glyph *glyph = letter_of(face, grade, word[index]);
        set->glyphs[index] = glyph;
        if (glyph->width > 0) {
            set->left = first ? x + (float)glyph->left : set->left;
            set->right = x + (float)(glyph->left + glyph->width);
            set->top = glyph->top < set->top ? glyph->top : set->top;
            set->bottom = glyph->top + glyph->height > set->bottom ? glyph->top + glyph->height : set->bottom;
            first = false;
        }
        x += glyph->advance;
    }
    return !first;
}

float title_compare(title_face *face, title_grade grade, title_scaled *ink, const uint32_t *word, int length, title_span *spans) {
    set_word set;
    if (face->font == NULL || ink->mask->ink == NULL || !set_letters(face, grade, word, length, &set)) {
        return TITLE_FAR;
    }
    float difference = compare_set(&set, ink, 1.0F, spans);
    if (length > 2) {
        title_span other[TITLE_WORD];
        const float dancing = compare_set(&set, ink, DANCING, other) + DANCING_COST;
        if (dancing < difference) {
            difference = dancing;
            if (spans != NULL) {
                memcpy(spans, other, (size_t)length * sizeof *spans);
            }
        }
    }
    return fminf(difference, TITLE_FAR);
}

bool title_letter_middles(title_face *face, const title_mask *mask, const uint32_t *word, int length, float middles[TITLE_WORD]) {
    set_word set;
    if (face->font == NULL || mask->ink == NULL || !set_letters(face, TITLE_FINE, word, length, &set)) {
        return false;
    }
    const float spacing = spacing_of(&set, (float)mask->width * (float)(set.bottom - set.top) / (float)mask->height);
    float x = -set.left;
    for (int index = 0; index < length; index++) {
        const ui_glyph *glyph = set.glyphs[index];
        middles[index] = glyph->width > 0 ? x + (float)glyph->left + (float)glyph->width / 2.0F : -1.0F;
        x += glyph->advance + spacing;
    }
    return true;
}
