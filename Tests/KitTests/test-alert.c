/**
 * @file test-alert.c
 * @brief A panel with its foot, and an alert: how high it is, where its keys lie, and what it answers.
 */
#include "check.h"
#include <compounds/alert.h>
#include <math.h>
#include <ui/member.h>

/** @brief Any time, because nothing here moves. */
#define NOW 100.0
/** @brief How much two places may differ, in points. */
#define EXACT 0.001F
/** @brief Number of keys of the alert in these tests. */
#define KEYS 2
/** @brief Width of the panel in these tests in pixels. */
#define PANEL_WIDTH 100
/** @brief Its height. */
#define PANEL_HEIGHT 80
/** @brief The green bits of a pixel. */
#define GREEN_BITS 8U

/**
 * @brief The keys of a question.
 * @param font any font
 * @param keys receives them
 */
static void fill(const ui_font *font, compound_key keys[KEYS]) {
    const control_type type = {.font = font, .size = 15.0F, .line = 19.0F};
    keys[0] = (compound_key){.word = "Nein", .type = type};
    keys[1] = (compound_key){.key = {.color = CONTROL_ALARM_CAP}, .word = "Abmelden", .type = type};
}

/**
 * @brief A question with these keys.
 * @param font any font
 * @param keys its keys
 * @return its state
 */
static compound_alert alert_of(const ui_font *font, const compound_key keys[KEYS]) {
    return (compound_alert){.width = COMPOUND_ALERT_WIDTH,
                            .title = "Konto abmelden?",
                            .title_type = {.font = font, .size = 18.0F, .line = 24.0F},
                            .text = "Alles bleibt da.",
                            .text_type = {.font = font, .size = 14.0F, .line = 19.0F},
                            .keys = keys,
                            .count = KEYS};
}

/**
 * @brief The first part of a member.
 * @param view   the alert
 * @param member number of the member
 * @return the part, all 0 when it is not there
 */
static ui_part part_of(const ui_view *view, uint32_t member) {
    int count = 0;
    const ui_part *const parts = ui_view_parts(view, &count);
    for (int index = 0; index < count; index++) {
        if (ui_member_number(parts[index].name) == member) {
            return parts[index];
        }
    }
    return (ui_part){0};
}

/**
 * @brief The keys stand at the right of the foot, and aids read the words.
 * @param state the alert
 */
static void an_alert_has_its_places(const compound_alert *state) {
    ui_view *const view = ui_view_open(compound_alert_kind(), NULL);
    CHECK(ui_view_update(view, state, NOW), "an alert was refused");
    CHECK(fabsf(compound_alert_height(state) - 165.0F) < EXACT, "it is %g high", (double)compound_alert_height(state));
    const ui_part text = part_of(view, COMPOUND_ALERT_TEXT);
    CHECK(fabsf(text.place.x - 80.0F) < EXACT && fabsf(text.place.y - 118.0F) < EXACT, "the text begins at %g",
          (double)text.place.y);
    CHECK(text.aid.role == UI_AID_TEXT && part_of(view, COMPOUND_ALERT_TITLE).aid.role == UI_AID_TEXT, "aids do not read it");
    const ui_rect no = part_of(view, COMPOUND_ALERT_KEY).place;
    const ui_rect yes = part_of(view, COMPOUND_ALERT_KEY + 1).place;
    CHECK(fabsf(yes.x + yes.w - 368.0F) < EXACT && fabsf(yes.y - 169.0F) < EXACT, "the last key ends at %g",
          (double)(yes.x + yes.w));
    CHECK(fabsf(no.x + no.w + 10.0F - yes.x) < EXACT && fabsf(no.w - 104.0F) < EXACT, "the first one is %g wide", (double)no.w);
    ui_view_close(view);
}

/**
 * @brief Keys without room side by side lie below each other, each as wide as the foot.
 * @param given the alert
 */
static void long_keys_lie_below_each_other(const compound_alert *given) {
    compound_key keys[KEYS] = {given->keys[0], given->keys[1]};
    keys[1].word = "Auf allen Geräten abmelden";
    compound_alert state = *given;
    state.keys = keys;
    ui_view *const view = ui_view_open(compound_alert_kind(), NULL);
    CHECK(ui_view_update(view, &state, NOW), "an alert was refused");
    CHECK(fabsf(compound_alert_height(&state) - 219.0F) < EXACT, "it is %g high", (double)compound_alert_height(&state));
    const ui_rect no = part_of(view, COMPOUND_ALERT_KEY).place;
    const ui_rect yes = part_of(view, COMPOUND_ALERT_KEY + 1).place;
    CHECK(fabsf(no.w - 296.0F) < EXACT && fabsf(yes.w - 296.0F) < EXACT, "they are %g wide", (double)no.w);
    CHECK(fabsf(yes.y - no.y - 54.0F) < EXACT, "they are %g apart", (double)(yes.y - no.y));
    ui_view_close(view);
}

/**
 * @brief A key answers with its place, and the panel keeps presses from what lies behind it.
 * @param state the alert
 */
static void an_alert_answers(const compound_alert *state) {
    ui_view *const view = ui_view_open(compound_alert_kind(), NULL);
    CHECK(ui_view_update(view, state, NOW), "an alert was refused");
    ui_press press = {.step = UI_PRESS_DOWN, .x = 330.0F, .y = 190.0F, .time = NOW};
    (void)ui_view_press(view, &press);
    press.step = UI_PRESS_UP;
    const ui_action action = ui_view_press(view, &press);
    CHECK(action.name == COMPOUND_ALERT_PRESSED && fabsf(action.value - 1.0F) < EXACT, "it answers %u", (unsigned)action.name);
    CHECK(part_of(view, COMPOUND_ALERT_PANEL + 0U).name != 0U, "it has no panel");
    CHECK(ui_view_part_at(view, 100.0F, 100.0F, NOW) == UI_PART_NONE, "its text takes a press");
    ui_view_close(view);
}

/**
 * @brief As many keys as an alert may have are shown, each with everything a key can have on it, and an empty text is none.
 * @param given the alert
 */
static void a_full_alert_is_shown(const compound_alert *given) {
    const uint8_t gray[] = {128U, 128U, 128U, 255U};
    ui_picture *const picture = ui_picture_copy(gray, 1, 1);
    compound_key full = given->keys[0];
    full.lamp = (compound_lamp){.there = true, .strength = 1.0F};
    full.sign = (control_outline){"M0 0H10V10H0Z", 10.0F, 10.0F};
    full.flag = picture;
    const compound_key keys[COMPOUND_ALERT_KEYS] = {full, full, full, full};
    compound_alert state = *given;
    state.keys = keys;
    state.count = COMPOUND_ALERT_KEYS;
    state.text = "";
    ui_view *const view = ui_view_open(compound_alert_kind(), NULL);
    CHECK(ui_view_update(view, &state, NOW), "a full alert was refused");
    CHECK(part_of(view, COMPOUND_ALERT_KEY + COMPOUND_ALERT_KEYS - 1).name != 0U, "its last key is not there");
    CHECK(part_of(view, COMPOUND_ALERT_TEXT).name == 0U, "an empty text is there");
    ui_view_close(view);
    ui_picture_close(picture);
}

/**
 * @brief Alerts nobody can show are refused.
 * @param good one that can be shown
 */
static void an_impossible_alert_is_refused(const compound_alert *good) {
    const compound_key mute = {.type = good->keys[0].type};
    compound_alert wrong[] = {*good, *good, *good, *good, *good, *good};
    wrong[0].title = NULL;
    wrong[1].count = 0;
    wrong[2].keys = &mute;
    wrong[2].count = 1;
    wrong[3].width = COMPOUND_ALERT_WIDTH + 1.0F;
    wrong[4].text_type.font = NULL;
    wrong[5].width = NAN;
    ui_view *const view = ui_view_open(compound_alert_kind(), NULL);
    for (int index = 0; index < 6; index++) {
        CHECK(!ui_view_update(view, &wrong[index], NOW), "alert %d was shown", index);
    }
    ui_view_close(view);
}

/**
 * @brief How bright a pixel of the panel is.
 * @param pixels the picture
 * @param column the pixel
 * @param row    its row
 * @return the green of it
 */
static uint32_t light_at(const uint32_t pixels[PANEL_WIDTH * PANEL_HEIGHT], int column, int row) {
    return pixels[(size_t)row * PANEL_WIDTH + (size_t)column] >> GREEN_BITS & UINT8_MAX;
}

/** @brief The foot of a panel is darker, and its corners stay round. */
static void a_foot_is_darker(void) {
    static uint32_t pixels[PANEL_WIDTH * PANEL_HEIGHT];
    const control_panel state = {.width = PANEL_WIDTH, .height = PANEL_HEIGHT, .foot = 30.0F};
    ui_view *const view = ui_view_open(control_panel_kind(), NULL);
    CHECK(ui_view_update(view, &state, NOW), "a panel was refused");
    CHECK(ui_view_paint(view, CONTROL_PANEL_FACE, 1.0F, (uint8_t *)pixels), "it was not painted");
    CHECK(light_at(pixels, 50, 55) + 5U < light_at(pixels, 50, 45), "the foot is as bright");
    CHECK(light_at(pixels, 50, 50) + 20U < light_at(pixels, 50, 45), "no line parts it");
    CHECK(pixels[(size_t)(PANEL_HEIGHT - 1) * PANEL_WIDTH] == 0U, "its lower corner is not round");
    control_panel wrong = state;
    wrong.foot = 5.0F;
    CHECK(!ui_view_update(view, &wrong, NOW), "a foot within the corners was shown");
    wrong.foot = PANEL_HEIGHT;
    CHECK(!ui_view_update(view, &wrong, NOW), "a panel that is all foot was shown");
    ui_view_close(view);
}

void test_alert(const char *assets) {
    ui_font *const font = open_font(assets, "inter.ttf");
    compound_key keys[KEYS];
    fill(font, keys);
    const compound_alert state = alert_of(font, keys);
    an_alert_has_its_places(&state);
    long_keys_lie_below_each_other(&state);
    an_alert_answers(&state);
    a_full_alert_is_shown(&state);
    an_impossible_alert_is_refused(&state);
    a_foot_is_darker();
    ui_font_close(font);
}
