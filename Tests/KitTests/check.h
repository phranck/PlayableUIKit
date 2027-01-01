/**
 * @file check.h
 * @brief The little the tests of the kit need: a claim that is counted and reported, and the list of all tests.
 *
 * It is plain C, because these tests have to run wherever a compiler is, without a test framework.
 */
#ifndef CHECK_H
#define CHECK_H

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <ui/font.h>
#include <ui/view.h>

/** @brief Number of claims that did not hold. `main.c` defines it, and one thread changes it. */
extern int failures;

/** @brief Claims something. The rest of the arguments says in the manner of printf() what was found instead. */
#define CHECK(claim, ...)                                                                                                        \
    do {                                                                                                                         \
        if (!(claim)) {                                                                                                          \
            failures++;                                                                                                          \
            (void)fprintf(stderr, "%s:%d: error: %s: not " #claim ". ", __FILE__, __LINE__, __func__);                           \
            (void)fprintf(stderr, __VA_ARGS__);                                                                                  \
            (void)fputc('\n', stderr);                                                                                           \
        }                                                                                                                        \
    } while (false)

/**
 * @brief Reads a file as a whole.
 * @param folder the folder
 * @param name   name of the file in it
 * @param size   receives the number of bytes
 * @return the bytes, which free() releases. A missing file ends the tests
 */
unsigned char *read_file(const char *folder, const char *name, size_t *size);

/**
 * @brief Opens a font of the books.
 * @param assets folder with the fonts
 * @param name   name of its file
 * @return the font, which ui_font_close() releases
 */
ui_font *open_font(const char *assets, const char *name);

/**
 * @brief A part of a view.
 * @param view the view
 * @param name name of the part
 * @return the part, all 0 when it is not there
 */
ui_part part_named(const ui_view *view, uint32_t name);

/**
 * @brief A part of a component that is a member of another one.
 * @param view   the view
 * @param member number of the member
 * @param name   name of the part in the member
 * @return the part, all 0 when it is not there
 */
ui_part member_part(const ui_view *view, uint32_t member, uint32_t name);

/**
 * @brief The first part of a member.
 * @param view   the view
 * @param member number of the member
 * @return the part, all 0 when the member is not there
 */
ui_part first_part(const ui_view *view, uint32_t member);

/** @brief Tests of sizes, places at their limits, and pictures. */
void test_draw(void);

/**
 * @brief Tests of text.
 * @param assets folder with the fonts
 */
void test_text(const char *assets);

/** @brief Tests of the exchange with a host. */
void test_view(void);

/** @brief Tests of components that consist of others. */
void test_members(void);

/**
 * @brief Loads the assets of the books and a cover, and paints every book.
 * @param assets folder with fonts and textures
 */
void test_pixels(const char *assets);

/** @brief Tests of buttons without room. They use the assets test_pixels() has loaded. */
void test_books(void);

/** @brief Tests of the parts of a title. They use the assets test_pixels() has loaded. */
void test_titles(void);

/**
 * @brief Tests of the search for the look of a title on its cover. They use the assets test_pixels() has loaded.
 * @param assets folder with the fonts
 */
void test_search(const char *assets);

/** @brief Tests of the table of the letters of the displays. */
void test_letters(void);

/** @brief Tests of a display with its texts. */
void test_display(void);

/** @brief Tests of what the glass of a display and its lattice refuse. */
void test_glass(void);

/** @brief Tests of a finished display with texts. */
void test_screen(void);

/** @brief Tests of a list in a display. */
void test_list(void);

/** @brief Tests of a lamp. */
void test_lamp(void);

/** @brief Tests of a key. */
void test_key(void);

/** @brief Tests of tiles and flat keys. */
void test_tile(void);

/** @brief Tests of pictures of the host. */
void test_picture(void);

/** @brief Tests of a fader. */
void test_fader(void);

/** @brief Tests of a scroll bar. */
void test_scroll_bar(void);

/** @brief Tests of an area without a picture. */
void test_area(void);

/** @brief Tests of a plate and of a recess in it. */
void test_plate(void);

/**
 * @brief Tests of a caption.
 * @param assets folder with the fonts
 */
void test_caption(const char *assets);

/**
 * @brief Tests of a label and of a sign.
 * @param assets folder with the fonts
 */
void test_label(const char *assets);

/**
 * @brief Tests of a finished key.
 * @param assets folder with the fonts
 */
void test_compound_key(const char *assets);

/**
 * @brief Tests of a block of keys in a field.
 * @param assets folder with the fonts
 */
void test_block(const char *assets);

/**
 * @brief Tests of a way to another page.
 * @param assets folder with the fonts
 */
void test_way(const char *assets);

/**
 * @brief Tests of a line somebody writes.
 * @param assets folder with the fonts
 */
void test_writing(const char *assets);

/**
 * @brief Tests of a longer text with links.
 * @param assets folder with the fonts
 */
void test_prose(const char *assets);

/**
 * @brief Tests of a form.
 * @param assets folder with the fonts
 */
void test_form(const char *assets);

/**
 * @brief Tests of a field with several items.
 * @param assets folder with the fonts
 */
void test_field(const char *assets);

/**
 * @brief Tests of an alert and of a panel.
 * @param assets folder with the fonts
 */
void test_alert(const char *assets);

/** @brief Tests of the head of a page. */
void test_page_head(void);

/**
 * @brief Tests of a module of a display, a key and a fader.
 * @param assets folder with the fonts
 */
void test_module(const char *assets);

/** @brief Tests of a cover and of its initial. */
void test_cover(void);

/** @brief Tests of plates of a player nobody can arrange. */
void test_arrangement(void);

/** @brief Tests of chapter boundaries and the progress of playback. */
void test_progress(void);

/**
 * @brief Shows, paints and operates every component in every state.
 * @param assets folder with the fonts
 */
void test_examples(const char *assets);

#endif
