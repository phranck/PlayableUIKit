/**
 * @file assets.c
 * @brief Loads fonts, textures and covers. The library is used from one thread at a time.
 */
#include "assets.h"

/** @brief Number of fonts; all assets behind them are textures. */
#define FONTS ((int)BOOK_ASSET_EDGE_TOP)
/** @brief The first number of a title font like handwriting, `style-script.ttf`. They follow each other. */
#define FIRST_SCRIPT 82
/** @brief The last one, `brush-script.ttf`. */
#define LAST_SCRIPT 91

/** @brief The loaded fonts, NULL where one is missing. One thread at a time uses the library. */
static ui_font *fonts[FONTS] = {NULL};
/** @brief The loaded textures, NULL where one is missing. The entries of the fonts stay empty. */
static ui_picture *textures[BOOK_ASSET_COUNT] = {NULL};
/** @brief The cover of the current book, or NULL. */
static ui_picture *cover = NULL;

/**
 * @brief The font that helps out for characters missing in another one.
 * @param asset the font
 * @return the font asked next, or #BOOK_ASSET_COUNT for the last one
 */
static book_asset stand_in(book_asset asset) {
    switch (asset) {
    case BOOK_ASSET_GELASIO:
    case BOOK_ASSET_BASKERVVILLE:
    case BOOK_ASSET_VOLLKORN:
    case BOOK_ASSET_GARAMOND:
    case BOOK_ASSET_LORA:
    case BOOK_ASSET_PLAYFAIR:
    case BOOK_ASSET_INITIAL_SERIF:
        return BOOK_ASSET_SOURCE_SERIF;
    case BOOK_ASSET_SOURCE_SERIF:
    case BOOK_ASSET_INTER:
    case BOOK_ASSET_TEXT_MORE:
        return BOOK_ASSET_HAN;
    case BOOK_ASSET_TEXT:
        return BOOK_ASSET_TEXT_MORE;
    case BOOK_ASSET_HAN:
        return BOOK_ASSET_HANGUL;
    case BOOK_ASSET_HANGUL:
        return BOOK_ASSET_COUNT;
    default:
        return BOOK_ASSET_INTER;
    }
}

/** @brief Connects every font with the one that helps out. */
static void link_fonts(void) {
    for (int index = 0; index < FONTS; index++) {
        const book_asset next = stand_in((book_asset)index);
        if (fonts[index] != NULL) {
            ui_font_link(fonts[index], (int)next < FONTS ? fonts[next] : NULL);
        }
    }
}

/**
 * @brief The files of the fonts from #BOOK_ASSET_MORE_TITLES on. Kept titles and shared shelves name fonts by their number, so a
 * new one goes to the end. `Fonts/build.py` makes the files, in any order.
 */
static const char *const more_titles[BOOK_MORE_TITLES] = {
    "asap-bold.ttf",
    "archivo-narrow.ttf",
    "afacad-heavy.ttf",
    "montserrat.ttf",
    "hanuman.ttf",
    "red-hat.ttf",
    "barlow-black.ttf",
    "fredoka.ttf",
    "asap-narrow.ttf",
    "google-narrow.ttf",
    "grotesk-narrow.ttf",
    "golos.ttf",
    "clean-sans.ttf",
    "chiron.ttf",
    "titillium.ttf",
    "alegreya-small.ttf",
    "office-sans.ttf",
    "mulish.ttf",
    "square-narrow.ttf",
    "zilla.ttf",
    "barlow-wide.ttf",
    "machine-mono.ttf",
    "old-serif.ttf",
    "finlandica.ttf",
    "luckiest.ttf",
    "barlow-half.ttf",
    "cal.ttf",
    "rasa.ttf",
    "soft-round.ttf",
    "archivo-wide.ttf",
    "exo-italic.ttf",
    "inria.ttf",
    "humanist-heavy.ttf",
    "gothic-slanted.ttf",
    "texturina-italic.ttf",
    "anybody-narrow.ttf",
    "cabin-narrow.ttf",
    "roboto-display.ttf",
    "rubik-one.ttf",
    "anybody.ttf",
    "crimson.ttf",
    "atkinson.ttf",
    "inconsolata.ttf",
    "grotesk-italic.ttf",
    "georama-narrow.ttf",
    "battambang.ttf",
    "anek-wide.ttf",
    "worn-typewriter.ttf",
    "comic.ttf",
    "style-script.ttf",
    "retro-script.ttf",
    "carattere.ttf",
    "ribbon-script.ttf",
    "great-vibes.ttf",
    "pacifico.ttf",
    "bold-script.ttf",
    "caveat.ttf",
    "lively-script.ttf",
    "brush-script.ttf",
};

const char *book_asset_file(book_asset asset) {
    static const char *const files[BOOK_ASSET_COUNT] = {
        [BOOK_ASSET_SOURCE_SERIF] = "source-serif.ttf",
        [BOOK_ASSET_GELASIO] = "gelasio.ttf",
        [BOOK_ASSET_BASKERVVILLE] = "baskervville.ttf",
        [BOOK_ASSET_VOLLKORN] = "vollkorn.ttf",
        [BOOK_ASSET_GARAMOND] = "garamond.ttf",
        [BOOK_ASSET_LORA] = "lora.ttf",
        [BOOK_ASSET_PLAYFAIR] = "playfair.ttf",
        [BOOK_ASSET_INTER] = "inter.ttf",
        [BOOK_ASSET_FIGTREE] = "figtree.ttf",
        [BOOK_ASSET_JOST] = "jost.ttf",
        [BOOK_ASSET_CABIN] = "cabin.ttf",
        [BOOK_ASSET_YSABEAU] = "ysabeau.ttf",
        [BOOK_ASSET_ARIMO] = "arimo.ttf",
        [BOOK_ASSET_NUNITO] = "nunito.ttf",
        [BOOK_ASSET_ROUNDED] = "rounded.ttf",
        [BOOK_ASSET_JETBRAINS_MONO] = "jetbrains-mono.ttf",
        [BOOK_ASSET_BITTER] = "bitter.ttf",
        [BOOK_ASSET_COURIER_PRIME] = "courier-prime.ttf",
        [BOOK_ASSET_INITIAL_SERIF] = "initial-serif.ttf",
        [BOOK_ASSET_INITIAL_SANS] = "initial-sans.ttf",
        [BOOK_ASSET_TEXT] = "text.ttf",
        [BOOK_ASSET_TEXT_MORE] = "text-more.ttf",
        [BOOK_ASSET_HAN] = "han.ttf",
        [BOOK_ASSET_HANGUL] = "hangul.ttf",
        [BOOK_ASSET_ITALIC] = "italic.ttf",
        [BOOK_ASSET_FAT_SLAB] = "fat-slab.ttf",
        [BOOK_ASSET_POPPINS] = "poppins.ttf",
        [BOOK_ASSET_ARCHIVO_BLACK] = "archivo-black.ttf",
        [BOOK_ASSET_BARLOW_BOLD] = "barlow-bold.ttf",
        [BOOK_ASSET_BARLOW_MEDIUM] = "barlow-medium.ttf",
        [BOOK_ASSET_HUMANIST] = "humanist.ttf",
        [BOOK_ASSET_HEAVY_ROUND] = "heavy-round.ttf",
        [BOOK_ASSET_NARROW] = "narrow.ttf",
        [BOOK_ASSET_BEBAS] = "bebas.ttf",
        [BOOK_ASSET_PIXEL] = "pixel.ttf",
        [BOOK_ASSET_BANGERS] = "bangers.ttf",
        [BOOK_ASSET_FJALLA] = "fjalla.ttf",
        [BOOK_ASSET_CHUNKY] = "chunky.ttf",
        [BOOK_ASSET_EDGE_TOP] = "edge-top.png",
        [BOOK_ASSET_EDGE_BOTTOM] = "edge-bottom.png",
        [BOOK_ASSET_WEAR_TOP] = "wear-top.png",
        [BOOK_ASSET_WEAR_BOTTOM] = "wear-bottom.png",
    };
    if ((int)asset < 0 || asset >= BOOK_ASSET_COUNT) {
        return NULL;
    }
    return asset >= BOOK_ASSET_MORE_TITLES && asset < BOOK_ASSET_EDGE_TOP ? more_titles[(int)asset - BOOK_ASSET_MORE_TITLES]
                                                                          : files[asset];
}

bool book_load(book_asset asset, const uint8_t *data, size_t size) {
    if (data == NULL || size == 0U || (int)asset < 0 || asset >= BOOK_ASSET_COUNT) {
        return false;
    }
    if ((int)asset < FONTS) {
        ui_font_close(fonts[asset]);
        fonts[asset] = ui_font_open(data, size);
        link_fonts();
        return fonts[asset] != NULL;
    }
    ui_picture_close(textures[asset]);
    textures[asset] = ui_picture_decode(data, size);
    return textures[asset] != NULL;
}

bool book_use_cover(const uint8_t *pixels, int width, int height) {
    ui_picture_close(cover);
    cover = ui_picture_copy(pixels, width, height);
    return cover != NULL;
}

book_asset book_title_font(int number) {
    static const book_asset numbers[BOOK_TITLE_FONTS - BOOK_MORE_TITLES + 1] = {
        [1] = BOOK_ASSET_SOURCE_SERIF,    [2] = BOOK_ASSET_GELASIO,      [3] = BOOK_ASSET_BASKERVVILLE,
        [4] = BOOK_ASSET_VOLLKORN,        [5] = BOOK_ASSET_GARAMOND,     [6] = BOOK_ASSET_LORA,
        [7] = BOOK_ASSET_PLAYFAIR,        [8] = BOOK_ASSET_INTER,        [9] = BOOK_ASSET_FIGTREE,
        [10] = BOOK_ASSET_JOST,           [11] = BOOK_ASSET_CABIN,       [12] = BOOK_ASSET_YSABEAU,
        [13] = BOOK_ASSET_ARIMO,          [14] = BOOK_ASSET_NUNITO,      [15] = BOOK_ASSET_ROUNDED,
        [16] = BOOK_ASSET_JETBRAINS_MONO, [17] = BOOK_ASSET_BITTER,      [18] = BOOK_ASSET_COURIER_PRIME,
        [19] = BOOK_ASSET_ITALIC,         [20] = BOOK_ASSET_FAT_SLAB,    [21] = BOOK_ASSET_POPPINS,
        [22] = BOOK_ASSET_ARCHIVO_BLACK,  [23] = BOOK_ASSET_BARLOW_BOLD, [24] = BOOK_ASSET_BARLOW_MEDIUM,
        [25] = BOOK_ASSET_HUMANIST,       [26] = BOOK_ASSET_HEAVY_ROUND, [27] = BOOK_ASSET_NARROW,
        [28] = BOOK_ASSET_BEBAS,          [29] = BOOK_ASSET_PIXEL,       [30] = BOOK_ASSET_BANGERS,
        [31] = BOOK_ASSET_FJALLA,         [32] = BOOK_ASSET_CHUNKY,
    };
    if (number < 1 || number > BOOK_TITLE_FONTS) {
        return BOOK_ASSET_COUNT;
    }
    return number < UI_COUNT(numbers) ? numbers[number] : (book_asset)(BOOK_ASSET_MORE_TITLES + number - UI_COUNT(numbers));
}

bool book_title_is_script(int number) { return number >= FIRST_SCRIPT && number <= LAST_SCRIPT; }

bool book_title_is_guide(int number) {
    static const int guides[] = {1, 7, 8, 14, 17, 18, 20, 21, 22, 24, 26, 28, 30, 32, 82, 86, 87, 89, 90};
    bool found = false;
    for (int index = 0; index < UI_COUNT(guides); index++) {
        found = found || guides[index] == number;
    }
    return found;
}

const ui_font *book_asset_font(book_asset asset) { return fonts[asset]; }

const ui_picture *book_asset_picture(book_asset asset) { return textures[asset]; }

const ui_picture *book_cover_picture(void) { return cover; }

bool book_is_ready(const book_info *book) {
    bool ok = book != NULL && book->id != NULL && book->title != NULL && book->text != NULL;
    for (int index = 0; index < BOOK_ASSET_ITALIC; index++) {
        ok = ok && fonts[index] != NULL;
    }
    for (int index = FONTS; index < BOOK_ASSET_COUNT; index++) {
        ok = ok && textures[index] != NULL;
    }
    return ok;
}
