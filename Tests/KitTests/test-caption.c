/**
 * @file test-caption.c
 * @brief The text of a caption, which is a copy of its own, and captions with nothing to print.
 */
#include "check.h"
#include <controls/caption.h>
#include <math.h>
#include <string.h>

/** @brief Pixels per point in these tests. */
#define SCALE 2.0F
/** @brief Pixels in a picture of these tests at most, enough for the longest caption. */
#define PIXELS 80000
/** @brief Any time, because nothing here moves. */
#define NOW 100.0

/** @brief Memory of a picture. Only one thread runs these tests. */
static uint32_t pixels[PIXELS];

/**
 * @brief The part of a caption.
 * @param view the view
 * @return the part
 */
static ui_part part_of(const ui_view *view) {
    int count = 0;
    const ui_part *const parts = ui_view_parts(view, &count);
    CHECK(count == 1 && parts[0].name == CONTROL_CAPTION_PRINT, "%d parts", count);
    return parts[0];
}

/**
 * @brief The text belongs to the host again after an update, and one that is too long ends early.
 * @param font any font
 */
static void a_text_is_copied(const ui_font *font) {
    char text[2 * CONTROL_CAPTION_BYTES];
    memset(text, 'M', sizeof text);
    text[sizeof text - 1U] = '\0';
    control_caption state = {.font = font, .text = text};
    ui_view *const view = ui_view_open(control_caption_kind(), NULL);
    CHECK(ui_view_update(view, &state, NOW), "a long text was refused");
    text[CONTROL_CAPTION_BYTES - 2] = '\0';
    const float cut = part_of(view).place.w;
    CHECK(ui_view_update(view, &state, NOW) && fabsf(part_of(view).place.w - cut) < 1e-6F, "it is %g wide", (double)cut);
    memset(text, 'I', 4U);
    text[4] = '\0';
    CHECK(ui_view_paint(view, CONTROL_CAPTION_PRINT, SCALE, (uint8_t *)pixels), "a caption was not painted");
    CHECK(part_of(view).place.w > 100.0F, "the caption changed with the memory of the host");
    ui_view_close(view);
}

/**
 * @brief A caption with nothing to print is refused, and the last one stays.
 * @param font any font
 */
static void nothing_to_print_is_refused(const ui_font *font) {
    const control_caption good = {.font = font, .text = "OK"};
    control_caption wrong[] = {good, good, good, good};
    wrong[0].text = " ";
    wrong[1].text = NULL;
    wrong[2].font = NULL;
    memset(&wrong[3].sign, 0x11, sizeof wrong[3].sign);
    ui_view *const view = ui_view_open(control_caption_kind(), NULL);
    CHECK(ui_view_update(view, &good, NOW), "a word was refused");
    const uint32_t picture = part_of(view).picture;
    for (int index = 0; index < 4; index++) {
        CHECK(!ui_view_update(view, &wrong[index], NOW), "caption %d was shown", index);
    }
    CHECK(part_of(view).picture == picture, "the last caption is gone");
    ui_view_close(view);
}

void test_caption(const char *assets) {
    ui_font *const font = open_font(assets, "inter.ttf");
    a_text_is_copied(font);
    nothing_to_print_is_refused(font);
    ui_font_close(font);
}
