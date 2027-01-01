/**
 * @file rules.c
 * @brief Identifier in, measures out. Nothing here may change any more, or books already on shelves would look different.
 *
 * The number of bindings changed once, from 42 to 33, before Playable was released: dense patterns fought with cover and
 * lettering.
 */
#include "rules.h"
#include <kit/text.h>
#include <math.h>
#include <string.h>

/** @brief Start of a hash, FNV-1a with 32 bits. */
#define HASH_START 2166136261U
/** @brief Factor of such a hash. */
#define HASH_FACTOR 16777619U
/** @brief Lettering on light paper. */
#define PAPER_INK 0x2B2118U
/** @brief Lettering on the label of a notebook or folder, bluish like a pen. */
#define PEN_INK 0x22252AU

/** @brief Groups of title fonts. */
typedef enum {
    SERIF,         /**< @brief With serifs. */
    SANS,          /**< @brief Without serifs. */
    ROUND,         /**< @brief Without serifs and rather round. */
    MONO,          /**< @brief As from a typewriter. */
    SANS_OR_SERIF, /**< @brief #SANS and #SERIF. */
    MONO_OR_SANS   /**< @brief #MONO and #SANS. */
} family;

/** @brief The fonts of #SERIF. */
#define SERIF_FONTS                                                                                                              \
    BOOK_ASSET_SOURCE_SERIF, BOOK_ASSET_GELASIO, BOOK_ASSET_BASKERVVILLE, BOOK_ASSET_VOLLKORN, BOOK_ASSET_GARAMOND,              \
        BOOK_ASSET_LORA, BOOK_ASSET_PLAYFAIR
/** @brief The fonts of #SANS. */
#define SANS_FONTS BOOK_ASSET_INTER, BOOK_ASSET_FIGTREE, BOOK_ASSET_JOST, BOOK_ASSET_CABIN, BOOK_ASSET_YSABEAU, BOOK_ASSET_ARIMO
/** @brief The fonts of #MONO. */
#define MONO_FONTS BOOK_ASSET_JETBRAINS_MONO, BOOK_ASSET_BITTER, BOOK_ASSET_COURIER_PRIME

/** @brief The fonts of a group. */
typedef struct {
    int count;            /**< @brief Number of fonts. */
    book_asset fonts[13]; /**< @brief The fonts. Their order decides which book gets which, so it stays. */
} font_group;

/** @brief All groups. */
static const font_group FAMILIES[] = {
    [SERIF] = {7, {SERIF_FONTS}},
    [SANS] = {6, {SANS_FONTS}},
    [ROUND] = {3, {BOOK_ASSET_NUNITO, BOOK_ASSET_FIGTREE, BOOK_ASSET_ROUNDED}},
    [MONO] = {3, {MONO_FONTS}},
    [SANS_OR_SERIF] = {13, {SANS_FONTS, SERIF_FONTS}},
    [MONO_OR_SANS] = {9, {MONO_FONTS, SANS_FONTS}},
};

/** @brief Values from low to high in fixed steps. A choice from n possibilities is the range from 0 to n - 1. */
typedef struct {
    float low;  /**< @brief The smallest value. */
    float high; /**< @brief The largest value. */
    float step; /**< @brief Distance between two values, or 0 for the smallest one alone. */
} span;

/** @brief A choice from a number of possibilities, counted from 0. */
#define CHOICE(count) {0.0F, (float)((count) - 1), 1.0F}

/** @brief Rules of one binding. */
typedef struct {
    family fonts;                 /**< @brief Fonts its title can have. */
    float lower;                  /**< @brief How much lower than usual the title starts, in points. */
    span measures[BOOK_MEASURES]; /**< @brief Its measures; what they mean is said where they are drawn. */
} binding_rule;

/** @brief The rules of all bindings, empty for a number without one. */
static const binding_rule RULES[BOOK_BINDINGS + 1] = {
    [BOOK_BINDING_LINEN] = {SERIF, 0.0F, {{6, 16, 1}, {3, 9, 1}, CHOICE(4)}},
    [BOOK_BINDING_HALF_LINEN] = {SANS, 0.0F, {{24, 50, 2}, {10, 46, 4}, {2, 22, 2}, {14, 64, 2}}},
    [BOOK_BINDING_LEATHER] = {SERIF, 16.0F, {{42, 88, 2}, CHOICE(2)}},
    [BOOK_BINDING_TITLE_PLATE] = {SERIF, 0.0F, {CHOICE(7), {0, 0, 0}, {8, 20, 2}, CHOICE(4), {0, 10, 2}}},
    [BOOK_BINDING_COLOR_FIELDS] = {SANS, 0.0F, {{38, 86, 4}, {0, 26, 2}, {8, 30, 2}, {168, 192, 4}, {24, 46, 2}}},
    [BOOK_BINDING_PAPER_BAND] = {ROUND, 0.0F, {{54, 84, 2}, CHOICE(7), {4, 14, 1}, {1, 6, 1}, CHOICE(4)}},
    [BOOK_BINDING_CIRCLES] = {SANS, 0.0F, {{0, 100, 5}, {30, 95, 5}, {46, 116, 5}, {70, 160, 10}, CHOICE(5)}},
    [BOOK_BINDING_STRIPES] = {SANS, 0.0F, {CHOICE(8), {3, 18, 1}, {6, 26, 2}, {0, 3, 1}}},
    [BOOK_BINDING_WRAPAROUND] = {SANS, 0.0F, {{0, 100, 10}, {50, 92, 3}, {0.24F, 0.44F, 0.02F}, {10, 46, 4}}},
    [BOOK_BINDING_ORNAMENTAL_FRAME] = {SERIF, 10.0F, {{6, 11, 1}, CHOICE(6), {1, 3, 1}}},
    [BOOK_BINDING_NOTEBOOK] = {MONO, 0.0F, {{26, 60, 2}, {6, 12, 1}, CHOICE(5), {8, 15, 1}, {1, 5, 1}}},
    [BOOK_BINDING_INITIAL] = {SANS_OR_SERIF, 0.0F, {{180, 340, 10}, {30, 120, 6}, {0.1F, 0.22F, 0.02F}, {-16, 16, 2}}},
    [BOOK_BINDING_VOICE] = {SANS, 0.0F, {{0.16F, 0.36F, 0.02F}, {0.7F, 1.15F, 0.05F}}},
    [BOOK_BINDING_LEATHER_CORNERS] = {SERIF, 24.0F, {{20, 40, 2}, {26, 50, 2}, {16, 36, 4}, {0, 5, 1}}},
    [BOOK_BINDING_RAYS] = {SANS, 0.0F, {{15, 85, 5}, CHOICE(7), {90, 210, 10}, {14, 40, 2}}},
    [BOOK_BINDING_PINSTRIPES] = {SERIF, 0.0F, {{2, 12, 1}, {2, 8, 1}, {1, 4, 1}, {4, 14, 1}}},
    [BOOK_BINDING_FILM_STRIP] = {.fonts = SANS, .lower = 4.0F},
    [BOOK_BINDING_STAVES] = {.fonts = SERIF},
    [BOOK_BINDING_BLUEPRINT] = {.fonts = MONO_OR_SANS},
    [BOOK_BINDING_CONTOURS] = {.fonts = SANS},
    [BOOK_BINDING_STAR_CHART] = {.fonts = SERIF},
    [BOOK_BINDING_NEWSPAPER] = {.fonts = SERIF, .lower = 14.0F},
    [BOOK_BINDING_CIRCUIT] = {.fonts = MONO},
    [BOOK_BINDING_ART_DECO] = {.fonts = SERIF, .lower = 34.0F},
    [BOOK_BINDING_PLAYING_FIELD] = {.fonts = SANS},
    [BOOK_BINDING_RACING_STRIPES] = {.fonts = SANS, .lower = 26.0F},
    [BOOK_BINDING_VINES] = {.fonts = SERIF},
    [BOOK_BINDING_THREAD_SEWN] = {SERIF, 8.0F, {CHOICE(7)}},
    [BOOK_BINDING_MOUNTAINS] = {.fonts = SANS},
    [BOOK_BINDING_FILE_FOLDER] = {MONO, 22.0F, {CHOICE(7)}},
    [BOOK_BINDING_SKYLINE] = {.fonts = SANS},
    [BOOK_BINDING_AIRMAIL] = {.fonts = MONO, .lower = 12.0F},
    [BOOK_BINDING_CONFETTI] = {.fonts = ROUND},
};

/**
 * @brief Continues a hash over the characters of a text.
 * @param hash the hash so far
 * @param text the text
 * @return the hash after it
 */
static uint32_t hash_on(uint32_t hash, const char *text) {
    const size_t length = strlen(text);
    for (size_t at = 0U; at < length;) {
        hash = (hash ^ (uint32_t)ui_text_next(text, length, &at)) * HASH_FACTOR;
    }
    return hash;
}

uint32_t book_number(const char *id, const char *name) {
    uint32_t hash = hash_on(hash_on(hash_on(HASH_START, "playable-3135-"), id), name);
    hash ^= hash >> 15U;
    hash *= 2246822519U;
    return hash ^ (hash >> 13U);
}

/**
 * @brief A value of a range for a property.
 * @param id    permanent identifier of the book
 * @param name  name of the property
 * @param range the values it can have
 * @return one of them
 */
static float choose(const char *id, const char *name, span range) {
    const uint32_t count = range.step > 0.0F ? (uint32_t)lroundf((range.high - range.low) / range.step) + 1U : 1U;
    return range.low + (float)(book_number(id, name) % count) * range.step;
}

/** @brief Number of bindings that exist. It decides which book gets which, so it stays as it is since that one change. */
#define BINDINGS_IN_USE 33U

bool book_is_binding(int binding) {
    switch (binding) {
    case 9:
    case 14:
    case 17:
    case 18:
    case 28:
    case 30:
    case 31:
    case 35:
    case 37:
        // The dense patterns that are gone
        return false;
    default:
        return binding >= 1 && binding <= BOOK_BINDINGS;
    }
}

int book_binding(const char *id) {
    int left = id != NULL ? (int)(book_number(id, "") % BINDINGS_IN_USE) : -1;
    int binding = 0;
    while (left >= 0) {
        binding++;
        left -= book_is_binding(binding) ? 1 : 0;
    }
    return binding;
}

int book_width(const char *id) {
    return BOOK_NARROWEST + (id != NULL ? (int)(book_number(id, "-width") % (uint32_t)(BOOK_WIDEST - BOOK_NARROWEST + 1)) : 0);
}

int book_binding_of(const book_info *book) { return book_is_binding(book->binding) ? book->binding : book_binding(book->id); }

/** @brief One of so many books is light without a light cover. */
#define LIGHT_ONE_IN 7U

bool book_prefers_light(const char *id) { return id != NULL && book_number(id, "-light") % LIGHT_ONE_IN == 0U; }

/**
 * @brief Finds the colors of labels and paper bands.
 * @param design the book, with its binding and measures
 */
static void choose_label(book_design *design) {
    static const uint32_t papers[] = {0xF6F1E4U, 0xFFFFFFU, 0xE4D2AEU, 0xFFE887U, 0xD8E6EEU, 0xF4D9D4U, 0xDFE8D2U};
    static const uint32_t plates[][2] = {{0xF4ECD8U, PAPER_INK}, {0xFFFFFFU, 0x1D1D1FU}, {0x7A1F1CU, 0xF3DCA4U},
                                         {0x1F3D2FU, 0xF0DFAEU}, {0x1D2A44U, 0xF2E2B6U}, {0x221D1AU, 0xE9CF97U},
                                         {0xE4D2AEU, 0x3A2413U}};
    design->label = design->info->color;
    design->label_ink = design->info->ink;
    if (design->binding == BOOK_BINDING_TITLE_PLATE) {
        design->label = plates[(int)design->measures[1]][0];
        design->label_ink = plates[(int)design->measures[1]][1];
    } else if (design->binding == BOOK_BINDING_PAPER_BAND) {
        design->label = papers[(int)design->measures[2]];
        design->label_ink = PAPER_INK;
    } else if (design->binding == BOOK_BINDING_THREAD_SEWN || design->binding == BOOK_BINDING_FILE_FOLDER) {
        design->label = papers[(int)design->measures[1]];
        design->label_ink = design->binding == BOOK_BINDING_THREAD_SEWN ? PAPER_INK : PEN_INK;
    } else if (design->binding == BOOK_BINDING_NOTEBOOK) {
        design->label = 0xFDFCF7U;
        design->label_ink = PEN_INK;
    }
}

/** @brief The least strength of the weakest channel of a light ground. */
#define PALE_CHANNEL 0.62F
/** @brief The least luminance of a light ground. */
#define PALE_LUMINANCE 0.58F

/** @brief Lightness of the tone the patterns of a light book are printed in. */
#define PALE_TONE 0.42F

/**
 * @brief Gives a light book patterns in a deep tone of its own color. In the color of its lettering, which is almost
 * black, they would look like dirt on it.
 * @param design the book, with its colors
 */
static void choose_pale_tones(book_design *design) {
    const float ground[] = {design->ground.r, design->ground.g, design->ground.b};
    const float least = fminf(ground[0], fminf(ground[1], ground[2]));
    const float most = fmaxf(ground[0], fmaxf(ground[1], ground[2]));
    // Squares instead of a power curve, close enough to tell light from middling
    const float light = UI_LIGHT_OF_RED * ground[0] * ground[0] + UI_LIGHT_OF_GREEN * ground[1] * ground[1] +
                        UI_LIGHT_OF_BLUE * ground[2] * ground[2];
    design->pale = least >= PALE_CHANNEL && light >= PALE_LUMINANCE;
    if (!design->pale) {
        return;
    }
    float deep[3];
    for (int channel = 0; channel < 3; channel++) {
        const float share = ground[channel] / most;
        deep[channel] = PALE_TONE * share * share * share * share * share * share;
    }
    const ui_color tone = {deep[0], deep[1], deep[2], 1.0F};
    design->faint = ui_color_faded(tone, 0.12F);
    design->soft = ui_color_faded(tone, 0.27F);
    design->foil = ui_color_faded(tone, 0.85F);
}

book_design book_describe(const book_info *book) {
    static const char *const names[] = {"", "-q1", "-q2", "-q3", "-q4", "-q5"};
    book_design design;
    memset(&design, 0, sizeof design);
    design.info = book;
    design.binding = book_binding_of(book);
    design.front = book_front_of(book->id);
    const binding_rule *rule = &RULES[design.binding];
    design.face = FAMILIES[rule->fonts].fonts[book_number(book->id, "-schrift") % (uint32_t)FAMILIES[rule->fonts].count];
    design.size = choose(book->id, "-groesse", (span){17.0F, 22.0F, 0.5F});
    design.spacing = choose(book->id, "-laufweite", (span){-0.4F, 0.9F, 0.1F});
    design.title_top = choose(book->id, "-titel", (span){18.0F, 40.0F, 2.0F}) + rule->lower;
    design.material = (book_material)(book_number(book->id, "-material") % (uint32_t)BOOK_MATERIALS);
    for (int index = 1; index <= BOOK_MEASURES; index++) {
        design.measures[index] = choose(book->id, names[index], rule->measures[index - 1]);
    }
    if (design.binding == BOOK_BINDING_NOTEBOOK) {
        design.spacing = -0.8F;
    }
    design.ground = ui_color_rgb(book->color, 1.0F);
    design.ink = ui_color_rgb(book->ink, 1.0F);
    design.faint = ui_color_rgb(book->ink, 0.09F);
    design.soft = ui_color_rgb(book->ink, 0.20F);
    design.foil = ui_color_rgb(book->ink, 0.72F);
    choose_pale_tones(&design);
    choose_label(&design);
    return design;
}

bool book_reads_up(const book_info *book) { return !book->english && book_number(book->id, "-richtung") % 5U < 2U; }
