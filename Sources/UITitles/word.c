/**
 * @file word.c
 * @brief Finds the ink of a word, frees it from what does not belong to it, and compares it with the fonts.
 */
#include "word.h"
#include <kit/number.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

/** @brief The mean of this many of the closest guides tells how much ink looks like letters. */
#define CLOSEST 3
/** @brief How many ways to part the ink are tried with trimming and turning. */
#define CANDIDATES 3
/** @brief How often these are trimmed and turned. */
#define ROUNDS 2
/** @brief Ink this close to letters needs no further work. */
#define CLEAR_ENOUGH 0.2F
/** @brief Ink this far from letters may be joined to a picture, so it is looked for again without what lies around the word. */
#define UNCLEAR 0.5F
/** @brief How much closer to letters it has to be then, because script is far from most fonts as well. */
#define WITHIN_COST 0.1F
/** @brief How much a round has to gain for another one to follow. */
#define ROUND_GAIN 0.01F
/** @brief The most separate signs that are cut off at the left end. */
#define MOST_LEFT 2
/** @brief The same at the right end. */
#define MOST_RIGHT 3
/** @brief The least part of the width that stays. */
#define LEAST_WIDTH 0.45F
/** @brief What it costs to cut off a sign. */
#define CUT_COST 0.025F
/** @brief How much cutting has to gain. */
#define CUT_GAIN 0.02F
/** @brief What a degree costs. */
#define TURN_COST 0.002F
/** @brief How much turning has to gain. */
#define TURN_GAIN 0.01F
/** @brief How much closer to a font trimmed or turned ink has to be than untouched ink. */
#define CHANGE_COST 0.03F
/** @brief What it costs to write a word with capitals in odd places, because readers mix up the case of letters like o. */
#define READ_COST 0.02F
/** @brief What it costs to write it otherwise than the reader saw it, when that was one of the usual ways. */
#define UNREAD_COST 0.03F
/** @brief A shorter word than this many letters costs more, as many times as it goes into this, because its shape tells less. */
#define UNREAD_LETTERS 6.0F
/** @brief One of this many pixels of a letter tells its color, and it is those most like the ink. */
#define COLOR_SHARE 4
/** @brief The fewest letters whose distances can differ. */
#define LEAST_ROW 3.0
/** @brief A word that is less uneven than this in a usual font tells nothing about a typewriter. */
#define LEAST_UNEVEN 0.06F

/**
 * @brief Adds a way to write a word unless it is already there.
 * @param spellings the ways
 * @param word      the new one
 */
static void add_spelling(title_spellings *spellings, const uint32_t word[TITLE_WORD]) {
    const size_t bytes = (size_t)spellings->length * sizeof word[0];
    for (int index = 0; index < spellings->count; index++) {
        if (memcmp(spellings->words[index], word, bytes) == 0) {
            return;
        }
    }
    memcpy(spellings->words[spellings->count++], word, bytes);
}

/**
 * @brief Collects the ways a word may be written.
 * @param spellings receives them
 * @param text      the title
 * @param sight     where the word was read
 */
static void collect_spellings(title_spellings *spellings, const title_text *text, const title_sight *sight) {
    memset(spellings, 0, sizeof *spellings);
    spellings->length = sight->behind - sight->from;
    uint32_t capitalized[TITLE_WORD] = {0U};
    uint32_t read[TITLE_WORD] = {0U};
    for (int index = 0; index < spellings->length; index++) {
        const int place = sight->from + index;
        capitalized[index] = index == 0 ? text->upper[place] : text->lower[place];
        read[index] = sight->read[index] == text->upper[place] || sight->read[index] == text->lower[place] ? sight->read[index]
                                                                                                           : text->written[place];
    }
    add_spelling(spellings, &text->written[sight->from]);
    add_spelling(spellings, &text->upper[sight->from]);
    add_spelling(spellings, &text->lower[sight->from]);
    add_spelling(spellings, capitalized);
    if (sight->has_read) {
        const int usual = spellings->count;
        add_spelling(spellings, read);
        if (spellings->count > usual) {
            spellings->costs[usual] = READ_COST;
        } else {
            const float cost = UNREAD_COST * fmaxf(1.0F, UNREAD_LETTERS / (float)spellings->length);
            for (int index = 0; index < usual; index++) {
                const size_t bytes = (size_t)spellings->length * sizeof read[0];
                spellings->costs[index] = memcmp(spellings->words[index], read, bytes) == 0 ? 0.0F : cost;
            }
        }
    }
}

/**
 * @brief Tells how far ink is from lettering.
 * @param mask      the ink
 * @param spellings what it could say
 * @param fonts     the fonts, of which the guides are asked
 * @return the mean difference to the closest ones
 */
static float unclear(const title_mask *mask, const title_spellings *spellings, title_fonts *fonts) {
    float least[CLOSEST];
    for (int index = 0; index < CLOSEST; index++) {
        least[index] = TITLE_FAR;
    }
    title_scaled scaled = title_scaled_open(mask);
    for (int number = 1; number <= TITLE_FONTS; number++) {
        title_face *face = &fonts->faces[number];
        for (int spelling = 0; face->font != NULL && face->guide && spelling < spellings->count; spelling++) {
            float value = title_compare(face, TITLE_COARSE, &scaled, spellings->words[spelling], spellings->length, NULL);
            for (int index = 0; index < CLOSEST; index++) {
                if (value < least[index]) {
                    const float former = least[index];
                    least[index] = value;
                    value = former;
                }
            }
        }
    }
    title_scaled_close(&scaled);
    float sum = 0.0F;
    for (int index = 0; index < CLOSEST; index++) {
        sum += least[index];
    }
    return sum / (float)CLOSEST;
}

/**
 * @brief Finds the pieces of ink that stand beside each other without touching the same column.
 * @param mask  the ink
 * @param edges receives the first column of each piece and the column behind it, one pair after the other
 * @return the number of pieces
 */
static int find_pieces(const title_mask *mask, int *edges) {
    int count = 0;
    bool inside = false;
    for (int x = 0; x <= mask->width; x++) {
        bool found = false;
        for (int y = 0; x < mask->width && y < mask->height && !found; y++) {
            found = mask->ink[(size_t)y * (size_t)mask->width + (size_t)x] >= TITLE_INK;
        }
        if (found != inside) {
            edges[count++] = x;
            inside = found;
        }
    }
    return count / 2;
}

/** @brief Ink with its place and how far it is from lettering. */
typedef struct {
    title_ink ink; /**< @brief The ink. */
    float unclear; /**< @brief As in unclear(). */
} candidate;

/**
 * @brief Puts better ink in the place of the present one.
 * @param known the present ink
 * @param mask  the better one, which now belongs to `known`
 * @param place where it lies in the word that was cut out
 * @param value how far it is from lettering
 */
static void improve(candidate *known, title_mask mask, title_box place, float value) {
    title_mask_close(&known->ink.mask);
    known->ink.mask = mask;
    known->ink.place = place;
    known->unclear = value;
}

/**
 * @brief Cuts off signs beside a word that do not belong to it, such as a line or a picture.
 * @param known     the ink, which is replaced by a better one
 * @param spellings what it could say
 * @param fonts     the fonts
 */
static void cut_signs(candidate *known, const title_spellings *spellings, title_fonts *fonts) {
    const title_box place = known->ink.place;
    title_mask whole = {NULL, 0, 0};
    title_box box = {0, 0, known->ink.mask.width, known->ink.mask.height};
    int *edges = calloc((size_t)known->ink.mask.width + 2U, sizeof *edges);
    // The signs are cut off a copy, because better ink takes the place of the original
    if (edges == NULL || !title_mask_trim(&known->ink.mask, &box, &whole)) {
        free(edges);
        return;
    }
    const int count = find_pieces(&whole, edges);
    const int last = 2 * count - 1;
    for (int cuts = 1; cuts < (MOST_LEFT + 1) * (MOST_RIGHT + 1); cuts++) {
        const int left = cuts / (MOST_RIGHT + 1);
        const int right = cuts % (MOST_RIGHT + 1);
        if (left + right >= count - 1) {
            continue;
        }
        title_box rest = {edges[(size_t)left * 2U], 0, edges[(size_t)last - (size_t)right * 2U], whole.height};
        title_mask part = {NULL, 0, 0};
        if ((float)(rest.right - rest.left) < LEAST_WIDTH * (float)whole.width || !title_mask_trim(&whole, &rest, &part)) {
            continue;
        }
        const float value = unclear(&part, spellings, fonts) + CUT_COST * (float)(left + right);
        if (value < known->unclear - CUT_GAIN) {
            improve(known, part,
                    (title_box){place.left + rest.left, place.top + rest.top, place.left + rest.right, place.top + rest.bottom},
                    value);
        } else {
            title_mask_close(&part);
        }
    }
    free(edges);
    title_mask_close(&whole);
}

/**
 * @brief Straightens a word whose line rises or falls.
 * @param known     the ink, which is replaced by a better one
 * @param spellings what it could say
 * @param fonts     the fonts
 */
static void straighten(candidate *known, const title_spellings *spellings, title_fonts *fonts) {
    static const float angles[] = {1.0F, 2.0F, 3.5F, 5.0F, 7.0F, 10.0F};
    title_mask best = {NULL, 0, 0};
    float least = known->unclear - TURN_GAIN;
    for (int index = 0; index < 2 * UI_COUNT(angles); index++) {
        const float angle = index % 2 == 0 ? angles[index / 2] : -angles[index / 2];
        title_mask turned = {NULL, 0, 0};
        if (!title_mask_turn(&known->ink.mask, angle, &turned)) {
            continue;
        }
        const float value = unclear(&turned, spellings, fonts) + TURN_COST * fabsf(angle);
        if (value < least) {
            title_mask_close(&best);
            best = turned;
            least = value;
        } else {
            title_mask_close(&turned);
        }
    }
    if (best.ink != NULL) {
        improve(known, best, known->ink.place, least);
    }
}

/**
 * @brief Takes the clearest ways to part the ink out of all of them.
 * @param ways       all ways
 * @param count      their number
 * @param spellings  what the ink could say
 * @param fonts      the fonts
 * @param candidates receives the clearest ones, the others are released
 * @return the number of candidates
 */
static int choose_ways(title_ink *ways, int count, const title_spellings *spellings, title_fonts *fonts,
                       candidate candidates[CANDIDATES]) {
    int chosen = 0;
    for (int index = 0; index < count; index++) {
        candidate next = {ways[index], unclear(&ways[index].mask, spellings, fonts)};
        for (int place = 0; place < chosen; place++) {
            if (next.unclear < candidates[place].unclear) {
                const candidate former = candidates[place];
                candidates[place] = next;
                next = former;
            }
        }
        if (chosen < CANDIDATES) {
            candidates[chosen++] = next;
        } else {
            title_mask_close(&next.ink.mask);
        }
    }
    return chosen;
}

/**
 * @brief How far the closest of all fonts is from ink. The guides alone would prefer ink that resembles them to the right one.
 * @param mask      the ink
 * @param spellings what it could say
 * @param fonts     the fonts
 * @return the difference to it
 */
static float closest_font(const title_mask *mask, const title_spellings *spellings, title_fonts *fonts) {
    float least = TITLE_FAR;
    title_scaled scaled = title_scaled_open(mask);
    for (int number = 1; number <= TITLE_FONTS; number++) {
        for (int spelling = 0; fonts->faces[number].font != NULL && spelling < spellings->count; spelling++) {
            least = fminf(least, title_compare(&fonts->faces[number], TITLE_COARSE, &scaled, spellings->words[spelling],
                                               spellings->length, NULL));
        }
    }
    title_scaled_close(&scaled);
    return least;
}

/**
 * @brief Gives a word ink when it is better than what it has.
 * @param record the word
 * @param ink    the ink, which belongs to the word afterwards or is released
 * @param value  how far the closest font is from it, with what it costs that the ink was changed
 */
static void offer_ink(title_record *record, title_ink ink, float value) {
    if (value < record->clear) {
        title_mask_close(&record->ink.mask);
        record->ink = ink;
        record->clear = value;
    } else {
        title_mask_close(&ink.mask);
    }
}

/**
 * @brief Trims and straightens ink, and offers the result to a word.
 * @param record the word
 * @param known  the ink, which is released
 * @param fonts  the fonts
 * @param cost   what the ink costs already
 */
static void offer_improved(title_record *record, candidate *known, title_fonts *fonts, float cost) {
    const float untouched = known->unclear;
    for (int round = 0; round < ROUNDS && known->unclear >= CLEAR_ENOUGH; round++) {
        const float before = known->unclear;
        cut_signs(known, &record->spellings, fonts);
        straighten(known, &record->spellings, fonts);
        if (known->unclear > before - ROUND_GAIN) {
            break;
        }
    }
    if (known->unclear < untouched) {
        offer_ink(record, known->ink, closest_font(&known->ink.mask, &record->spellings, fonts) + CHANGE_COST + cost);
    } else {
        title_mask_close(&known->ink.mask);
    }
}

/**
 * @brief Looks for the ink of a word.
 * @param record the word, which receives the ink when it is better than what it has
 * @param fonts  the fonts
 * @param within as in title_ink_ways()
 */
static void find_ink(title_record *record, title_fonts *fonts, bool within) {
    const float cost = within ? WITHIN_COST : 0.0F;
    title_ink ways[TITLE_WAYS];
    candidate candidates[CANDIDATES];
    const int count = choose_ways(ways, title_ink_ways(&record->crop, within, ways), &record->spellings, fonts, candidates);
    for (int index = 0; index < count; index++) {
        const title_ink *known = &candidates[index].ink;
        title_ink copy = *known;
        title_box whole = {0, 0, known->mask.width, known->mask.height};
        if (title_mask_trim(&known->mask, &whole, &copy.mask)) {
            offer_ink(record, copy, closest_font(&copy.mask, &record->spellings, fonts) + cost);
        }
    }
    for (int index = 0; index < count; index++) {
        if (record->clear >= CLEAR_ENOUGH) {
            offer_improved(record, &candidates[index], fonts, cost);
        } else {
            title_mask_close(&candidates[index].ink.mask);
        }
    }
}

bool title_record_open(title_record *record, const title_text *text, const title_picture *picture, const title_sight *sight,
                       title_fonts *fonts) {
    memset(record, 0, sizeof *record);
    record->sight = *sight;
    record->clear = TITLE_FAR;
    collect_spellings(&record->spellings, text, sight);
    if (!title_crop_open(&record->crop, picture, sight->corners)) {
        return false;
    }
    find_ink(record, fonts, false);
    if (record->clear >= UNCLEAR && sight->cost <= 0.0F) {
        find_ink(record, fonts, true);
    }
    return record->ink.mask.ink != NULL;
}

void title_record_close(title_record *record) {
    title_crop_close(&record->crop);
    title_mask_close(&record->ink.mask);
}

void title_record_compare(title_record *record, title_fonts *fonts, title_grade grade, const bool wanted[TITLE_FONTS + 1]) {
    record->scores[0] = TITLE_FAR;
    title_scaled scaled = title_scaled_open(&record->ink.mask);
    for (int number = 1; number <= TITLE_FONTS; number++) {
        record->scores[number] = TITLE_FAR;
        for (int spelling = 0; wanted[number] && spelling < record->spellings.count; spelling++) {
            const float difference = title_compare(&fonts->faces[number], grade, &scaled, record->spellings.words[spelling],
                                                   record->spellings.length, NULL) +
                                     record->spellings.costs[spelling];
            if (difference < record->scores[number]) {
                record->scores[number] = difference;
                record->spelling_of[number] = spelling;
            }
        }
    }
    title_scaled_close(&scaled);
}

int title_record_best(const title_record *record) {
    int best = 0;
    for (int number = 1; number <= TITLE_FONTS; number++) {
        best = record->scores[number] < record->scores[best] ? number : best;
    }
    return best;
}

/**
 * @brief Finds the letters of a word in its ink with the font that comes closest to it.
 * @param record the word with its scores
 * @param fonts  the fonts
 * @param spans  receives the places of the letters
 * @return false when no font can be compared with the word
 */
static bool find_letters(const title_record *record, title_fonts *fonts, title_span spans[TITLE_WORD]) {
    const int best = title_record_best(record);
    title_scaled scaled = title_scaled_open(&record->ink.mask);
    const bool ok =
        best > 0 && title_compare(&fonts->faces[best], TITLE_FINE, &scaled, record->spellings.words[record->spelling_of[best]],
                                  record->spellings.length, spans) < TITLE_FAR;
    title_scaled_close(&scaled);
    return ok;
}

/**
 * @brief How far letters are from their places in an even row.
 * @param middles the middle of each letter, below 0 for a character without ink
 * @param length  number of characters
 * @return the root of the mean square, as a share of the distance of two letters, and #TITLE_FAR for fewer than three letters
 */
static float beside_row(const float *middles, int length) {
    // The straight line through the middles of the letters with the least squares
    double count = 0.0;
    double places = 0.0;
    double sum = 0.0;
    double squares = 0.0;
    double products = 0.0;
    for (int index = 0; index < length; index++) {
        if (middles[index] >= 0.0F) {
            const double place = (double)index;
            count += 1.0;
            places += place;
            sum += (double)middles[index];
            squares += place * place;
            products += place * (double)middles[index];
        }
    }
    const double spread = count * squares - places * places;
    if (count < LEAST_ROW || spread <= 0.0) {
        return TITLE_FAR;
    }
    const double pitch = (count * products - places * sum) / spread;
    const double start = (sum - pitch * places) / count;
    double wrong = 0.0;
    for (int index = 0; index < length; index++) {
        if (middles[index] >= 0.0F) {
            const double beside = (double)middles[index] - start - pitch * (double)index;
            wrong += beside * beside;
        }
    }
    return pitch > 0.0 ? (float)(sqrt(wrong / count) / pitch) : TITLE_FAR;
}

float title_record_unevenness(const title_record *record, title_fonts *fonts) {
    int usual = 0;
    for (int number = 1; number <= TITLE_FONTS; number++) {
        const title_face *face = &fonts->faces[number];
        if (!face->even && face->kind == TITLE_KIND_USUAL && record->scores[number] < record->scores[usual]) {
            usual = number;
        }
    }
    title_span spans[TITLE_WORD];
    float middles[TITLE_WORD] = {0.0F};
    const int length = record->spellings.length;
    if (usual == 0 || !find_letters(record, fonts, spans) ||
        !title_letter_middles(&fonts->faces[usual], &record->ink.mask, record->spellings.words[record->spelling_of[usual]],
                              length, middles)) {
        return TITLE_FAR;
    }
    const float expected = beside_row(middles, length);
    for (int index = 0; index < length; index++) {
        middles[index] = spans[index].has_ink ? fmaxf(0.0F, (spans[index].from + spans[index].to) / 2.0F) : -1.0F;
    }
    return expected < LEAST_UNEVEN || expected >= TITLE_FAR ? TITLE_FAR : beside_row(middles, length) / expected;
}

/** @brief A pixel with its distance to the ink. */
typedef struct {
    ui_lab color; /**< @brief Its color. */
    float far;    /**< @brief The distance to the closest color of the ink. */
    int place;    /**< @brief Its number in the letter. */
} inked_pixel;

/**
 * @brief Compares two pixels for sorting by their distance to the ink. Equally distant ones keep their order, so that every
 * system takes the same ones.
 * @param first  pointer to a pixel
 * @param second pointer to another one
 * @return below or above 0
 */
static int by_distance(const void *first, const void *second) {
    const inked_pixel *one = first;
    const inked_pixel *other = second;
    const int apart = (one->far > other->far) - (one->far < other->far);
    return apart != 0 ? apart : one->place - other->place;
}

/**
 * @brief The mean color of the pixels of a letter that are ink.
 * @param record the word
 * @param span   where the letter lies in the ink
 * @param pixels memory for all pixels of the word
 * @param color  receives the color
 * @return false when the letter has no pixels
 */
static bool letter_color(const title_record *record, title_span span, inked_pixel *pixels, ui_lab *color) {
    const title_box *place = &record->ink.place;
    const float wide = (float)(place->right - place->left);
    const int first = (int)ui_number_within((float)place->left + span.from * wide, (float)(record->crop.width - 1));
    const int last = (int)ui_number_within((float)place->left + span.to * wide, (float)(record->crop.width - 1));
    int count = 0;
    for (int y = place->top; y < place->bottom && y < record->crop.height; y++) {
        for (int x = first; x <= last; x++) {
            inked_pixel *pixel = &pixels[count];
            pixel->place = count++;
            pixel->color = record->crop.colors[(size_t)y * (size_t)record->crop.width + (size_t)x];
            pixel->far = TITLE_FAR;
            for (int ink = 0; ink < record->ink.ink_count; ink++) {
                pixel->far = fminf(pixel->far, ui_lab_distance(pixel->color, record->ink.inks[ink]));
            }
        }
    }
    if (count == 0) {
        return false;
    }
    qsort(pixels, (size_t)count, sizeof *pixels, by_distance);
    const int used = count / COLOR_SHARE > 1 ? count / COLOR_SHARE : 1;
    ui_lab_sum sum = {0.0, 0.0, 0.0, 0};
    for (int index = 0; index < used; index++) {
        ui_lab_sum_add(&sum, pixels[index].color);
    }
    *color = ui_lab_sum_mean(&sum);
    return true;
}

void title_record_colors(const title_record *record, title_fonts *fonts, ui_lab colors[TITLE_WORD], bool known[TITLE_WORD]) {
    memset(known, 0, TITLE_WORD * sizeof known[0]);
    title_span spans[TITLE_WORD];
    inked_pixel *pixels = calloc((size_t)record->crop.width * (size_t)record->crop.height, sizeof *pixels);
    if (pixels != NULL && find_letters(record, fonts, spans)) {
        for (int index = 0; index < record->spellings.length; index++) {
            known[index] = spans[index].has_ink && letter_color(record, spans[index], pixels, &colors[index]);
        }
    }
    free(pixels);
}
