/**
 * @file test-text.c
 * @brief Letterings that stand in for another one, and lines that are too narrow.
 */
#include "check.h"
#include <kit/text.h>
#include <string.h>

/** @brief A word both fonts have. */
static const char WORD[] = "Hamburg";
/** @brief A letter only the usual font has. */
static const char LETTER[] = "\xD0\x96";

/**
 * @brief A line narrower than a letter still takes one, so no part of a text is lost and every block ends.
 * @param lettering any lettering
 */
static void a_narrow_line_takes_a_letter(const ui_lettering *lettering) {
    const int most = 100;
    const int lines = ui_text_block(NULL, lettering, 0.0F, WORD, (ui_rect){0.0F, 0.0F, 0.1F, 0.0F}, false, most);
    CHECK(lines == (int)strlen(WORD), "%d lines", lines);
}

/** @brief A file that could not be read is no font. */
static void an_empty_file_is_no_font(void) {
    CHECK(ui_font_open(NULL, 0U) == NULL, "nothing became a font");
    CHECK(ui_font_open((const uint8_t *)WORD, 0U) == NULL, "an empty file became a font");
}

void test_text(const char *assets) {
    an_empty_file_is_no_font();
    ui_font *usual_font = open_font(assets, "inter.ttf");
    ui_font *narrow_font = open_font(assets, "narrow.ttf");
    ui_font *wide_font = open_font(assets, "archivo-black.ttf");
    const ui_lettering usual = ui_lettering_of(usual_font, 20.0F, 0.0F);
    const ui_lettering narrow = ui_lettering_instead(narrow_font, &usual);
    const float before = ui_text_width(&narrow, WORD, strlen(WORD));
    const float difference = ui_text_capital(&narrow) - ui_text_capital(&usual);
    CHECK(difference < 0.01F && difference > -0.01F, "capitals differ by %g points", (double)difference);
    const float letter = ui_text_width(&usual, LETTER, strlen(LETTER));
    CHECK(letter > 0.0F && ui_text_width(&narrow, LETTER, strlen(LETTER)) == letter * narrow.size / usual.size,
          "a missing letter does not come from the usual font");
    // Nothing may be remembered between two letterings, or a second view would change the first one
    const ui_lettering wide = ui_lettering_instead(wide_font, &usual);
    CHECK(ui_text_width(&wide, WORD, strlen(WORD)) > before, "the wide font is not wider");
    CHECK(ui_text_width(&narrow, WORD, strlen(WORD)) == before, "a second lettering changed the first one");
    a_narrow_line_takes_a_letter(&usual);
    ui_font_close(wide_font);
    ui_font_close(narrow_font);
    ui_font_close(usual_font);
}
