/**
 * @file test-plate.c
 * @brief When a plate is painted again, and which plates and recesses are refused.
 */
#include "check.h"
#include <controls/plate.h>
#include <controls/recess.h>
#include <math.h>
#include <string.h>

/** @brief Any time, because nothing here moves. */
#define NOW 100.0

/**
 * @brief The plate of these tests.
 * @return a light one with an edge that floats
 */
static control_plate floating_plate(void) {
    return (control_plate){.lift = CONTROL_PLATE_HIGH, .width = 120.0F, .height = 90.0F, .corner = 14.0F, .edged = true};
}

/**
 * @brief Opens a view and shows a state.
 * @param kind  its kind
 * @param state the state
 * @return the view, which ui_view_close() releases
 */
static ui_view *opened(const ui_kind *kind, const void *state) {
    ui_view *view = ui_view_open(kind, NULL);
    CHECK(ui_view_update(view, state, NOW), "a state was refused");
    return view;
}

/** @brief Only the parts that look different are painted again. */
static void a_plate_keeps_its_pictures(void) {
    control_plate state = floating_plate();
    ui_view *const view = opened(control_plate_kind(), &state);
    const uint32_t shadow = part_named(view, CONTROL_PLATE_SHADOW).picture;
    const uint32_t metal = part_named(view, CONTROL_PLATE_METAL).picture;
    state.metal = CONTROL_DARK;
    CHECK(ui_view_update(view, &state, NOW), "dark metal was refused");
    CHECK(part_named(view, CONTROL_PLATE_SHADOW).picture == shadow, "the shadow was painted for a metal");
    CHECK(part_named(view, CONTROL_PLATE_METAL).picture != metal, "the metal was not painted");
    ui_view_close(view);
}

/** @brief States nobody can show are refused. */
static void impossible_metal_is_refused(void) {
    const control_plate plate = floating_plate();
    control_plate wrong_plates[] = {plate, plate, plate};
    wrong_plates[0].width = NAN;
    wrong_plates[1].corner = -1.0F;
    memset(&wrong_plates[2].lift, 0x11, sizeof wrong_plates[2].lift);
    ui_view *const view = opened(control_plate_kind(), &plate);
    for (int index = 0; index < 3; index++) {
        CHECK(!ui_view_update(view, &wrong_plates[index], NOW), "plate %d was shown", index);
    }
    ui_view_close(view);
    const control_recess recess = {.form = CONTROL_SLOT, .width = 41.0F, .height = 41.0F, .corner = 5.0F};
    control_recess wrong[] = {recess, recess, recess};
    wrong[0].height = 0.0F;
    wrong[1].corner = NAN;
    memset(&wrong[2].form, 0x11, sizeof wrong[2].form);
    ui_view *const slot = opened(control_recess_kind(), &recess);
    for (int index = 0; index < 3; index++) {
        CHECK(!ui_view_update(slot, &wrong[index], NOW), "recess %d was shown", index);
    }
    ui_view_close(slot);
}

void test_plate(void) {
    a_plate_keeps_its_pictures();
    impossible_metal_is_refused();
}
