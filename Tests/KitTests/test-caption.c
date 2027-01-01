/**
 * @file test-caption.c
 * @brief Words and signs printed on the metal.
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
 * @brief Paints a caption.
 * @param view the view
 * @return pixels in a row
 */
static int painted(const ui_view *view) {
    CHECK(ui_view_paint(view, CONTROL_CAPTION_PRINT, SCALE, (uint8_t *)pixels), "a caption was not painted");
    return ui_pixels_of(part_of(view).place.w, SCALE);
}

/**
 * @brief How much of a row of the last picture is printed.
 * @param wide pixels in a row
 * @param row  the row
 * @return the sum of the opacities
 */
static uint32_t print_in(int wide, int row) {
    uint32_t sum = 0U;
    for (int column = 0; column < wide; column++) {
        sum += pixels[(size_t)row * (size_t)wide + (size_t)column] >> 24U;
    }
    return sum;
}

/**
 * @brief The letters stand on their line, and the caption has an odd width so that it fits below a key.
 * @param font any font
 */
static void a_word_stands_on_its_line(const ui_font *font) {
    const control_caption state = {.font = font, .text = "HILFE"};
    ui_view *const view = ui_view_open(control_caption_kind(), NULL);
    CHECK(ui_view_update(view, &state, NOW), "a word was refused");
    const float width = part_of(view).place.w;
    CHECK(fabsf(fmodf(width, 2.0F) - 1.0F) < 1e-6F && width > 20.0F && width < 50.0F, "it is %g wide", (double)width);
    const int wide = painted(view);
    const int base = (int)(CONTROL_CAPTION_BASE * SCALE);
    CHECK(print_in(wide, base - 1) > 400U, "nothing stands on the line");
    CHECK(print_in(wide, base + 1) == 0U && print_in(wide, 4) == 0U, "something is outside of the capital letters");
    ui_view_close(view);
}

/**
 * @brief The print follows the metal.
 * @param font any font
 */
static void the_print_follows_the_metal(const ui_font *font) {
    const uint32_t expected[] = {0xFFE9EBECU, 0xFFE2E4E5U, 0xFFC8CACCU};
    control_caption state = {.font = font, .text = "I"};
    ui_view *const view = ui_view_open(control_caption_kind(), NULL);
    uint32_t last = UI_PICTURE_NONE;
    for (int metal = CONTROL_LIGHT; metal <= CONTROL_DARK; metal++) {
        state.metal = (control_metal)metal;
        CHECK(ui_view_update(view, &state, NOW) && part_of(view).picture != last, "metal %d changed nothing", metal);
        last = part_of(view).picture;
        const int wide = painted(view);
        const uint32_t middle = pixels[(size_t)15 * (size_t)wide + (size_t)(wide / 2)];
        CHECK(middle == expected[metal], "0x%08X on metal %d", (unsigned)middle, metal);
    }
    CHECK(ui_view_update(view, &state, NOW) && part_of(view).picture == last, "the same caption was painted again");
    ui_view_close(view);
}

/** @brief A plus and a minus need no font, and a plus is as high as it is wide. */
static void signs_need_no_font(void) {
    control_caption state = {.sign = CONTROL_MINUS_SIGN};
    ui_view *const view = ui_view_open(control_caption_kind(), NULL);
    CHECK(ui_view_update(view, &state, NOW), "a minus was refused");
    int wide = painted(view);
    CHECK(wide == 14 && print_in(wide, 14) == 12U * 255U && print_in(wide, 9) == 0U, "a minus is %d wide", wide);
    state.sign = CONTROL_PLUS_SIGN;
    CHECK(ui_view_update(view, &state, NOW), "a plus was refused");
    wide = painted(view);
    CHECK(print_in(wide, 9) == 2U * 255U && print_in(wide, 20) == 2U * 255U && print_in(wide, 21) == 0U, "a plus is not even");
    ui_view_close(view);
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
    (void)painted(view);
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
    a_word_stands_on_its_line(font);
    the_print_follows_the_metal(font);
    signs_need_no_font();
    a_text_is_copied(font);
    nothing_to_print_is_refused(font);
    ui_font_close(font);
}
