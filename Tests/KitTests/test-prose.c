/**
 * @file test-prose.c
 * @brief A longer text: what a press on a link means, and which texts are refused.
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
/** @brief How much two numbers may differ. */
#define EXACT 0.001F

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
 * @brief A link answers when it is lifted where it began, or when an aid chooses it.
 * @param font any font
 */
static void a_link_can_be_followed(const ui_font *font) {
    ui_view *const view = ui_view_open(control_prose_kind(), NULL);
    const control_prose state = text_of(font, 600.0F);
    CHECK(ui_view_update(view, &state, NOW), "a text was refused");
    const ui_rect place = part_named(view, CONTROL_PROSE_LINK).place;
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
    a_link_can_be_followed(font);
    an_impossible_text_is_refused(font);
    ui_font_close(font);
}
