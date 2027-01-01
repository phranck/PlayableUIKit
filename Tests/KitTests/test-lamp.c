/**
 * @file test-lamp.c
 * @brief When a lamp is painted again, and which lamps are refused.
 */
#include "check.h"
#include <controls/lamp.h>
#include <math.h>
#include <string.h>

/** @brief The time of these tests in seconds. */
#define NOW 100.0

/**
 * @brief A green round lamp in light metal.
 * @param strength how strongly it shines
 * @return its state
 */
static control_lamp round_lamp(float strength) {
    return (control_lamp){
        .width = CONTROL_LAMP_SIZE, .height = CONTROL_LAMP_SIZE, .color = CONTROL_GREEN_LIGHT, .strength = strength};
}

/**
 * @brief Opens a lamp and shows a state.
 * @param state the state
 * @return the view, which ui_view_close() releases
 */
static ui_view *opened(const control_lamp *state) {
    ui_view *view = ui_view_open(control_lamp_kind(), NULL);
    CHECK(ui_view_update(view, state, NOW), "a lamp was refused");
    return view;
}

/**
 * @brief One of the two parts of a lamp.
 * @param view the view
 * @param name its name
 * @return the part
 */
static ui_part part_of(const ui_view *view, uint32_t name) {
    int count = 0;
    const ui_part *const parts = ui_view_parts(view, &count);
    CHECK(count == 2 && parts[0].name == CONTROL_LAMP_BULB && parts[1].name == CONTROL_LAMP_LIGHT, "%d parts", count);
    return name == CONTROL_LAMP_BULB ? parts[0] : parts[1];
}

/**
 * @brief How much of its light a lamp shows at the end of its course.
 * @param view the view
 * @return 0 to 1
 */
static float final_light(const ui_view *view) {
    const ui_course *const course = part_of(view, CONTROL_LAMP_LIGHT).course;
    return course->moments[course->count - 1].opacity;
}

/** @brief A picture is painted again only when it looks different. The strength changes none. */
static void a_picture_is_kept(void) {
    control_lamp state = round_lamp(0.0F);
    ui_view *const view = opened(&state);
    const uint32_t bulb = part_of(view, CONTROL_LAMP_BULB).picture;
    const uint32_t light = part_of(view, CONTROL_LAMP_LIGHT).picture;
    state.strength = 1.0F;
    CHECK(ui_view_update(view, &state, NOW), "a lit lamp was refused");
    CHECK(part_of(view, CONTROL_LAMP_BULB).picture == bulb && part_of(view, CONTROL_LAMP_LIGHT).picture == light,
          "painted for a strength");
    state.metal = CONTROL_DARK;
    CHECK(ui_view_update(view, &state, NOW), "dark metal was refused");
    CHECK(part_of(view, CONTROL_LAMP_BULB).picture != bulb && part_of(view, CONTROL_LAMP_LIGHT).picture == light,
          "wrong for a metal");
    state.color = CONTROL_RED_LIGHT;
    CHECK(ui_view_update(view, &state, NOW), "a red lamp was refused");
    CHECK(part_of(view, CONTROL_LAMP_LIGHT).picture != light, "the old picture for a color");
    ui_view_close(view);
}

/** @brief A state nobody can show is refused, and the lamp stays as it was. */
static void an_impossible_lamp_is_refused(void) {
    const control_lamp good = round_lamp(1.0F);
    ui_view *const view = opened(&good);
    control_lamp wrong[] = {good, good, good, good, good};
    wrong[0].width = 0.0F;
    wrong[1].height = NAN;
    wrong[2].strength = 1.5F;
    wrong[3].width = UI_LONGEST;
    memset(&wrong[4].bed, 0x11, sizeof wrong[4].bed);
    for (int index = 0; index < 5; index++) {
        CHECK(!ui_view_update(view, &wrong[index], NOW), "state %d was shown", index);
    }
    CHECK(final_light(view) >= 1.0F, "a light of %g", (double)final_light(view));
    ui_view_close(view);
}

void test_lamp(void) {
    a_picture_is_kept();
    an_impossible_lamp_is_refused();
}
