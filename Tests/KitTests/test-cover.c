/**
 * @file test-cover.c
 * @brief When the initial of a cover is painted again, and which covers are refused.
 */
#include "check.h"
#include <compounds/cover.h>
#include <math.h>

/** @brief Any time. */
#define NOW 100.0
/** @brief Side of the cover in points. */
#define SIDE 64.0F

/** @brief An initial is only painted again when it looks different. */
static void an_initial_is_painted_once(void) {
    display_initial state = {.text = "I", .side = SIDE};
    ui_view *const view = ui_view_open(display_initial_kind(), NULL);
    CHECK(ui_view_update(view, &state, NOW), "an initial was refused");
    const uint32_t first = part_named(view, DISPLAY_INITIAL_FACE).picture;
    CHECK(ui_view_update(view, &state, NOW) && part_named(view, DISPLAY_INITIAL_FACE).picture == first, "it was painted again");
    state.phosphor = DISPLAY_AMBER;
    CHECK(ui_view_update(view, &state, NOW) && part_named(view, DISPLAY_INITIAL_FACE).picture != first, "its color stays");
    ui_view_close(view);
}

/** @brief Covers nobody can show are refused. */
static void an_impossible_cover_is_refused(void) {
    const compound_cover good = {.initial = "P", .side = SIDE};
    ui_view *const view = ui_view_open(compound_cover_kind(), NULL);
    CHECK(ui_view_update(view, &good, NOW), "a cover was refused");
    const compound_cover wrong[] = {
        {.side = SIDE}, {.initial = "P", .side = NAN}, {.initial = "P", .side = SIDE, .corner = -1.0F}};
    for (int index = 0; index < 3; index++) {
        CHECK(!ui_view_update(view, &wrong[index], NOW), "cover %d was shown", index);
    }
    ui_view_close(view);
}

void test_cover(void) {
    an_initial_is_painted_once();
    an_impossible_cover_is_refused();
}
