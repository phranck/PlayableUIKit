/**
 * @file test-alert.c
 * @brief An alert: which key it answers with, how much it can hold, and which alerts and panels are refused.
 */
#include "check.h"
#include <compounds/alert.h>
#include <math.h>

/** @brief Any time, because nothing here moves. */
#define NOW 100.0
/** @brief How much two numbers may differ. */
#define EXACT 0.001F
/** @brief Number of keys of the alert in these tests. */
#define KEYS 2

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
    CHECK(first_part(view, COMPOUND_ALERT_PANEL + 0U).name != 0U, "it has no panel");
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
    CHECK(first_part(view, COMPOUND_ALERT_KEY + COMPOUND_ALERT_KEYS - 1).name != 0U, "its last key is not there");
    CHECK(first_part(view, COMPOUND_ALERT_TEXT).name == 0U, "an empty text is there");
    ui_view_close(view);
    ui_picture_close(picture);
}

/**
 * @brief Alerts nobody can show are refused, and so are panels whose foot leaves no room.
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
    const control_panel usual = {.width = 100.0F, .height = 80.0F, .foot = 30.0F};
    control_panel panels[] = {usual, usual};
    panels[0].foot = 5.0F; // It ends within the round corners
    panels[1].foot = usual.height;
    ui_view *const panel = ui_view_open(control_panel_kind(), NULL);
    CHECK(ui_view_update(panel, &usual, NOW), "a panel was refused");
    for (int index = 0; index < 2; index++) {
        CHECK(!ui_view_update(panel, &panels[index], NOW), "panel %d was shown", index);
    }
    ui_view_close(panel);
}

void test_alert(const char *assets) {
    ui_font *const font = open_font(assets, "inter.ttf");
    compound_key keys[KEYS];
    fill(font, keys);
    const compound_alert state = alert_of(font, keys);
    an_alert_answers(&state);
    a_full_alert_is_shown(&state);
    an_impossible_alert_is_refused(&state);
    ui_font_close(font);
}
