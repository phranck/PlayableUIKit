/**
 * @file test-search.c
 * @brief Finds the fonts, the case and the colors of titles again on covers the tests paint themselves.
 */
#include "../../Sources/UIBooks/assets.h"
#include "check.h"
#include <kit/number.h>
#include <kit/text.h>
#include <stdlib.h>
#include <string.h>
#include <titles/titles.h>

/** @brief Side of a cover in pixels. */
#define SIDE 480
/** @brief Height of the line a word stands on, as a multiple of its size. */
#define LINE 1.5F
/** @brief What the letters of a word measure from one side of their line to the other, as a share of its size. */
#define TALL 1.3F
/** @brief Numbers of title fonts: letters of a typewriter, a slanted serif, heavy ones without serifs, narrow ones, the
 * narrowest, and a slanted serif with more swing. */
enum { TYPEWRITER = 18, SLANTED = 19, HEAVY = 22, NARROW = 27, NARROWEST = 68, SLANTED_SERIF = 67 };
/** @brief How wide a word is that fills a cover, in pixels. */
#define WIDE 420.0F
/** @brief Colors as 0xRRGGBB. */
enum { NIGHT = 0x10222E, WHITE = 0xFFFFFF, YELLOW = 0xFFCC00, CYAN = 0x40D0FF };

/** @brief A cover with the words on it. */
typedef struct {
    uint8_t *pixels;                     /**< @brief Its pixels. */
    ui_target target;                    /**< @brief The picture as it is painted. */
    uint32_t written[TITLE_LETTERS];     /**< @brief The characters of the title. */
    uint32_t upper[TITLE_LETTERS];       /**< @brief The title in capitals. */
    uint32_t lower[TITLE_LETTERS];       /**< @brief The title in small letters. */
    uint32_t plain[TITLE_LETTERS];       /**< @brief Its letters and digits alone. */
    int places[TITLE_LETTERS];           /**< @brief Their places. */
    title_text text;                     /**< @brief The title for the library. */
    title_search *search;                /**< @brief The search on this cover. */
    title_letter letters[TITLE_LETTERS]; /**< @brief What was found. */
} cover;

/** @brief A word as it is painted. */
typedef struct {
    const char *text; /**< @brief Its letters. */
    const char *read; /**< @brief What the reader makes of them. */
    int font;         /**< @brief Number of its font. */
    float size;       /**< @brief Size of the font in pixels. */
    float x;          /**< @brief Left end. */
    float y;          /**< @brief Upper edge of its line. */
    uint32_t color;   /**< @brief Its color. */
} painted_word;

/** @brief All title fonts. Only one thread runs these tests. */
static title_fonts *fonts = NULL;

/**
 * @brief Whether a character is a letter or a digit of the Latin alphabet without accents.
 * @param character the character
 * @return false for anything else
 */
static bool is_plain(char character) {
    return (character >= 'a' && character <= 'z') || (character >= 'A' && character <= 'Z') ||
           (character >= '0' && character <= '9');
}

/**
 * @brief The small letter of a capital.
 * @param character any character
 * @return the small letter, or the character itself
 */
static uint32_t small(char character) {
    return (uint32_t)(character >= 'A' && character <= 'Z' ? character - 'A' + 'a' : character);
}

/**
 * @brief Opens an empty dark cover for a title.
 * @param title the title, in ASCII
 * @return the cover, which close_cover() releases
 */
static cover *cover_of(const char *title) {
    cover *made = calloc(1U, sizeof *made);
    uint8_t *pixels = calloc((size_t)SIDE * (size_t)SIDE, UI_PIXEL_BYTES);
    if (made == NULL || pixels == NULL || !ui_target_open(&made->target, (float)SIDE, (float)SIDE, 1.0F, pixels)) {
        CHECK(false, "no memory for a cover");
        exit(EXIT_FAILURE);
    }
    made->pixels = pixels;
    ui_draw_rect(&made->target, (ui_rect){0.0F, 0.0F, (float)SIDE, (float)SIDE}, ui_color_rgb(NIGHT, 1.0F));
    int count = 0;
    int plain = 0;
    for (; title[count] != '\0'; count++) {
        made->written[count] = (uint32_t)title[count];
        made->lower[count] = small(title[count]);
        made->upper[count] = title[count] >= 'a' && title[count] <= 'z' ? made->written[count] - 'a' + 'A' : made->written[count];
        if (is_plain(title[count])) {
            made->plain[plain] = made->lower[count];
            made->places[plain++] = count;
        }
    }
    made->text = (title_text){made->written, made->upper, made->lower, count, made->plain, made->places, plain};
    return made;
}

/**
 * @brief Paints a word without telling the search about it.
 * @param on   the cover
 * @param word the word
 * @return its width in pixels
 */
static float paint(cover *on, const painted_word *word) {
    const ui_font *face = book_asset_font(book_title_font(word->font));
    CHECK(face != NULL, "font %d is missing", word->font);
    const ui_lettering lettering = ui_lettering_of(face, word->size, 0.0F);
    const size_t length = strlen(word->text);
    ui_text_path(&on->target, &lettering, word->size * LINE, word->text, length, word->x, word->y);
    ui_draw_path(&on->target, ui_color_rgb(word->color, 1.0F));
    return ui_text_width(&lettering, word->text, length);
}

/**
 * @brief Turns the painted cover into the one the library reads, and begins the search.
 * @param on the cover
 */
static void begin(cover *on) {
    for (size_t pixel = 0U; pixel < (size_t)SIDE * (size_t)SIDE; pixel++) {
        uint8_t *bytes = &on->pixels[pixel * UI_PIXEL_BYTES];
        const uint8_t blue = bytes[0];
        bytes[0] = bytes[2];
        bytes[2] = blue;
    }
    const title_picture picture = {on->pixels, SIDE, SIDE};
    on->search = title_search_open(&on->text, &picture);
    CHECK(on->search != NULL, "no search");
}

/**
 * @brief Passes on a word as a reader would, with a box around its line.
 * @param on    the cover
 * @param word  the word
 * @param width its width in pixels
 * @param tall  height of the box as a share of its size, #TALL for all of its line
 * @return how many letters of the title were found so far
 */
static int read_word(cover *on, const painted_word *word, float width, float tall) {
    uint32_t text[TITLE_WORD] = {0U};
    uint32_t plain[TITLE_WORD] = {0U};
    int count = 0;
    int letters = 0;
    for (; word->read[count] != '\0'; count++) {
        text[count] = (uint32_t)word->read[count];
        if (is_plain(word->read[count])) {
            plain[letters++] = small(word->read[count]);
        }
    }
    const float left = word->x / (float)SIDE;
    const float right = (word->x + width) / (float)SIDE;
    const float middle = (word->y + word->size * LINE / 2.0F) / (float)SIDE;
    const float half = word->size * tall / 2.0F / (float)SIDE;
    const title_word found = {
        text, count, plain, letters, {left, middle - half, right, middle - half, right, middle + half, left, middle + half},
        1.0F};
    return title_search_add(on->search, &found);
}

/**
 * @brief Paints words, lets the library read them and compares.
 * @param title the title
 * @param words the words
 * @param count their number
 * @return the cover with its letters, which close_cover() releases
 */
static cover *searched(const char *title, const painted_word *words, int count) {
    enum { MOST = 4 };
    float widths[MOST] = {0.0F};
    cover *on = cover_of(title);
    for (int index = 0; index < count && index < MOST; index++) {
        widths[index] = paint(on, &words[index]);
    }
    begin(on);
    for (int index = 0; index < count && index < MOST; index++) {
        (void)read_word(on, &words[index], widths[index], TALL);
    }
    CHECK(title_search_finish(on->search, fonts, on->letters), "no memory");
    return on;
}

/**
 * @brief Releases a cover.
 * @param on the cover
 */
static void close_cover(cover *on) {
    title_search_close(on->search);
    ui_target_close(&on->target);
    free(on->pixels);
    free(on);
}

/**
 * @brief Whether the title is written on the cover as expected.
 * @param on       the cover
 * @param expected the title with the right capitals
 * @return false for another case of any letter
 */
static bool is_written(const cover *on, const char *expected) {
    bool same = true;
    for (int index = 0; index < on->text.length; index++) {
        same = same && on->letters[index].character == (uint32_t)expected[index];
    }
    return same;
}

/**
 * @brief Whether a letter has nearly a color.
 * @param letter the letter
 * @param color  the color as 0xRRGGBB
 * @return false when a channel differs by more than an eighth
 */
static bool has_color(const title_letter *letter, uint32_t color) {
    bool same = letter->colored;
    for (uint32_t shift = 0U; shift <= 16U; shift += 8U) {
        const int one = (int)(letter->color >> shift & UINT8_MAX);
        const int other = (int)(color >> shift & UINT8_MAX);
        same = same && abs(one - other) <= UINT8_MAX / 8;
    }
    return same;
}

/**
 * @brief A white word that is as wide as a cover allows.
 * @param text   the word
 * @param number number of its font
 * @return the word
 */
static painted_word wide_word(const char *text, int number) {
    const float size = 60.0F;
    const ui_lettering lettering = ui_lettering_of(book_asset_font(book_title_font(number)), size, 0.0F);
    return (painted_word){text, text, number, size * WIDE / ui_text_width(&lettering, text, strlen(text)), 30.0F, 140.0F, WHITE};
}

/** @brief Every title font is recognized on a cover that uses it. */
static void every_font_is_found_again(void) {
    for (int number = 1; number <= BOOK_TITLE_FONTS; number++) {
        const painted_word word = wide_word("Handgemacht", number);
        cover *on = searched("Handgemacht", &word, 1);
        CHECK(on->letters[0].font == number, "font %d is taken for %d", number, on->letters[0].font);
        close_cover(on);
    }
}

/**
 * @brief Opens the title fonts.
 * @param assets folder with the fonts
 * @param absent number of the font that stays away, or 0
 * @return the fonts, which title_fonts_close() releases
 */
static title_fonts *open_fonts(const char *assets, int absent) {
    title_fonts *opened = title_fonts_open();
    CHECK(opened != NULL, "no memory for the fonts");
    for (int number = 1; number <= BOOK_TITLE_FONTS; number++) {
        if (number == absent) {
            continue;
        }
        size_t size = 0U;
        const char *name = book_asset_file(book_title_font(number));
        unsigned char *bytes = read_file(assets, name, &size);
        const title_kind kind = book_title_is_script(number) ? TITLE_KIND_SCRIPT : TITLE_KIND_USUAL;
        CHECK(title_fonts_add(opened, number, bytes, size, kind, book_title_is_guide(number)), "%s was refused", name);
        free(bytes);
    }
    return opened;
}

/**
 * @brief Whether a title font gives all letters the same width.
 * @param number its number
 * @return true for the letters of a typewriter, which differ a little where they are worn
 */
static bool is_even(int number) {
    const ui_font *face = book_asset_font(book_title_font(number));
    const ui_lettering lettering = ui_lettering_of(face, 60.0F, 0.0F);
    return ui_text_width(&lettering, "iiii", 4U) >= 0.8F * ui_text_width(&lettering, "mmmm", 4U);
}

/**
 * @brief Lettering of a typewriter gets such a font although the cover uses one the library lacks, and other lettering never
 * does.
 * @param assets folder with the fonts
 */
static void equal_widths_tell_a_typewriter(const char *assets) {
    static const int numbers[] = {16, 18, 54, 75, 80, 8, 13, 17, 21, 23, 34, 44, 52, 64};
    title_fonts *all = fonts;
    for (int index = 0; index < UI_COUNT(numbers); index++) {
        fonts = open_fonts(assets, numbers[index]);
        const painted_word word = wide_word("Netzpolitik", numbers[index]);
        cover *on = searched("Netzpolitik", &word, 1);
        const int found = on->letters[0].font;
        CHECK(found > 0 && is_even(found) == is_even(numbers[index]), "font %d without itself becomes %d", numbers[index], found);
        close_cover(on);
        title_fonts_close(fonts);
    }
    fonts = all;
}

/**
 * @brief Lets the library read a word whose letters all stand equally far apart, whatever their font is.
 * @param text   the word, which is the title as well
 * @param read   what the reader makes of it
 * @param number number of the font
 * @param pitch  distance of the middles of two letters in pixels
 * @return the cover with its letters, which close_cover() releases
 */
static cover *searched_row(const char *text, const char *read, int number, float pitch) {
    const float size = 60.0F;
    const float left = 20.0F;
    const float top = 160.0F;
    const ui_lettering lettering = ui_lettering_of(book_asset_font(book_title_font(number)), size, 0.0F);
    const int length = (int)strlen(text);
    cover *on = cover_of(text);
    for (int index = 0; index < length; index++) {
        const char letter[] = {read[index], '\0'};
        const float beside = (pitch - ui_text_width(&lettering, letter, 1U)) / 2.0F;
        (void)paint(on, &(painted_word){letter, "", number, size, left + (float)index * pitch + beside, top, WHITE});
    }
    begin(on);
    (void)read_word(on, &(painted_word){text, read, number, size, left, top, WHITE}, (float)length * pitch, TALL);
    CHECK(title_search_finish(on->search, fonts, on->letters), "no memory");
    return on;
}

/** @brief Letters that all stand equally far apart get the font of a typewriter, although their shapes are those of other fonts.
 */
static void an_even_row_tells_a_typewriter(void) {
    static const int numbers[] = {1, 5, 46, 59, 78};
    static const float pitches[] = {44.0F, 32.0F, 32.0F, 44.0F, 44.0F};
    for (int index = 0; index < UI_COUNT(numbers); index++) {
        cover *on = searched_row("Netzpolitik", "Netzpolitik", numbers[index], pitches[index]);
        const int found = on->letters[0].font;
        CHECK(found > 0 && is_even(found), "font %d in an even row becomes %d", numbers[index], found);
        close_cover(on);
    }
}

/** @brief Words with fonts of their own keep them, and words of the same font share it. */
static void every_word_has_its_font(void) {
    const painted_word words[] = {{"LOGBUCH", "LOGBUCH", TYPEWRITER, 70.0F, 30.0F, 60.0F, WHITE},
                                  {"Netzpolitik", "Netzpolitik", HEAVY, 60.0F, 30.0F, 220.0F, WHITE}};
    cover *on = searched("Logbuch:Netzpolitik", words, UI_COUNT(words));
    CHECK(on->letters[0].font == TYPEWRITER && on->letters[8].font == HEAVY, "%d and %d", on->letters[0].font,
          on->letters[8].font);
    CHECK(is_written(on, "LOGBUCH:Netzpolitik"), "another case");
    close_cover(on);
}

/** @brief The colors of a word that changes its color are those of its letters. */
static void colors_change_within_a_word(void) {
    painted_word parts[] = {{"Apfel", "", HEAVY, 70.0F, 30.0F, 160.0F, YELLOW}, {"funk", "", HEAVY, 70.0F, 0.0F, 160.0F, CYAN}};
    const painted_word whole = {"Apfelfunk", "Apfelfunk", HEAVY, 70.0F, 30.0F, 160.0F, WHITE};
    cover *on = cover_of("Apfelfunk");
    parts[1].x = parts[0].x + paint(on, &parts[0]);
    const float width = parts[1].x - parts[0].x + paint(on, &parts[1]);
    begin(on);
    CHECK(read_word(on, &whole, width, TALL) == (int)strlen(whole.text), "it was not found");
    CHECK(title_search_finish(on->search, fonts, on->letters), "no memory");
    for (int index = 0; index < on->text.length; index++) {
        const uint32_t color = index < (int)strlen(parts[0].text) ? YELLOW : CYAN;
        CHECK(has_color(&on->letters[index], color), "letter %d has %06X", index, on->letters[index].color);
        CHECK(on->letters[index].font == HEAVY, "letter %d has font %d", index, on->letters[index].font);
    }
    close_cover(on);
}

/** @brief A reader may miss the first letter of a word. The rest is found, and the letter gets the color of the one beside it. */
static void a_missed_letter_follows_its_neighbor(void) {
    const painted_word front = {"IN", "", HEAVY, 60.0F, 30.0F, 160.0F, YELLOW};
    painted_word back = {"KORREKT", "", HEAVY, 60.0F, 0.0F, 160.0F, WHITE};
    painted_word seen = {"", "NKORREKT!", HEAVY, 60.0F, 0.0F, 160.0F, WHITE};
    const ui_lettering lettering = ui_lettering_of(book_asset_font(book_title_font(HEAVY)), front.size, 0.0F);
    // The largest word has another color, which a letter without a neighbor would get
    const painted_word above = {"Falsch", "Falsch", HEAVY, 90.0F, 30.0F, 20.0F, CYAN};
    cover *on = cover_of("Falsch Inkorrekt");
    const int start = (int)strlen(above.text) + 1;
    const float wide = paint(on, &above);
    back.x = front.x + paint(on, &front);
    seen.x = front.x + ui_text_width(&lettering, front.text, 1U);
    const float width = back.x + paint(on, &back) - seen.x;
    begin(on);
    (void)read_word(on, &above, wide, TALL);
    (void)read_word(on, &seen, width, TALL);
    CHECK(title_search_finish(on->search, fonts, on->letters), "no memory");
    CHECK(is_written(on, "Falsch INKORREKT"), "another case");
    for (int index = start; index < on->text.length; index++) {
        const uint32_t color = index < start + (int)strlen(front.text) ? YELLOW : WHITE;
        CHECK(has_color(&on->letters[index], color), "letter %d has %06X", index, on->letters[index].color);
        CHECK(on->letters[index].font == HEAVY, "letter %d has font %d", index, on->letters[index].font);
    }
    close_cover(on);
}

/** @brief Letters that touch a picture of their own color are found nevertheless. */
static void letters_are_cut_off_from_a_picture(void) {
    const painted_word word = wide_word("KERNOBST", NARROWEST);
    // The box around the letters ends with them, where the picture begins
    const float tall = 0.66F;
    const float foot = word.y + word.size * (LINE + tall) / 2.0F;
    cover *on = cover_of("Kernobst");
    const float width = paint(on, &word);
    ui_draw_rect(&on->target, (ui_rect){0.0F, foot, (float)SIDE, (float)SIDE - foot}, ui_color_rgb(WHITE, 1.0F));
    begin(on);
    (void)read_word(on, &word, width, tall);
    CHECK(title_search_finish(on->search, fonts, on->letters), "no memory");
    CHECK(on->letters[0].font == NARROWEST, "font %d", on->letters[0].font);
    CHECK(has_color(&on->letters[0], WHITE), "%06X", on->letters[0].color);
    close_cover(on);
}

/** @brief A short word says too little to decide the font of a long title. */
static void a_short_word_decides_no_font(void) {
    const painted_word word = {"du", "du", HEAVY, 60.0F, 40.0F, 160.0F, WHITE};
    cover *on = searched("Was hast du gesagt", &word, 1);
    CHECK(on->letters[0].font == 0 && on->letters[9].font == 0, "font %d and %d", on->letters[0].font, on->letters[9].font);
    CHECK(has_color(&on->letters[9], WHITE), "%06X", on->letters[9].color);
    close_cover(on);
}

/** @brief A large word without a color does not keep the color of a smaller one from the rest of the title. */
static void a_word_without_a_color_leaves_it_to_others(void) {
    // Letters of another word say where this one stands, and too little to tell its color
    const painted_word words[] = {{"ILLILLI", "Gebannt", HEAVY, 80.0F, 20.0F, 40.0F, WHITE},
                                  {"du", "du", HEAVY, 60.0F, 40.0F, 260.0F, YELLOW}};
    cover *on = searched("Gebannt hast du gesagt", words, UI_COUNT(words));
    for (int index = 0; index < on->text.length; index++) {
        CHECK(has_color(&on->letters[index], YELLOW), "letter %d has %06X", index, on->letters[index].color);
    }
    close_cover(on);
}

/** @brief A word that rises is straightened before it is compared, although the box around it does not rise. */
static void a_rising_word_is_straightened(void) {
    const painted_word word = {"KERNOBST", "KERNOBST", NARROWEST, 110.0F, 90.0F, 160.0F, YELLOW};
    const float middle = (float)SIDE / 2.0F;
    cover *on = cover_of("Kernobst");
    plutovg_canvas_save(on->target.canvas);
    ui_draw_turned(&on->target, middle, middle, -7.0F);
    const float width = paint(on, &word);
    plutovg_canvas_restore(on->target.canvas);
    begin(on);
    (void)read_word(on, &word, width, TALL);
    CHECK(title_search_finish(on->search, fonts, on->letters), "no memory");
    CHECK(on->letters[0].font == NARROWEST, "font %d", on->letters[0].font);
    CHECK(has_color(&on->letters[0], YELLOW), "%06X", on->letters[0].color);
    close_cover(on);
}

/** @brief A misread word is found, its letters stay those of the title, and only their case follows the cover. */
static void a_misread_word_keeps_the_letters_of_the_title(void) {
    const painted_word word = {"RAUMZEIT", "RAUM2EIT", NARROW, 90.0F, 40.0F, 160.0F, YELLOW};
    cover *on = searched("Raumzeit", &word, 1);
    CHECK(is_written(on, "RAUMZEIT"), "another case");
    CHECK(on->letters[0].font == NARROW, "font %d", on->letters[0].font);
    CHECK(has_color(&on->letters[0], YELLOW), "%06X", on->letters[0].color);
    close_cover(on);
}

/** @brief The reader decides the case where the shape hardly tells it, although it saw a sign before the word. */
static void the_reader_tells_the_case(void) {
    const painted_word word = {"COCO", "#coco", HEAVY, 90.0F, 40.0F, 160.0F, WHITE};
    cover *on = searched("Coco", &word, 1);
    CHECK(is_written(on, "coco"), "another case");
    close_cover(on);
}

/** @brief A word whose font the library lacks is written as the cover has it all the same. */
static void a_word_without_a_font_keeps_its_case(void) {
    // Slanted letters in an even row are like no font
    cover *on = searched_row("Bericht.de", "BERICHT.de", SLANTED_SERIF, 36.0F);
    CHECK(on->letters[0].font == 0, "font %d", on->letters[0].font);
    CHECK(is_written(on, "BERICHT.de"), "another case");
    close_cover(on);
}

/** @brief Letters nobody could read look like the ones that were found. */
static void a_missing_word_follows_the_others(void) {
    const painted_word word = {"GESCHICHTEN", "GESCHICHTEN", SLANTED, 50.0F, 40.0F, 160.0F, CYAN};
    cover *on = searched("Geschichten aus", &word, 1);
    const title_letter *last = &on->letters[on->text.length - 1];
    CHECK(is_written(on, "GESCHICHTEN AUS"), "another case");
    CHECK(last->font == SLANTED && has_color(last, CYAN), "font %d, %06X", last->font, last->color);
    close_cover(on);
}

/** @brief A cover without the title, or with other shapes where it was read, decides nothing. */
static void other_shapes_decide_nothing(void) {
    const painted_word foreign = {"Kaffee", "Kaffee", HEAVY, 60.0F, 40.0F, 160.0F, WHITE};
    cover *on = searched("Raumzeit", &foreign, 1);
    CHECK(on->letters[0].font == 0 && !on->letters[0].colored, "font %d", on->letters[0].font);
    CHECK(is_written(on, "Raumzeit"), "another case");
    close_cover(on);
    const painted_word shapes = {"%&%&%&%&", "Raumzeit", HEAVY, 60.0F, 40.0F, 160.0F, WHITE};
    on = searched("Raumzeit", &shapes, 1);
    CHECK(on->letters[0].font == 0, "font %d", on->letters[0].font);
    CHECK(is_written(on, "Raumzeit"), "another case");
    close_cover(on);
}

/** @brief A word with the place it has. */
typedef struct {
    const char *read; /**< @brief The word as it was read. */
    int from;         /**< @brief Its first character, or -1 when it is not in the title. */
    int behind;       /**< @brief The place behind its last one. */
} placed_word;

/** @brief Where words lie in a title, although letters were misread. */
static void words_are_placed(void) {
    const placed_word words[] = {{"geschichten", 0, 11}, {"gesch1chte", 20, 30}, {"aus", 12, 15},
                                 {"der", 16, 19},        {"d0r", -1, -1},        {"kaffee", -1, -1},
                                 {"e", -1, -1},          {"geschichtem", 0, 11}, {"ges", -1, -1}};
    cover *on = cover_of("Geschichten aus der Geschichte");
    for (int index = 0; index < UI_COUNT(words); index++) {
        uint32_t plain[TITLE_WORD] = {0U};
        const int length = (int)strlen(words[index].read);
        for (int letter = 0; letter < length; letter++) {
            plain[letter] = (uint32_t)words[index].read[letter];
        }
        const title_word word = {.plain = plain, .plain_length = length};
        int from = -1;
        int behind = -1;
        const float cost = title_place(&on->text, &word, &from, &behind);
        if (words[index].from < 0) {
            CHECK(cost < 0.0F, "%s: %d to %d for %g", words[index].read, from, behind, (double)cost);
        } else {
            CHECK(cost >= 0.0F && from == words[index].from && behind == words[index].behind, "%s: %d to %d for %g",
                  words[index].read, from, behind, (double)cost);
        }
    }
    close_cover(on);
}

/** @brief Sizes and numbers nobody can have are refused. */
static void impossible_searches_are_refused(void) {
    cover *on = cover_of("Raumzeit");
    title_picture picture = {on->pixels, 0, SIDE};
    CHECK(title_search_open(&on->text, &picture) == NULL, "a cover without a width");
    picture = (title_picture){NULL, SIDE, SIDE};
    CHECK(title_search_open(&on->text, &picture) == NULL, "a cover without pixels");
    CHECK(!title_fonts_add(fonts, 0, on->pixels, 1U, TITLE_KIND_USUAL, false), "a font without a number");
    CHECK(!title_fonts_add(fonts, 1, on->pixels, 1U, TITLE_KIND_USUAL, false), "a number that is taken");
    CHECK(!title_fonts_add(fonts, TITLE_FONTS, on->pixels, 16U, TITLE_KIND_USUAL, false), "no font at all");
    close_cover(on);
}

void test_search(const char *assets) {
    fonts = open_fonts(assets, 0);
    words_are_placed();
    impossible_searches_are_refused();
    every_font_is_found_again();
    equal_widths_tell_a_typewriter(assets);
    an_even_row_tells_a_typewriter();
    every_word_has_its_font();
    colors_change_within_a_word();
    a_missed_letter_follows_its_neighbor();
    letters_are_cut_off_from_a_picture();
    a_short_word_decides_no_font();
    a_word_without_a_color_leaves_it_to_others();
    a_rising_word_is_straightened();
    a_misread_word_keeps_the_letters_of_the_title();
    the_reader_tells_the_case();
    a_word_without_a_font_keeps_its_case();
    a_missing_word_follows_the_others();
    other_shapes_decide_nothing();
    title_fonts_close(fonts);
    fonts = NULL;
}
