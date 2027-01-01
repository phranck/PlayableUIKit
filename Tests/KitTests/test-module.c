/**
 * @file test-module.c
 * @brief A module of a display, a key and a fader: what they answer, and which modules are refused.
 */
#include "check.h"
#include <compounds/module.h>
#include <math.h>

/** @brief Any time. */
#define NOW 100.0

/**
 * @brief A speaker that plays.
 * @param font any font
 * @return its state, with everything a module can have
 */
static compound_module speaker_of(const ui_font *font) {
    return (compound_module){.width = COMPOUND_MODULE_WIDTH,
                             .name = "Küche",
                             .detail = "HomePod",
                             .lit = true,
                             .has_key = true,
                             .key = {.color = CONTROL_GREEN_CAP, .down = true},
                             .lamp = {.there = true, .color = CONTROL_GREEN_LIGHT, .strength = 1.0F},
                             .caption = "SOLO",
                             .font = font,
                             .has_fader = true,
                             .fader = {.level = 0.5F}};
}

/**
 * @brief Presses a place of a module and lets go.
 * @param view the module
 * @param x    the place
 * @param y    the place downwards
 * @return what it asks for last
 */
static ui_action pressed_at(ui_view *view, float x, float y) {
    ui_press press = {.step = UI_PRESS_DOWN, .x = x, .y = y, .time = NOW};
    (void)ui_view_press(view, &press);
    press.step = UI_PRESS_UP;
    return ui_view_press(view, &press);
}

/**
 * @brief The key and the fader answer differently, and the display not at all.
 * @param font any font
 */
static void a_module_answers(const ui_font *font) {
    const compound_module state = speaker_of(font);
    ui_view *const view = ui_view_open(compound_module_kind(), NULL);
    CHECK(ui_view_update(view, &state, NOW), "a module was refused");
    CHECK(pressed_at(view, 285.0F, 50.0F).name == COMPOUND_MODULE_PRESSED, "the key does not answer");
    CHECK(ui_view_update(view, &state, NOW), "a module was refused after a press");
    const ui_rect area = member_part(view, COMPOUND_MODULE_FADER, CONTROL_FADER_AREA).place;
    const ui_action moved = pressed_at(view, area.x + 1.0F, area.y + area.h / 2.0F);
    CHECK(moved.name == COMPOUND_MODULE_MOVED && moved.value < 0.5F, "the fader answers %u with %g", (unsigned)moved.name,
          (double)moved.value);
    CHECK(ui_view_part_at(view, 100.0F, 45.0F, NOW) == UI_PART_NONE, "the display takes a press");
    ui_view_close(view);
}

/**
 * @brief Modules nobody can show are refused.
 * @param font any font
 */
static void an_impossible_module_is_refused(const ui_font *font) {
    const compound_module good = speaker_of(font);
    compound_module wrong[] = {good, good, good, good, good, good};
    wrong[0].width = NAN;
    wrong[1].width = 60.0F;
    wrong[2].name = NULL;
    wrong[3].has_key = false;
    wrong[4].font = NULL;
    wrong[5].fader.level = 2.0F;
    ui_view *const view = ui_view_open(compound_module_kind(), NULL);
    for (int index = 0; index < 6; index++) {
        CHECK(!ui_view_update(view, &wrong[index], NOW), "module %d was shown", index);
    }
    ui_view_close(view);
}

void test_module(const char *assets) {
    ui_font *const font = open_font(assets, "inter.ttf");
    a_module_answers(font);
    an_impossible_module_is_refused(font);
    ui_font_close(font);
}
