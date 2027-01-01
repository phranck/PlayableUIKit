/**
 * @file test-tile.c
 * @brief How far a key reaches, what it is for, and which tiles and flat keys are refused.
 */
#include "check.h"
#include <controls/key.h>
#include <controls/tile.h>
#include <math.h>
#include <string.h>

/** @brief Width of the pieces of these tests in points. */
#define WIDTH 90.0F
/** @brief Their height in points. */
#define HEIGHT 44.0F
/** @brief Any time, because nothing here moves. */
#define NOW 100.0

/** @brief A flat key at the left end of its row. */
static const control_key FLAT = {.shape = CONTROL_FLAT,
                                 .width = WIDTH,
                                 .height = HEIGHT,
                                 .left_corner = CONTROL_OUTER_CORNER,
                                 .right_corner = CONTROL_INNER_CORNER};

/**
 * @brief Reports a pointer that goes down and is lifted.
 * @param view the view
 * @param x    where, on the surface
 * @param y    the same downwards
 * @return the name of the action
 */
static uint32_t tapped(ui_view *view, float x, float y) {
    const ui_press down = {.step = UI_PRESS_DOWN, .x = x, .y = y, .time = NOW};
    const ui_press lifted = {.step = UI_PRESS_UP, .x = x, .y = y, .time = NOW};
    (void)ui_view_press(view, &down);
    return ui_view_press(view, &lifted).name;
}

/** @brief A key takes a press in the whole area it reaches, which is then the part an aid operates. */
static void a_key_reaches_beyond_its_cap(void) {
    control_key state = {.shape = CONTROL_ROUND, .width = CONTROL_CAP_SIDE, .height = CONTROL_CAP_SIDE};
    ui_view *const view = ui_view_open(control_key_kind(), NULL);
    CHECK(ui_view_update(view, &state, NOW) && tapped(view, -8.0F, 20.0F) == UI_ACTION_NONE, "it acted beside its cap");
    state.reach = (ui_rect){-20.0F, 0.0F, CONTROL_CAP_SIDE + 40.0F, CONTROL_CAP_SIDE};
    CHECK(ui_view_update(view, &state, NOW) && tapped(view, -8.0F, 20.0F) == CONTROL_KEY_PRESSED, "it does not reach");
    CHECK(tapped(view, -8.0F, 1.0F) == UI_ACTION_NONE, "it reaches too far upwards");
    int count = 0;
    const ui_part *const parts = ui_view_parts(view, &count);
    CHECK(count == 2 && parts[1].name == CONTROL_KEY_REACH && parts[1].picture == UI_PICTURE_NONE, "%d parts", count);
    CHECK(parts[0].aid.role == UI_AID_NONE && parts[1].aid.role == UI_AID_BUTTON, "an aid operates the cap");
    CHECK(parts[1].place.x < 0.0F && parts[1].place.w > CONTROL_CAP_SIDE + 39.0F, "it begins at %g", (double)parts[1].place.x);
    ui_view_close(view);
}

/** @brief Aids learn what a key is for, and whether what it switches or chooses is on. */
static void a_key_tells_what_it_is_for(void) {
    const control_key_use uses[] = {CONTROL_ACTS, CONTROL_SWITCHES, CONTROL_SWITCHES, CONTROL_CHOOSES};
    const bool on[] = {true, false, true, true};
    const ui_aid_role roles[] = {UI_AID_BUTTON, UI_AID_SWITCH, UI_AID_SWITCH, UI_AID_CHOICE};
    const float values[] = {0.0F, 0.0F, 1.0F, 1.0F};
    const ui_press chosen = {.step = UI_PRESS_CHOSEN, .part = CONTROL_KEY_CAP, .time = NOW};
    control_key state = FLAT;
    ui_view *const view = ui_view_open(control_key_kind(), NULL);
    for (int index = 0; index < 4; index++) {
        state.use = uses[index];
        state.on = on[index];
        CHECK(ui_view_update(view, &state, NOW), "key %d was refused", index);
        int count = 0;
        const ui_aid aid = ui_view_parts(view, &count)[0].aid;
        CHECK(aid.role == roles[index] && fabsf(aid.value - values[index]) < 1e-6F, "key %d is %g", index, (double)aid.value);
        CHECK(ui_view_press(view, &chosen).name == CONTROL_KEY_PRESSED, "an aid cannot operate key %d", index);
    }
    ui_view_close(view);
}

/** @brief States nobody can show are refused. */
static void an_impossible_piece_is_refused(void) {
    const control_tile tile = {.width = WIDTH, .height = HEIGHT};
    control_tile wrong[] = {tile, tile, tile};
    wrong[0].width = 0.0F;
    wrong[1].right_corner = NAN;
    memset(&wrong[2].form, 0x11, sizeof wrong[2].form);
    ui_view *const view = ui_view_open(control_tile_kind(), NULL);
    for (int index = 0; index < 3; index++) {
        CHECK(!ui_view_update(view, &wrong[index], NOW), "tile %d was shown", index);
    }
    ui_view_close(view);
    control_key wrong_keys[] = {FLAT, FLAT, FLAT, FLAT};
    wrong_keys[0].left_corner = -1.0F;
    wrong_keys[1].reach = (ui_rect){0.0F, 0.0F, WIDTH, INFINITY};
    wrong_keys[2].reach = (ui_rect){NAN, 0.0F, WIDTH, HEIGHT};
    memset(&wrong_keys[3].use, 0x11, sizeof wrong_keys[3].use);
    ui_view *const key = ui_view_open(control_key_kind(), NULL);
    for (int index = 0; index < 4; index++) {
        CHECK(!ui_view_update(key, &wrong_keys[index], NOW), "key %d was shown", index);
    }
    ui_view_close(key);
}

void test_tile(void) {
    a_key_reaches_beyond_its_cap();
    a_key_tells_what_it_is_for();
    an_impossible_piece_is_refused();
}
