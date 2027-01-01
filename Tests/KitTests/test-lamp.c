/**
 * @file test-lamp.c
 * @brief The shades of the metal, and a lamp with its light, its changes and its blinking.
 */
#include "check.h"
#include <controls/lamp.h>
#include <math.h>
#include <string.h>

/** @brief Pixels per point in these tests. */
#define SCALE 2.0F
/** @brief Most pixels a side of a lamp in these tests has. */
#define PIXELS 128
/** @brief When a lamp changes in these tests, in seconds. */
#define NOW 100.0
/** @brief Long after every change has ended. */
#define LATER 110.0

/** @brief Memory of a picture. Only one thread runs these tests. */
static uint32_t pixels[PIXELS * PIXELS];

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

/**
 * @brief Paints a part.
 * @param view the view
 * @param name name of the part
 * @return pixels in a row
 */
static int painted(const ui_view *view, uint32_t name) {
    CHECK(ui_view_paint(view, name, SCALE, (uint8_t *)pixels), "part %u was refused", (unsigned)name);
    return ui_pixels_of(part_of(view, name).place.w, SCALE);
}

/** @brief The darker the metal, the darker everything in it, and what lies deep is a little darker than the plate at each. */
static void every_metal_has_its_shades(void) {
    const uint32_t plates[] = {0x7C7C7CU, 0x5D5D5DU, 0x3E3E3EU};
    const uint32_t prints[] = {0xE9EBECU, 0xE2E4E5U, 0xC8CACCU};
    const uint32_t hollows[] = {0x686868U, 0x4A4A4AU, 0x2C2C2CU};
    for (int index = CONTROL_LIGHT; index <= CONTROL_DARK; index++) {
        const control_metal metal = (control_metal)index;
        CHECK(control_plate_color(metal) == plates[index], "plate 0x%06X", (unsigned)control_plate_color(metal));
        CHECK(control_print_color(metal) == prints[index], "print 0x%06X", (unsigned)control_print_color(metal));
        CHECK(control_hollow_color(metal) == hollows[index], "hollow 0x%06X", (unsigned)control_hollow_color(metal));
    }
}

/** @brief A lamp that is out is a flat round spot in the shade of what lies deep in its metal, and gives no light. */
static void a_lamp_that_is_out_is_a_dark_spot(void) {
    control_lamp state = round_lamp(0.0F);
    state.metal = CONTROL_MEDIUM;
    ui_view *const view = opened(&state);
    const int wide = painted(view, CONTROL_LAMP_BULB);
    const int middle = wide / 2;
    CHECK(pixels[middle * wide + middle] == 0xFF4A4A4AU, "middle 0x%08X", (unsigned)pixels[middle * wide + middle]);
    CHECK(pixels[middle * wide + middle - 9] == 0U, "beside it 0x%08X", (unsigned)pixels[middle * wide + middle - 9]);
    CHECK(final_light(view) <= 0.0F, "a light of %g", (double)final_light(view));
    ui_view_close(view);
}

/**
 * @brief Compares the middle of a long lamp without its light on every metal.
 * @param bed      what it lies in
 * @param expected its color on each metal, from light to dark
 */
static void compare_bulbs(control_lamp_bed bed, const uint32_t *expected) {
    control_lamp state = {
        .width = CONTROL_LONG_LAMP_WIDTH, .height = CONTROL_LONG_LAMP_HEIGHT, .color = CONTROL_GREEN_LIGHT, .bed = bed};
    ui_view *const view = opened(&state);
    for (int index = CONTROL_LIGHT; index <= CONTROL_DARK; index++) {
        state.metal = (control_metal)index;
        CHECK(ui_view_update(view, &state, NOW), "metal %d was refused", index);
        const int wide = painted(view, CONTROL_LAMP_BULB);
        const int high = ui_pixels_of(part_of(view, CONTROL_LAMP_BULB).place.h, SCALE);
        const uint32_t middle = pixels[high / 2 * wide + wide / 2];
        CHECK(middle == expected[index], "0x%08X on metal %d", (unsigned)middle, index);
    }
    ui_view_close(view);
}

/** @brief A lamp in a key or a tile follows the shade of what is around it, not that of the plate. */
static void a_lamp_follows_its_bed(void) {
    const uint32_t ovals[] = {0xFF4D4D4DU, 0xFF363636U, 0xFF282828U};
    const uint32_t caps[] = {0xFF474747U, 0xFF363636U, 0xFF242424U};
    const uint32_t tiles[] = {0xFF5C5C5CU, 0xFF3F3F3FU, 0xFF222222U};
    compare_bulbs(CONTROL_LAMP_IN_OVAL, ovals);
    compare_bulbs(CONTROL_LAMP_IN_CAP, caps);
    compare_bulbs(CONTROL_LAMP_IN_TILE, tiles);
}

/** @brief A lamp in a cap is a small hole: its upper edge lies in the shade, and light falls on the edge below it. */
static void a_lamp_in_a_cap_is_a_hole(void) {
    const control_lamp state = {.width = CONTROL_CAP_LAMP_SIZE,
                                .height = CONTROL_CAP_LAMP_SIZE,
                                .color = CONTROL_GREEN_LIGHT,
                                .bed = CONTROL_LAMP_IN_CAP};
    ui_view *const view = opened(&state);
    const int wide = painted(view, CONTROL_LAMP_BULB);
    const int first = (int)(CONTROL_LAMP_ROOM * SCALE);
    const int last = first + (int)(CONTROL_CAP_LAMP_SIZE * SCALE);
    const uint32_t top = pixels[first * wide + wide / 2];
    const uint32_t below = pixels[last * wide + wide / 2];
    CHECK((top & 0xFFU) < 0x30U, "the upper edge is 0x%08X", (unsigned)top);
    CHECK(below >> 24U > 80U && (below & 0xFFU) == below >> 24U, "below it is 0x%08X", (unsigned)below);
    ui_view_close(view);
}

/** @brief The light is white in the middle, has its color at the edge, and glows around the lamp until it has ended within its
 * picture. */
static void a_light_has_a_core_and_a_glow(void) {
    const control_lamp state = round_lamp(1.0F);
    ui_view *const view = opened(&state);
    const int wide = painted(view, CONTROL_LAMP_LIGHT);
    const uint32_t *const row = &pixels[(size_t)(wide / 2) * (size_t)wide];
    const uint32_t core = row[wide / 2];
    const uint32_t edge = row[wide / 2 + 6];
    const uint32_t glow = row[wide / 2 + 11];
    CHECK((core & 0xFFU) > 0xB0U, "the core is 0x%08X", (unsigned)core);
    CHECK(edge >> 24U == 0xFFU && (edge & 0xFFU) < (CONTROL_GREEN_LIGHT & 0xFFU) + 8U, "the edge is 0x%08X", (unsigned)edge);
    CHECK(glow >> 24U > 40U && glow >> 24U < 130U, "the glow is 0x%08X", (unsigned)glow);
    CHECK(row[0] >> 24U < 2U && row[wide - 1] >> 24U < 2U, "at the end it is 0x%08X", (unsigned)row[0]);
    ui_view_close(view);
}

/** @brief A new strength is reached in a moment. The same state changes nothing. */
static void a_light_changes_softly(void) {
    control_lamp state = round_lamp(0.0F);
    ui_view *const view = opened(&state);
    state.strength = 1.0F;
    CHECK(ui_view_update(view, &state, LATER), "a lit lamp was refused");
    const ui_course fade = *part_of(view, CONTROL_LAMP_LIGHT).course;
    CHECK(fabs(fade.start - LATER) < 1e-9 && !fade.repeats, "it starts at %g", fade.start);
    CHECK(fade.moments[0].opacity <= 0.0F, "it begins at %g", (double)fade.moments[0].opacity);
    CHECK(final_light(view) >= 1.0F, "it ends at %g", (double)final_light(view));
    CHECK(fabs(fade.moments[fade.count - 1].at - 0.18) < 1e-6, "it takes %g", fade.moments[fade.count - 1].at);
    CHECK(ui_view_update(view, &state, LATER + 0.1), "the same state was refused");
    CHECK(fabs(part_of(view, CONTROL_LAMP_LIGHT).course->start - LATER) < 1e-9, "it began again");
    ui_view_close(view);
}

/** @brief Whoever wants less motion sees a change that is over sooner. */
static void less_motion_makes_a_change_shorter(void) {
    control_lamp state = round_lamp(1.0F);
    ui_view *const view = opened(&state);
    state.strength = 0.0F;
    state.still = true;
    CHECK(ui_view_update(view, &state, LATER), "a lamp without motion was refused");
    const ui_course quick = *part_of(view, CONTROL_LAMP_LIGHT).course;
    CHECK(fabs(quick.moments[quick.count - 1].at - 0.08) < 1e-6, "it takes %g", quick.moments[quick.count - 1].at);
    ui_view_close(view);
}

/** @brief A light that changes again on its way goes on from where it is. */
static void a_change_begins_where_the_light_is(void) {
    control_lamp state = round_lamp(0.0F);
    ui_view *const view = opened(&state);
    state.strength = 1.0F;
    CHECK(ui_view_update(view, &state, LATER), "a lit lamp was refused");
    state.strength = 0.0F;
    CHECK(ui_view_update(view, &state, LATER + 0.05), "a lamp that goes out was refused");
    const float from = part_of(view, CONTROL_LAMP_LIGHT).course->moments[0].opacity;
    CHECK(from > 0.2F && from < 0.95F, "it begins at %g", (double)from);
    ui_view_close(view);
}

/** @brief A blinking lamp goes on by itself once a second, or calmly once in three, and stays lit for whoever wants less motion.
 */
static void a_lamp_blinks(void) {
    control_lamp state = round_lamp(1.0F);
    state.blinks = true;
    ui_view *const view = opened(&state);
    const ui_course quick = *part_of(view, CONTROL_LAMP_LIGHT).course;
    CHECK(quick.repeats && fabs(quick.moments[quick.count - 1].at - 1.0) < 1e-6, "%g", quick.moments[quick.count - 1].at);
    CHECK(ui_view_update(view, &state, LATER) && fabs(part_of(view, CONTROL_LAMP_LIGHT).course->start - NOW) < 1e-9,
          "it began again");
    state.calm = true;
    CHECK(ui_view_update(view, &state, LATER), "a calm lamp was refused");
    const ui_course calm = *part_of(view, CONTROL_LAMP_LIGHT).course;
    CHECK(calm.repeats && fabs(calm.moments[calm.count - 1].at - 3.0) < 1e-6, "%g", calm.moments[calm.count - 1].at);
    state.still = true;
    CHECK(ui_view_update(view, &state, LATER + 1.0) && !part_of(view, CONTROL_LAMP_LIGHT).course->repeats,
          "it blinks without motion");
    CHECK(final_light(view) >= 1.0F, "a light of %g", (double)final_light(view));
    ui_view_close(view);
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
        CHECK(!ui_view_update(view, &wrong[index], LATER), "state %d was shown", index);
    }
    CHECK(final_light(view) >= 1.0F, "a light of %g", (double)final_light(view));
    ui_view_close(view);
}

void test_lamp(void) {
    every_metal_has_its_shades();
    a_lamp_that_is_out_is_a_dark_spot();
    a_lamp_follows_its_bed();
    a_lamp_in_a_cap_is_a_hole();
    a_light_has_a_core_and_a_glow();
    a_light_changes_softly();
    less_motion_makes_a_change_shorter();
    a_change_begins_where_the_light_is();
    a_lamp_blinks();
    a_picture_is_kept();
    an_impossible_lamp_is_refused();
}
