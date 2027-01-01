/**
 * @file test-way.c
 * @brief A way to another page: how high it is, where its things lie, and how a name and a note share the room.
 */
#include "check.h"
#include <compounds/raster.h>
#include <compounds/way.h>
#include <math.h>
#include <ui/member.h>

/** @brief Any time, because nothing here moves. */
#define NOW 100.0
/** @brief Width of the field in these tests in points. */
#define WIDTH 372.5F
/** @brief How much two places may differ, in points. */
#define EXACT 0.001F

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
 * @brief The first part of a member.
 * @param view   the way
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
 * @brief The name stands at the left, the note at the right, and all of the tile takes the press.
 * @param font any font
 */
static void a_way_fills_its_tile(const ui_font *font) {
    const compound_way state = way_of(font);
    ui_view *const view = ui_view_open(compound_way_kind(), NULL);
    CHECK(ui_view_update(view, &state, NOW), "a way was refused");
    CHECK(compound_way_height(&state) == COMPOUND_WAY_HEIGHT, "it is %g high", (double)compound_way_height(&state));
    const ui_rect name = part_of(view, COMPOUND_WAY_NAME).place;
    const ui_rect note = part_of(view, COMPOUND_WAY_NOTE).place;
    CHECK(fabsf(name.x - 12.0F) < EXACT && fabsf(name.y - 14.0F) < EXACT, "the name begins at %g", (double)name.x);
    CHECK(fabsf(note.x + note.w - 328.5F) < EXACT && fabsf(note.y - 14.5F) < EXACT, "the note ends at %g",
          (double)(note.x + note.w));
    CHECK(fabsf(name.x + name.w + 10.0F - note.x) < EXACT, "they are %g apart", (double)(note.x - name.x - name.w));
    const ui_press press = {.step = UI_PRESS_DOWN, .x = WIDTH - 1.0F, .y = 47.0F, .time = NOW};
    const ui_press lifted = {.step = UI_PRESS_UP, .x = WIDTH - 1.0F, .y = 47.0F, .time = NOW};
    (void)ui_view_press(view, &press);
    CHECK(ui_view_press(view, &lifted).name == CONTROL_KEY_PRESSED, "its corner takes no press");
    ui_view_close(view);
}

/**
 * @brief A long name leaves a third of the room to the note, also when only a host knows how wide the note is.
 * @param font any font
 */
static void a_note_keeps_a_third(const ui_font *font) {
    compound_way state = way_of(font);
    ui_view *const view = ui_view_open(compound_way_kind(), NULL);
    state.name = "Ein Name, der auch auf dem breitesten Telefon keinen Platz in einer Zeile hat";
    state.note = "Eine Notiz, die ebenso lang ist und auch keinen Platz hat";
    CHECK(ui_view_update(view, &state, NOW), "a long way was refused");
    const float third = part_of(view, COMPOUND_WAY_NOTE).place.w;
    CHECK(fabsf(third - 316.5F / 3.0F) < EXACT, "the note has %g", (double)third);
    state.note = "";
    CHECK(ui_view_update(view, &state, NOW) && part_of(view, COMPOUND_WAY_NOTE).name == 0U, "an empty note is there");
    state.name = "Ton";
    state.note = "鐘";
    CHECK(ui_view_update(view, &state, NOW), "a note of the host was refused");
    CHECK(part_of(view, COMPOUND_WAY_NOTE).place.w > 200.0F, "it has %g", (double)part_of(view, COMPOUND_WAY_NOTE).place.w);
    ui_view_close(view);
}

/**
 * @brief A picture and a second line make a way higher, and the two lines stand in the middle.
 * @param font any font
 */
static void a_picture_makes_it_higher(const ui_font *font) {
    const uint8_t gray[] = {128U, 128U, 128U, 255U};
    ui_picture *const picture = ui_picture_copy(gray, 1, 1);
    compound_way state = way_of(font);
    state.note = NULL;
    state.line = "Eine App";
    state.line_type = (control_type){.font = font, .size = 14.0F, .line = 18.0F};
    CHECK(fabsf(compound_way_height(&state) - 56.0F) < EXACT, "it is %g high", (double)compound_way_height(&state));
    state.picture = picture;
    CHECK(fabsf(compound_way_height(&state) - 66.0F) < EXACT, "it is %g high", (double)compound_way_height(&state));
    ui_view *const view = ui_view_open(compound_way_kind(), NULL);
    CHECK(ui_view_update(view, &state, NOW), "it was refused");
    const ui_rect shown = part_of(view, COMPOUND_WAY_PICTURE).place;
    const ui_rect name = part_of(view, COMPOUND_WAY_NAME).place;
    const ui_rect line = part_of(view, COMPOUND_WAY_LINE).place;
    CHECK(fabsf(shown.y - 9.0F) < EXACT && fabsf(name.x - 70.0F) < EXACT, "the name begins at %g", (double)name.x);
    CHECK(fabsf(name.y - 14.0F) < EXACT && fabsf(line.y - 34.0F) < EXACT, "the lines begin at %g and %g", (double)name.y,
          (double)line.y);
    ui_view_close(view);
    ui_picture_close(picture);
}

/**
 * @brief A way beside its page ends in a lamp, and aids learn whether that page is open.
 * @param font any font
 */
static void a_lamp_shows_the_open_page(const ui_font *font) {
    compound_way state = way_of(font);
    state.lamp = (compound_lamp){.there = true, .color = CONTROL_GREEN_LIGHT, .strength = 1.0F};
    state.open = true;
    ui_view *const view = ui_view_open(compound_way_kind(), NULL);
    CHECK(ui_view_update(view, &state, NOW), "it was refused");
    const ui_rect lamp = part_of(view, COMPOUND_WAY_LAMP).place;
    CHECK(fabsf(lamp.x + lamp.w / 2.0F - 354.5F) < 0.51F, "its lamp lies at %g", (double)(lamp.x + lamp.w / 2.0F));
    CHECK(part_of(view, COMPOUND_WAY_SIGN).name == 0U, "it has a sign as well");
    const ui_aid aid = part_of(view, COMPOUND_WAY_TILE).aid;
    CHECK(aid.role == UI_AID_CHOICE && aid.value > 0.5F, "aids do not learn it");
    state.locked = true;
    CHECK(ui_view_update(view, &state, NOW) && part_of(view, COMPOUND_WAY_TILE).aid.disabled, "locked, it can be operated");
    state.width = 45.0F;
    CHECK(!ui_view_update(view, &state, NOW), "a way without room for its name was shown");
    ui_view_close(view);
}

void test_way(const char *assets) {
    ui_font *const font = open_font(assets, "inter.ttf");
    a_way_fills_its_tile(font);
    a_note_keeps_a_third(font);
    a_picture_makes_it_higher(font);
    a_lamp_shows_the_open_page(font);
    ui_font_close(font);
}
