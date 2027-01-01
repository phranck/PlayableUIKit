/**
 * @file test-plate.c
 * @brief A plate with its grain, its edge and its shadow, and a recess in it.
 */
#include "check.h"
#include <controls/plate.h>
#include <controls/recess.h>
#include <math.h>
#include <string.h>

/** @brief Pixels per point in these tests. */
#define SCALE 2.0F
/** @brief Pixels in a picture of these tests at most. */
#define PIXELS 250000
/** @brief Any time, because nothing here moves. */
#define NOW 100.0
/** @brief Bits of the opacity in a pixel. */
#define OPAQUE 0xFF000000U

/** @brief Memory of a picture. Only one thread runs these tests. */
static uint32_t pixels[PIXELS];

/**
 * @brief The plate of these tests.
 * @return a light one with an edge that floats
 */
static control_plate floating_plate(void) {
    return (control_plate){.lift = CONTROL_PLATE_HIGH, .width = 120.0F, .height = 90.0F, .corner = 14.0F, .edged = true};
}

/**
 * @brief The recess of these tests.
 * @param form how it is made
 * @return one in light metal, as large as a key
 */
static control_recess recess_of(control_recess_form form) {
    return (control_recess){.form = form, .width = 41.0F, .height = 41.0F, .corner = 5.0F};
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

/**
 * @brief Looks for a part.
 * @param view the view
 * @param name its name
 * @return the part, or one without a name
 */
static ui_part part_of(const ui_view *view, uint32_t name) {
    int count = 0;
    const ui_part *const parts = ui_view_parts(view, &count);
    for (int index = 0; index < count; index++) {
        if (parts[index].name == name) {
            return parts[index];
        }
    }
    return (ui_part){.name = UI_PART_NONE};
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

/**
 * @brief A pixel of the last picture.
 * @param wide   pixels in a row
 * @param column its column
 * @param row    its row
 * @return the pixel
 */
static uint32_t pixel_at(int wide, int column, int row) { return pixels[(size_t)row * (size_t)wide + (size_t)column]; }

/** @brief The metal has its color on average, and a grain that never goes far from it. */
static void the_metal_has_a_grain(void) {
    const uint32_t expected[] = {0x7CU, 0x5DU, 0x3EU};
    for (int metal = CONTROL_LIGHT; metal <= CONTROL_DARK; metal++) {
        const control_plate state = {.metal = (control_metal)metal, .width = 100.0F, .height = 100.0F};
        ui_view *const view = opened(control_plate_kind(), &state);
        const int count = painted(view, CONTROL_PLATE_METAL) * 200;
        double sum = 0.0;
        uint32_t least = 0xFFU;
        uint32_t most = 0U;
        for (int index = 0; index < count; index++) {
            const uint32_t gray = pixels[index] & 0xFFU;
            sum += (double)gray;
            least = gray < least ? gray : least;
            most = gray > most ? gray : most;
        }
        const double apart = sum / (double)count - (double)expected[metal];
        CHECK(fabs(apart) < 2.0, "metal %d is %g away from its color", metal, apart);
        CHECK(most - least > 8U && most - least < 40U, "metal %d goes from %u to %u", metal, (unsigned)least, (unsigned)most);
        ui_view_close(view);
    }
}

/** @brief The same plate looks the same every time, and a larger one goes on where it ends. */
static void the_grain_stays_where_it_is(void) {
    control_plate state = {.width = 40.0F, .height = 40.0F};
    ui_view *const view = opened(control_plate_kind(), &state);
    const uint32_t small = pixel_at(painted(view, CONTROL_PLATE_METAL), 30, 50);
    state.width = 60.0F;
    CHECK(ui_view_update(view, &state, NOW), "a wider plate was refused");
    const uint32_t large = pixel_at(painted(view, CONTROL_PLATE_METAL), 30, 50);
    CHECK(small == large, "0x%08X became 0x%08X", (unsigned)small, (unsigned)large);
    ui_view_close(view);
}

/** @brief A plate that lies flat is only metal. One that floats has a shadow behind it and an edge in front. */
static void a_plate_has_the_parts_it_needs(void) {
    control_plate state = floating_plate();
    ui_view *const view = opened(control_plate_kind(), &state);
    int count = 0;
    const ui_part *parts = ui_view_parts(view, &count);
    CHECK(count == 3 && parts[0].name == CONTROL_PLATE_SHADOW && parts[2].name == CONTROL_PLATE_EDGE, "%d parts", count);
    CHECK(parts[0].place.x >= 0.0F && parts[0].place.x + CONTROL_PLATE_ROOM <= parts[1].place.x, "the shadow has no room");
    state.edged = false;
    state.lift = CONTROL_PLATE_FLAT;
    CHECK(ui_view_update(view, &state, NOW), "a flat plate was refused");
    parts = ui_view_parts(view, &count);
    CHECK(count == 1 && parts[0].name == CONTROL_PLATE_METAL, "%d parts", count);
    ui_view_close(view);
}

/** @brief The metal ends at its round corners. */
static void the_corners_are_round(void) {
    const control_plate state = floating_plate();
    ui_view *const view = opened(control_plate_kind(), &state);
    const int wide = painted(view, CONTROL_PLATE_METAL);
    CHECK(pixel_at(wide, 0, 0) == 0U, "the corner is 0x%08X", (unsigned)pixel_at(wide, 0, 0));
    CHECK(pixel_at(wide, wide / 2, 0) >= OPAQUE, "the upper edge is 0x%08X", (unsigned)pixel_at(wide, wide / 2, 0));
    ui_view_close(view);
}

/** @brief The edge is bright at the top, dark at the bottom and clear within. */
static void the_edge_catches_light_from_above(void) {
    const control_plate state = floating_plate();
    ui_view *const view = opened(control_plate_kind(), &state);
    const int wide = painted(view, CONTROL_PLATE_EDGE);
    const uint32_t top = pixel_at(wide, wide / 2, 1);
    const uint32_t bottom = pixel_at(wide, wide / 2, 178);
    CHECK((top & 0xFFU) > 0xA0U && (bottom & 0xFFU) < 0x58U, "from 0x%08X to 0x%08X", (unsigned)top, (unsigned)bottom);
    CHECK(pixel_at(wide, wide / 2, 3) == 0U, "within it is 0x%08X", (unsigned)pixel_at(wide, wide / 2, 3));
    CHECK(pixel_at(wide, 1, 70) == pixel_at(wide, 1, 100), "the side changes in the middle of a high plate");
    ui_view_close(view);
}

/** @brief The shadow of a plate that floats falls downwards and ends within its picture. That of a near one is even. */
static void a_shadow_falls_downwards(void) {
    control_plate state = floating_plate();
    ui_view *const view = opened(control_plate_kind(), &state);
    const int room = (int)(CONTROL_PLATE_ROOM * SCALE);
    int wide = painted(view, CONTROL_PLATE_SHADOW);
    const uint32_t above = pixel_at(wide, wide / 2, room - 8) >> 24U;
    const uint32_t below = pixel_at(wide, wide / 2, room + 180 + 8) >> 24U;
    CHECK(below > above + 60U, "%u above and %u below", (unsigned)above, (unsigned)below);
    CHECK(pixel_at(wide, wide / 2, 0) == 0U, "at the end it is 0x%08X", (unsigned)pixel_at(wide, wide / 2, 0));
    state.lift = CONTROL_PLATE_NEAR;
    CHECK(ui_view_update(view, &state, NOW), "a near plate was refused");
    wide = painted(view, CONTROL_PLATE_SHADOW);
    CHECK(pixel_at(wide, wide / 2, room - 8) == pixel_at(wide, wide / 2, room + 180 + 7), "it is not even");
    ui_view_close(view);
}

/** @brief Only the parts that look different are painted again. */
static void a_plate_keeps_its_pictures(void) {
    control_plate state = floating_plate();
    ui_view *const view = opened(control_plate_kind(), &state);
    const uint32_t shadow = part_of(view, CONTROL_PLATE_SHADOW).picture;
    const uint32_t metal = part_of(view, CONTROL_PLATE_METAL).picture;
    state.metal = CONTROL_DARK;
    CHECK(ui_view_update(view, &state, NOW), "dark metal was refused");
    CHECK(part_of(view, CONTROL_PLATE_SHADOW).picture == shadow, "the shadow was painted for a metal");
    CHECK(part_of(view, CONTROL_PLATE_METAL).picture != metal, "the metal was not painted");
    ui_view_close(view);
}

/** @brief A slot is as dark on every metal and only the light below it follows the metal. */
static void a_slot_is_dark(void) {
    control_recess state = recess_of(CONTROL_SLOT);
    ui_view *const view = opened(control_recess_kind(), &state);
    const int wide = painted(view, CONTROL_RECESS_WALL);
    const uint32_t middle = pixel_at(wide, wide / 2, 47);
    const uint32_t light = pixel_at(wide, wide / 2, 92);
    CHECK(middle >= OPAQUE && (middle & 0xFFU) < 0x18U, "the middle is 0x%08X", (unsigned)middle);
    CHECK(light == 0x1A1A1A1AU, "the light is 0x%08X", (unsigned)light);
    state.metal = CONTROL_DARK;
    CHECK(ui_view_update(view, &state, NOW) && painted(view, CONTROL_RECESS_WALL) == wide, "dark metal was refused");
    CHECK(pixel_at(wide, wide / 2, 47) == middle, "the slot changed to 0x%08X", (unsigned)pixel_at(wide, wide / 2, 47));
    CHECK(pixel_at(wide, wide / 2, 92) == 0x1A0D0D0DU, "the light is 0x%08X", (unsigned)pixel_at(wide, wide / 2, 92));
    ui_view_close(view);
}

/** @brief The wall around a display is one point wide, dark at the top and bright at the bottom. */
static void a_display_has_a_bright_wall(void) {
    const control_recess state = recess_of(CONTROL_DISPLAY_RECESS);
    ui_view *const view = opened(control_recess_kind(), &state);
    const int wide = painted(view, CONTROL_RECESS_WALL);
    const uint32_t top = pixel_at(wide, wide / 2, 4);
    const uint32_t bottom = pixel_at(wide, wide / 2, 89);
    CHECK(pixel_at(wide, wide / 2, 3) == 0U, "above it is 0x%08X", (unsigned)pixel_at(wide, wide / 2, 3));
    CHECK((top & 0xFFU) < 0x30U && (bottom & 0xFFU) > 0x88U, "from 0x%08X to 0x%08X", (unsigned)top, (unsigned)bottom);
    ui_view_close(view);
}

/** @brief The seam around tiles has the color of every seam, and light lies below it. */
static void tiles_lie_in_a_seam(void) {
    const control_recess state = recess_of(CONTROL_SEAMED_RECESS);
    ui_view *const view = opened(control_recess_kind(), &state);
    const int wide = painted(view, CONTROL_RECESS_WALL);
    CHECK(pixel_at(wide, wide / 2, 4) == 0xFF404040U, "the seam is 0x%08X", (unsigned)pixel_at(wide, wide / 2, 4));
    CHECK(pixel_at(wide, wide / 2, 2) == 0U, "above it is 0x%08X", (unsigned)pixel_at(wide, wide / 2, 2));
    CHECK(pixel_at(wide, wide / 2, 91) == 0x40404040U, "below it is 0x%08X", (unsigned)pixel_at(wide, wide / 2, 91));
    ui_view_close(view);
}

/** @brief A hollow for a text only shades the metal, most at its upper edge, and the one to read less than the one to write. */
static void a_text_lies_in_a_hollow(void) {
    const control_recess_form forms[] = {CONTROL_WRITING_RECESS, CONTROL_READING_RECESS};
    uint32_t middle[2] = {0U};
    for (int index = 0; index < 2; index++) {
        const control_recess state = recess_of(forms[index]);
        ui_view *const view = opened(control_recess_kind(), &state);
        const int wide = painted(view, CONTROL_RECESS_WALL);
        middle[index] = pixel_at(wide, wide / 2, 47) >> 24U;
        CHECK(pixel_at(wide, wide / 2, 6) >> 24U > middle[index] + 60U, "the upper edge is 0x%08X",
              (unsigned)pixel_at(wide, wide / 2, 6));
        CHECK(pixel_at(wide, wide / 2, 89) == 0x40404040U, "the light is 0x%08X", (unsigned)pixel_at(wide, wide / 2, 89));
        ui_view_close(view);
    }
    CHECK(middle[0] > middle[1] + 10U && middle[1] > 20U, "%u and %u", (unsigned)middle[0], (unsigned)middle[1]);
}

/** @brief A red seam runs around the hollow somebody writes in, and around no other. */
static void a_hollow_shows_where_somebody_writes(void) {
    control_recess state = recess_of(CONTROL_WRITING_RECESS);
    state.active = true;
    ui_view *const view = opened(control_recess_kind(), &state);
    const uint32_t before = part_of(view, CONTROL_RECESS_WALL).picture;
    int wide = painted(view, CONTROL_RECESS_WALL);
    CHECK(pixel_at(wide, wide / 2, 4) == 0xFFE51917U, "the seam is 0x%08X", (unsigned)pixel_at(wide, wide / 2, 4));
    state.active = false;
    CHECK(ui_view_update(view, &state, NOW) && part_of(view, CONTROL_RECESS_WALL).picture != before, "the red seam stays");
    wide = painted(view, CONTROL_RECESS_WALL);
    CHECK(pixel_at(wide, wide / 2, 4) == 0U, "the seam is 0x%08X", (unsigned)pixel_at(wide, wide / 2, 4));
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
    const control_recess recess = recess_of(CONTROL_SLOT);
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
    the_metal_has_a_grain();
    the_grain_stays_where_it_is();
    a_plate_has_the_parts_it_needs();
    the_corners_are_round();
    the_edge_catches_light_from_above();
    a_shadow_falls_downwards();
    a_plate_keeps_its_pictures();
    a_slot_is_dark();
    a_display_has_a_bright_wall();
    tiles_lie_in_a_seam();
    a_text_lies_in_a_hollow();
    a_hollow_shows_where_somebody_writes();
    impossible_metal_is_refused();
}
