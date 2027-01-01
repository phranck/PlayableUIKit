/**
 * @file test-key.c
 * @brief A key: how it looks up and down, what a press on it does, and when it asks its host for something.
 */
#include "check.h"
#include <controls/key.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

/** @brief Pixels per point in these tests. */
#define SCALE 2.0F
/** @brief Most pixels a side of a key in these tests has. */
#define PIXELS 200
/** @brief The time of these tests in seconds. */
#define NOW 100.0

/** @brief Memory of a picture. Only one thread runs these tests. */
static uint32_t pixels[PIXELS * PIXELS];

/** @brief A gray key with a dish in light metal. */
static const control_key DISH = {.width = CONTROL_DISH_SIDE, .height = CONTROL_DISH_SIDE};
/** @brief A key of the toolbar in light metal. */
static const control_key OVAL = {.shape = CONTROL_OVAL, .width = CONTROL_OVAL_WIDTH, .height = CONTROL_OVAL_HEIGHT};

/**
 * @brief Opens a key and shows a state.
 * @param state the state
 * @return the view, which ui_view_close() releases
 */
static ui_view *opened(const control_key *state) {
    ui_view *view = ui_view_open(control_key_kind(), NULL);
    CHECK(ui_view_update(view, state, NOW), "a key was refused");
    return view;
}

/**
 * @brief The key itself, which is always the first part.
 * @param view the view
 * @return the part
 */
static ui_part cap_of(const ui_view *view) {
    int count = 0;
    const ui_part *const parts = ui_view_parts(view, &count);
    CHECK(count >= 1 && parts[0].name == CONTROL_KEY_CAP, "%d parts", count);
    return parts[0];
}

/**
 * @brief Reports a step of a pointer.
 * @param view the view
 * @param step what it did
 * @param x    where, on the surface
 * @return the name of the action
 */
static uint32_t point(ui_view *view, ui_press_step step, float x) {
    const ui_press press = {.step = step, .x = x, .y = CONTROL_KEY_ROOM + 10.0F, .time = NOW};
    return ui_view_press(view, &press).name;
}

/**
 * @brief How bright a key is in its middle column.
 * @param view  the view
 * @param share how far down, 0 for its upper edge to 1
 * @return red of that pixel, 0 to 255
 */
static int light_at(const ui_view *view, float share) {
    const ui_part cap = cap_of(view);
    CHECK(ui_view_paint(view, CONTROL_KEY_CAP, SCALE, (uint8_t *)pixels), "the key was refused");
    const int wide = ui_pixels_of(cap.place.w, SCALE);
    const int high = ui_pixels_of(cap.place.h, SCALE);
    const uint32_t pixel = pixels[(int)(share * (float)(high - 1)) * wide + wide / 2];
    CHECK(pixel >> 24U == 0xFFU, "0x%08X is not opaque", (unsigned)pixel);
    return (int)(pixel >> 16U & 0xFFU);
}

/**
 * @brief Shows a state and tells how bright the key is above its middle.
 * @param view  the view
 * @param state the state
 * @return red of that pixel, 0 to 255
 */
static int shown_light(ui_view *view, const control_key *state) {
    CHECK(ui_view_update(view, state, NOW), "a key was refused");
    return light_at(view, 0.3F);
}

/** @brief The dish is hollow, and the light comes from above: it is darkest at its top and brightest at its bottom. */
static void a_dish_is_brightest_below(void) {
    ui_view *const view = opened(&DISH);
    const int top = light_at(view, 0.2F);
    const int middle = light_at(view, 0.5F);
    const int bottom = light_at(view, 0.88F);
    CHECK(top + 20 < middle && middle + 20 < bottom, "%d, %d and %d", top, middle, bottom);
    ui_view_close(view);
}

/** @brief An oval bulges: it is brighter above its middle than below. */
static void an_oval_is_brightest_above(void) {
    ui_view *const view = opened(&OVAL);
    const int top = light_at(view, 0.25F);
    const int bottom = light_at(view, 0.75F);
    CHECK(top > bottom + 30, "%d above and %d below", top, bottom);
    ui_view_close(view);
}

/** @brief A key that is down is darker, and on dark metal a key gets darker with it. Down, the one with a dish always looks the
 * same. */
static void a_key_darkens(void) {
    control_key state = DISH;
    ui_view *const view = opened(&state);
    const int up = shown_light(view, &state);
    state.down = true;
    const int down = shown_light(view, &state);
    state.metal = CONTROL_DARK;
    const int dark_down = shown_light(view, &state);
    state.down = false;
    const int dark_up = shown_light(view, &state);
    CHECK(down < up * 8 / 10, "%d up and %d down", up, down);
    CHECK(dark_up < up && dark_up > up * 8 / 10, "%d on light metal and %d on dark", up, dark_up);
    CHECK(abs(dark_down - down) <= 1, "down %d on light metal and %d on dark", down, dark_down);
    ui_view_close(view);
}

/** @brief Every color of a key looks different, and the red one is red. */
static void a_key_has_its_color(void) {
    control_key state = DISH;
    ui_view *const view = opened(&state);
    state.color = CONTROL_RED_CAP;
    CHECK(shown_light(view, &state) > 0xB0, "red is %d", shown_light(view, &state));
    const int wide = ui_pixels_of(CONTROL_DISH_SIDE, SCALE);
    const uint32_t middle = pixels[(size_t)(wide / 2) * (size_t)wide + (size_t)(wide / 2)];
    CHECK((middle >> 16U & 0xFFU) > (middle & 0xFFU) + 60U, "the middle is 0x%08X", (unsigned)middle);
    ui_view_close(view);
}

/**
 * @brief Opens a round or square cap in light metal.
 * @param shape which of them
 * @param down  whether it is down
 * @return the view, which ui_view_close() releases
 */
static ui_view *opened_cap(control_key_shape shape, bool down) {
    const control_key state = {.shape = shape, .width = CONTROL_CAP_SIDE, .height = CONTROL_CAP_SIDE, .down = down};
    return opened(&state);
}

/**
 * @brief The pixel in the middle row of a painted cap.
 * @param view   the view
 * @param points distance from the left edge of its picture
 * @return the pixel
 */
static uint32_t beside(const ui_view *view, float points) {
    CHECK(ui_view_paint(view, CONTROL_KEY_CAP, SCALE, (uint8_t *)pixels), "the cap was refused");
    const int wide = ui_pixels_of(cap_of(view).place.w, SCALE);
    return pixels[wide / 2 * wide + (int)(points * SCALE)];
}

/** @brief A round and a square cap lie in a dark seam, which is the same around both. */
static void a_cap_lies_in_a_seam(void) {
    const control_key_shape shapes[] = {CONTROL_ROUND, CONTROL_SQUARE};
    for (int index = 0; index < 2; index++) {
        ui_view *const view = opened_cap(shapes[index], false);
        CHECK(beside(view, 2.0F) == 0xFF404040U, "the seam is 0x%08X", (unsigned)beside(view, 2.0F));
        CHECK(beside(view, 0.0F) == 0U, "beside it is 0x%08X", (unsigned)beside(view, 0.0F));
        ui_view_close(view);
    }
}

/** @brief The edge of a square cap is brightest at the top, the same at both sides, a little darker than the face there, and
 * darkest at the bottom. */
static void a_square_cap_slopes_away_from_the_light(void) {
    ui_view *const view = opened_cap(CONTROL_SQUARE, false);
    const uint32_t left = beside(view, 4.0F) & 0xFFU;
    const uint32_t right = beside(view, CONTROL_CAP_SIDE + 2.0F) & 0xFFU;
    const uint32_t face = beside(view, 20.0F) & 0xFFU;
    const int top = light_at(view, 0.08F);
    const int bottom = light_at(view, 0.92F);
    CHECK(left == right && left + 10U < face, "%u and %u beside a face of %u", (unsigned)left, (unsigned)right, (unsigned)face);
    CHECK(top > (int)face + 30 && bottom + 20 < (int)left, "%d at the top and %d at the bottom", top, bottom);
    ui_view_close(view);
}

/** @brief A square cap that is down is evenly dimmed and has no slope. */
static void a_square_cap_loses_its_slope(void) {
    ui_view *const view = opened_cap(CONTROL_SQUARE, true);
    const uint32_t edge = beside(view, 4.0F) & 0xFFU;
    const uint32_t face = beside(view, 20.0F) & 0xFFU;
    CHECK(edge <= face && edge + 4U > face && face < 0xA0U, "%u at the edge of a face of %u", (unsigned)edge, (unsigned)face);
    ui_view_close(view);
}

/** @brief A round cap that is down is hollow: dark at the top, and light falls on its lower edge. */
static void a_round_cap_is_hollow_when_it_is_down(void) {
    ui_view *const up = opened_cap(CONTROL_ROUND, false);
    ui_view *const down = opened_cap(CONTROL_ROUND, true);
    CHECK(light_at(down, 0.1F) + 40 < light_at(up, 0.1F), "%d at the top", light_at(down, 0.1F));
    CHECK(light_at(down, 0.94F) > light_at(up, 0.94F) + 20, "%d at the bottom", light_at(down, 0.94F));
    ui_view_close(up);
    ui_view_close(down);
}

/** @brief A cap has the color of its metal or its own, which is deeper on dark metal. */
static void a_cap_follows_the_metal(void) {
    control_key state = {.shape = CONTROL_SQUARE, .width = CONTROL_CAP_SIDE, .height = CONTROL_CAP_SIDE};
    ui_view *const view = opened(&state);
    for (int index = CONTROL_GRAY_CAP; index <= CONTROL_WHITE_DISPLAY_CAP; index++) {
        state.color = (control_cap_color)index;
        state.metal = CONTROL_LIGHT;
        const int light = shown_light(view, &state);
        state.metal = CONTROL_MEDIUM;
        const int medium = shown_light(view, &state);
        state.metal = CONTROL_DARK;
        const int dark = shown_light(view, &state);
        CHECK(light > medium + 5 && medium > dark + 5, "color %d is %d, %d and %d", index, light, medium, dark);
    }
    ui_view_close(view);
}

/** @brief A key looks pressed in the very next picture, follows the pointer out and back in, and acts when it is let go. */
static void a_key_acts_when_it_is_let_go(void) {
    ui_view *const view = opened(&DISH);
    const uint32_t up = cap_of(view).picture;
    CHECK(point(view, UI_PRESS_DOWN, 20.0F) == UI_ACTION_NONE, "it acted too early");
    CHECK(ui_view_update(view, &DISH, NOW) && cap_of(view).picture != up && cap_of(view).course == NULL,
          "it does not look pressed");
    const uint32_t down = cap_of(view).picture;
    (void)point(view, UI_PRESS_MOVED, 100.0F);
    CHECK(ui_view_update(view, &DISH, NOW) && cap_of(view).picture != down, "it stays down without the pointer");
    (void)point(view, UI_PRESS_MOVED, 20.0F);
    CHECK(point(view, UI_PRESS_UP, 20.0F) == CONTROL_KEY_PRESSED, "it did not act");
    CHECK(point(view, UI_PRESS_UP, 20.0F) == UI_ACTION_NONE, "it acted twice");
    ui_view_close(view);
}

/** @brief A key does nothing when the pointer is lifted beside it or the system takes the press away. */
static void a_press_can_be_taken_back(void) {
    ui_view *const view = opened(&DISH);
    (void)point(view, UI_PRESS_DOWN, 20.0F);
    (void)point(view, UI_PRESS_MOVED, 100.0F);
    CHECK(point(view, UI_PRESS_UP, 100.0F) == UI_ACTION_NONE, "it acted beside the key");
    const uint32_t up = cap_of(view).picture;
    (void)point(view, UI_PRESS_DOWN, 20.0F);
    CHECK(point(view, UI_PRESS_CANCELED, 20.0F) == UI_ACTION_NONE, "it acted for a canceled press");
    CHECK(ui_view_update(view, &DISH, NOW) && cap_of(view).picture == up, "it stays down");
    ui_view_close(view);
}

/** @brief A key that acts at once does so when it goes down, and only then. */
static void a_key_can_act_at_once(void) {
    control_key state = DISH;
    state.at_once = true;
    ui_view *const view = opened(&state);
    CHECK(point(view, UI_PRESS_DOWN, 20.0F) == CONTROL_KEY_PRESSED, "it did not act");
    (void)point(view, UI_PRESS_MOVED, 100.0F);
    CHECK(point(view, UI_PRESS_MOVED, 20.0F) == UI_ACTION_NONE, "it acted on the way back");
    CHECK(point(view, UI_PRESS_UP, 20.0F) == UI_ACTION_NONE, "it acted twice");
    ui_view_close(view);
}

/** @brief A key of the keyboard and an aid operate it as a button. A locked key takes nothing. */
static void a_key_can_be_locked(void) {
    control_key state = DISH;
    ui_view *const view = opened(&state);
    const ui_press chosen = {.step = UI_PRESS_CHOSEN, .part = CONTROL_KEY_CAP, .time = NOW};
    CHECK(cap_of(view).aid.role == UI_AID_BUTTON, "its role is %d", (int)cap_of(view).aid.role);
    CHECK(ui_view_press(view, &chosen).name == CONTROL_KEY_PRESSED, "it did not act for an aid");
    state.locked = true;
    CHECK(ui_view_update(view, &state, NOW) && cap_of(view).aid.disabled, "it is not locked");
    CHECK(ui_view_press(view, &chosen).name == UI_ACTION_NONE, "a locked key acted for an aid");
    CHECK(point(view, UI_PRESS_DOWN, 20.0F) == UI_ACTION_NONE && point(view, UI_PRESS_UP, 20.0F) == UI_ACTION_NONE,
          "a locked key acted");
    ui_view_close(view);
}

/** @brief The key the keyboard operates has a ring around it, in front of it and within the surface. */
static void a_focused_key_has_a_ring(void) {
    control_key state = DISH;
    state.focused = true;
    ui_view *const view = opened(&state);
    int count = 0;
    const ui_part *const parts = ui_view_parts(view, &count);
    CHECK(count == 2 && parts[1].name == CONTROL_KEY_RING, "%d parts", count);
    CHECK(parts[1].place.x >= 0.0F && parts[1].place.w > CONTROL_DISH_SIDE, "it begins at %g", (double)parts[1].place.x);
    CHECK(ui_view_paint(view, CONTROL_KEY_RING, SCALE, (uint8_t *)pixels), "the ring was refused");
    const int wide = ui_pixels_of(parts[1].place.w, SCALE);
    CHECK(pixels[wide + wide / 2] == 0xFFE9EBECU, "the ring is 0x%08X", (unsigned)pixels[wide + wide / 2]);
    CHECK(pixels[wide / 2 * wide + wide / 2] == 0U, "the key is covered");
    ui_view_close(view);
}

/** @brief A picture is painted again only when it looks different. */
static void a_picture_of_a_key_is_kept(void) {
    control_key state = DISH;
    ui_view *const view = opened(&state);
    const uint32_t first = cap_of(view).picture;
    state.focused = true;
    state.locked = true;
    CHECK(ui_view_update(view, &state, NOW) && cap_of(view).picture == first, "painted for a ring");
    state.metal = CONTROL_MEDIUM;
    CHECK(ui_view_update(view, &state, NOW) && cap_of(view).picture != first, "the old picture for another metal");
    ui_view_close(view);
}

/** @brief A state nobody can show is refused. */
static void an_impossible_key_is_refused(void) {
    ui_view *const view = opened(&DISH);
    control_key wrong[] = {DISH, DISH, DISH, DISH, DISH};
    wrong[0].width = 0.0F;
    wrong[1].height = NAN;
    wrong[2].width = UI_LONGEST;
    memset(&wrong[3].shape, 0x11, sizeof wrong[3].shape);
    memset(&wrong[4].color, 0x11, sizeof wrong[4].color);
    for (int index = 0; index < 5; index++) {
        CHECK(!ui_view_update(view, &wrong[index], NOW), "state %d was shown", index);
    }
    ui_view_close(view);
}

void test_key(void) {
    a_dish_is_brightest_below();
    an_oval_is_brightest_above();
    a_key_darkens();
    a_key_has_its_color();
    a_cap_lies_in_a_seam();
    a_square_cap_slopes_away_from_the_light();
    a_square_cap_loses_its_slope();
    a_round_cap_is_hollow_when_it_is_down();
    a_cap_follows_the_metal();
    a_key_acts_when_it_is_let_go();
    a_press_can_be_taken_back();
    a_key_can_act_at_once();
    a_key_can_be_locked();
    a_focused_key_has_a_ring();
    a_picture_of_a_key_is_kept();
    an_impossible_key_is_refused();
}
