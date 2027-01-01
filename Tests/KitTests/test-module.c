/**
 * @file test-module.c
 * @brief A module of a display, a key and a fader: where they lie, what they answer, and how it looks without them.
 */
#include "check.h"
#include <compounds/module.h>
#include <controls/caption.h>
#include <displays/pane.h>
#include <math.h>
#include <ui/member.h>

/** @brief Any time. */
#define NOW 100.0
/** @brief How much two places may differ, in points. */
#define EXACT 0.001F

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
 * @brief A part of a member.
 * @param view   the module
 * @param member number of the member
 * @param name   name the part has within it
 * @return the part, all 0 when it is not there
 */
static ui_part part_of(const ui_view *view, uint32_t member, uint32_t name) {
    int count = 0;
    const ui_part *const parts = ui_view_parts(view, &count);
    for (int index = 0; index < count; index++) {
        if (parts[index].name == ui_member_name(member, name)) {
            return parts[index];
        }
    }
    return (ui_part){0};
}

/**
 * @brief Whether a part lies at a place.
 * @param part the part
 * @param x    where it begins, from the left edge of the module
 * @param y    the same from its upper edge
 * @param w    its width
 * @param h    its height
 * @return true when it does
 */
static bool lies_at(ui_part part, float x, float y, float w, float h) {
    return fabsf(part.place.x - COMPOUND_MODULE_ROOM - x) < EXACT && fabsf(part.place.y - COMPOUND_MODULE_ROOM - y) < EXACT &&
           fabsf(part.place.w - w) < EXACT && fabsf(part.place.h - h) < EXACT;
}

/**
 * @brief The slot of the key ends with the recess of the display, and the track of the fader with the caption.
 * @param font any font
 */
static void a_module_has_its_places(const ui_font *font) {
    const compound_module state = speaker_of(font);
    ui_view *const view = ui_view_open(compound_module_kind(), NULL);
    CHECK(ui_view_update(view, &state, NOW), "a module was refused");
    const ui_part glass = part_of(view, COMPOUND_MODULE_SCREEN, DISPLAY_PANE_FRAME);
    const ui_part key = part_of(view, COMPOUND_MODULE_KEY, CONTROL_KEY_CAP);
    const ui_part fader = part_of(view, COMPOUND_MODULE_FADER, CONTROL_FADER_AREA);
    CHECK(lies_at(glass, 1.0F, 1.0F, 229.0F, 54.0F), "the display is %g wide", (double)glass.place.w);
    CHECK(lies_at(key, 245.0F, 13.0F, 41.0F, 41.0F), "the key lies at %g, %g", (double)key.place.x, (double)key.place.y);
    CHECK(fabsf(fader.place.y - COMPOUND_MODULE_ROOM - 55.0F) < EXACT, "the fader lies at %g", (double)fader.place.y);
    const ui_rect caption = part_of(view, COMPOUND_MODULE_CAPTION, CONTROL_CAPTION_PRINT).place;
    CHECK(fabsf(caption.x + caption.w / 2.0F - 285.5F) < EXACT && fabsf(caption.y - 80.0F) < EXACT, "the caption lies at %g",
          (double)caption.x);
    const ui_rect lamp = part_of(view, COMPOUND_MODULE_LAMP, CONTROL_LAMP_LIGHT).place;
    CHECK(fabsf(lamp.x + lamp.w / 2.0F - 285.5F) < EXACT && fabsf(lamp.y + lamp.h / 2.0F - 24.0F) < EXACT, "the lamp lies at %g",
          (double)lamp.y);
    ui_view_close(view);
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
    const ui_rect area = part_of(view, COMPOUND_MODULE_FADER, CONTROL_FADER_AREA).place;
    const ui_action moved = pressed_at(view, area.x + 1.0F, area.y + area.h / 2.0F);
    CHECK(moved.name == COMPOUND_MODULE_MOVED && moved.value < 0.5F, "the fader answers %u with %g", (unsigned)moved.name,
          (double)moved.value);
    CHECK(ui_view_part_at(view, 100.0F, 45.0F, NOW) == UI_PART_NONE, "the display takes a press");
    ui_view_close(view);
}

/**
 * @brief Without a key the display fills the module, and nothing of the key stays.
 * @param font any font
 */
static void a_note_fills_its_module(const ui_font *font) {
    compound_module state = speaker_of(font);
    ui_view *const view = ui_view_open(compound_module_kind(), NULL);
    CHECK(ui_view_update(view, &state, NOW), "a module was refused");
    state.has_key = false;
    state.has_fader = false;
    CHECK(ui_view_update(view, &state, NOW), "a note was refused");
    CHECK(lies_at(part_of(view, COMPOUND_MODULE_SCREEN, DISPLAY_PANE_FRAME), 1.0F, 1.0F, 286.0F, 69.0F), "it leaves room");
    CHECK(part_of(view, COMPOUND_MODULE_LAMP, CONTROL_LAMP_BULB).name == UI_PART_NONE, "its lamp is still there");
    ui_view_close(view);
}

/**
 * @brief A module that is switched off has other light, and more of it for whoever wants more contrast.
 * @param font any font
 */
static void a_silent_module_is_faint(const ui_font *font) {
    compound_module state = speaker_of(font);
    ui_view *const view = ui_view_open(compound_module_kind(), NULL);
    CHECK(ui_view_update(view, &state, NOW), "a module was refused");
    const uint32_t lit = part_of(view, COMPOUND_MODULE_SCREEN, DISPLAY_PANE_DOTS).picture;
    state.lit = false;
    CHECK(ui_view_update(view, &state, NOW), "a silent module was refused");
    const uint32_t faint = part_of(view, COMPOUND_MODULE_SCREEN, DISPLAY_PANE_DOTS).picture;
    state.strong = true;
    CHECK(ui_view_update(view, &state, NOW), "more contrast was refused");
    CHECK(faint != lit && part_of(view, COMPOUND_MODULE_SCREEN, DISPLAY_PANE_DOTS).picture != faint, "its light stays the same");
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
    a_module_has_its_places(font);
    a_module_answers(font);
    a_note_fills_its_module(font);
    a_silent_module_is_faint(font);
    an_impossible_module_is_refused(font);
    ui_font_close(font);
}
