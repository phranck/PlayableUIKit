/**
 * @file test-prose.c
 * @brief A longer text: its paragraphs, its links, and what a press on one means.
 */
#include "check.h"
#include <controls/prose.h>
#include <math.h>

/** @brief Any time, because nothing here moves. */
#define NOW 100.0
/** @brief Height of a line in these tests in points. */
#define LINE 23.0F
/** @brief Room between two paragraphs. */
#define GAP 12.0F
/** @brief How much two places may differ, in points. */
#define EXACT 0.001F
/** @brief Red of a pixel without its opacity. */
#define RED_BITS 16U

/** @brief The text of these tests. Its link is wider than half of the text. */
static const char TEXT[] = "Alles ist Podcast.\nMehr steht auf playable.at im Netz.";
/** @brief The link in it. */
static const control_prose_link LINK = {34U, 11U};

/**
 * @brief The text with its link.
 * @param font  any font
 * @param width room for a line
 * @return its state
 */
static control_prose text_of(const ui_font *font, float width) {
    return (control_prose){.type = {.font = font, .size = 16.0F, .line = LINE},
                           .text = TEXT,
                           .width = width,
                           .gap = GAP,
                           .links = &LINK,
                           .link_count = 1};
}

/**
 * @brief Finds a part.
 * @param view the text
 * @param name name of the part
 * @return the part, all 0 when it is not there
 */
static ui_part part_of(const ui_view *view, uint32_t name) {
    int count = 0;
    const ui_part *const parts = ui_view_parts(view, &count);
    for (int index = 0; index < count; index++) {
        if (parts[index].name == name) {
            return parts[index];
        }
    }
    return (ui_part){0};
}

/**
 * @brief A wide text has a line for each paragraph, and the link lies on the second one.
 * @param font any font
 */
static void paragraphs_stand_apart(const ui_font *font) {
    ui_view *const view = ui_view_open(control_prose_kind(), NULL);
    const control_prose state = text_of(font, 600.0F);
    CHECK(ui_view_update(view, &state, NOW), "a text was refused");
    CHECK(fabsf(control_prose_height(&state) - 58.0F) < EXACT, "it is %g high", (double)control_prose_height(&state));
    const ui_part second = part_of(view, CONTROL_PROSE_PARAGRAPH + 1);
    CHECK(fabsf(second.place.y - 35.0F) < EXACT && fabsf(second.place.h - LINE) < EXACT, "the second begins at %g",
          (double)second.place.y);
    CHECK(second.aid.role == UI_AID_TEXT, "aids do not read it");
    const ui_part link = part_of(view, CONTROL_PROSE_LINK);
    CHECK(link.aid.role == UI_AID_LINK && fabsf(link.place.y - 35.0F) < EXACT, "the link lies at %g", (double)link.place.y);
    CHECK(link.place.x > 80.0F && link.place.w > 60.0F && link.place.w < 100.0F, "it is %g wide", (double)link.place.w);
    const uint32_t before = second.picture;
    CHECK(ui_view_update(view, &state, NOW) && part_of(view, CONTROL_PROSE_PARAGRAPH + 1).picture == before,
          "the same text looks different");
    ui_view_close(view);
}

/**
 * @brief In a narrow text a link goes on in the next line, and only its first piece is for aids.
 * @param font any font
 */
static void a_link_goes_on_in_the_next_line(const ui_font *font) {
    static const control_prose_link whole = {19U, 34U};
    ui_view *const view = ui_view_open(control_prose_kind(), NULL);
    control_prose state = text_of(font, 160.0F);
    state.links = &whole;
    CHECK(ui_view_update(view, &state, NOW), "a narrow text was refused");
    const ui_part first = part_of(view, CONTROL_PROSE_LINK);
    const ui_part second = part_of(view, CONTROL_PROSE_LINK + 1);
    CHECK(first.place.w > 0.0F && second.place.w > 0.0F, "it has one piece");
    CHECK(second.place.x < EXACT && fabsf(second.place.y - first.place.y - LINE) < EXACT, "it goes on at %g",
          (double)second.place.y);
    CHECK(first.aid.role == UI_AID_LINK && second.aid.role == UI_AID_NONE, "aids find it twice");
    CHECK(part_of(view, CONTROL_PROSE_PARAGRAPH + 1).place.h > LINE + EXACT, "the paragraph has one line");
    ui_view_close(view);
}

/**
 * @brief A link answers when it is lifted where it began, or when an aid chooses it.
 * @param font any font
 */
static void a_link_can_be_followed(const ui_font *font) {
    ui_view *const view = ui_view_open(control_prose_kind(), NULL);
    const control_prose state = text_of(font, 600.0F);
    CHECK(ui_view_update(view, &state, NOW), "a text was refused");
    const ui_rect place = part_of(view, CONTROL_PROSE_LINK).place;
    ui_press press = {.step = UI_PRESS_DOWN, .x = place.x + 5.0F, .y = place.y + 5.0F, .time = NOW};
    CHECK(ui_view_press(view, &press).name == UI_ACTION_NONE, "it answers too early");
    press.step = UI_PRESS_UP;
    const ui_action action = ui_view_press(view, &press);
    CHECK(action.name == CONTROL_PROSE_FOLLOWED && action.value < EXACT, "it answers with %u", (unsigned)action.name);
    press.step = UI_PRESS_DOWN;
    (void)ui_view_press(view, &press);
    press.step = UI_PRESS_UP;
    press.y = 5.0F;
    CHECK(ui_view_press(view, &press).name == UI_ACTION_NONE, "it answers beside itself");
    press = (ui_press){.step = UI_PRESS_CHOSEN, .part = CONTROL_PROSE_LINK, .time = NOW};
    CHECK(ui_view_press(view, &press).name == CONTROL_PROSE_FOLLOWED, "an aid cannot choose it");
    ui_view_close(view);
}

/**
 * @brief A link has a red line below it, and the words beside it have none.
 * @param font any font
 */
static void a_link_is_underlined(const ui_font *font) {
    static uint32_t pixels[600 * 23];
    ui_view *const view = ui_view_open(control_prose_kind(), NULL);
    const control_prose state = text_of(font, 600.0F);
    CHECK(ui_view_update(view, &state, NOW), "a text was refused");
    CHECK(ui_view_paint(view, CONTROL_PROSE_PARAGRAPH + 1, 1.0F, (uint8_t *)pixels), "it was not painted");
    const ui_rect place = part_of(view, CONTROL_PROSE_LINK).place;
    int first = 600;
    int last = 0;
    for (int index = 0; index < 600 * 23; index++) {
        if (pixels[index] >> RED_BITS == 0xFFFFU) {
            first = index % 600 < first ? index % 600 : first;
            last = index % 600 > last ? index % 600 : last;
        }
    }
    CHECK(fabsf((float)first - place.x) <= 1.5F, "the line begins at %d instead of %g", first, (double)place.x);
    CHECK(fabsf((float)(last + 1) - place.x - place.w) <= 1.5F, "it ends at %d instead of %g", last + 1,
          (double)(place.x + place.w));
    ui_view_close(view);
}

/**
 * @brief Texts nobody can show are refused.
 * @param font any font
 */
static void an_impossible_text_is_refused(const ui_font *font) {
    static const control_prose_link beyond = {50U, 11U};
    static char feeds[2 * CONTROL_PROSE_PARAGRAPHS + 2];
    for (int index = 0; index < CONTROL_PROSE_PARAGRAPHS; index++) {
        feeds[(size_t)index * 2U] = 'a';
        feeds[(size_t)index * 2U + 1U] = '\n';
    }
    const control_prose good = text_of(font, 600.0F);
    control_prose wrong[] = {good, good, good, good, good, good};
    wrong[0].text = "";
    wrong[1].width = 0.0F;
    wrong[2].links = &beyond;
    wrong[3].links = NULL;
    wrong[4].type.line = UI_LONGEST;
    wrong[5].gap = NAN;
    ui_view *const view = ui_view_open(control_prose_kind(), NULL);
    for (int index = 0; index < 6; index++) {
        CHECK(!ui_view_update(view, &wrong[index], NOW), "text %d was shown", index);
    }
    control_prose many = good;
    many.text = feeds;
    many.link_count = 0;
    CHECK(ui_view_update(view, &many, NOW), "as many paragraphs as possible were refused");
    feeds[sizeof feeds - 2U] = 'a';
    CHECK(!ui_view_update(view, &many, NOW), "one more was shown");
    ui_view_close(view);
}

void test_prose(const char *assets) {
    ui_font *const font = open_font(assets, "inter.ttf");
    paragraphs_stand_apart(font);
    a_link_goes_on_in_the_next_line(font);
    a_link_can_be_followed(font);
    a_link_is_underlined(font);
    an_impossible_text_is_refused(font);
    ui_font_close(font);
}
