/**
 * @file test-way.c
 * @brief A way to another page: what aids learn about it, and when it is refused.
 */
#include "check.h"
#include <compounds/way.h>

/** @brief Any time, because nothing here moves. */
#define NOW 100.0
/** @brief Width of the field in these tests in points. */
#define WIDTH 372.5F

/**
 * @brief A way with a name and a note that ends in an arrow.
 * @param font any font
 * @return its state
 */
static compound_way way_of(const ui_font *font) {
    return (compound_way){.width = WIDTH,
                          .name = "Ton",
                          .name_type = {.font = font, .size = 16.0F, .line = 20.0F},
                          .note = "Glocke",
                          .note_type = {.font = font, .size = 14.0F, .line = 19.0F},
                          .sign = {"M0 0L10 5L0 10Z", 10.0F, 10.0F}};
}

/**
 * @brief Aids learn whether the page beside a way is open, a locked way cannot be operated, and one without room is refused.
 * @param font any font
 */
static void a_way_tells_about_its_page(const ui_font *font) {
    compound_way state = way_of(font);
    state.lamp = (compound_lamp){.there = true, .color = CONTROL_GREEN_LIGHT, .strength = 1.0F};
    state.open = true;
    ui_view *const view = ui_view_open(compound_way_kind(), NULL);
    CHECK(ui_view_update(view, &state, NOW), "it was refused");
    const ui_aid aid = first_part(view, COMPOUND_WAY_TILE).aid;
    CHECK(aid.role == UI_AID_CHOICE && aid.value > 0.5F, "aids do not learn it");
    state.locked = true;
    CHECK(ui_view_update(view, &state, NOW) && first_part(view, COMPOUND_WAY_TILE).aid.disabled, "locked, it can be operated");
    state.width = 45.0F;
    CHECK(!ui_view_update(view, &state, NOW), "a way without room for its name was shown");
    ui_view_close(view);
}

void test_way(const char *assets) {
    ui_font *const font = open_font(assets, "inter.ttf");
    a_way_tells_about_its_page(font);
    ui_font_close(font);
}
