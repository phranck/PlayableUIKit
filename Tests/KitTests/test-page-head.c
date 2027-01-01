/**
 * @file test-page-head.c
 * @brief The head of a page: what its key answers, and which heads are refused.
 */
#include "check.h"
#include <compounds/page-head.h>
#include <math.h>

/** @brief Any time. */
#define NOW 100.0
/** @brief An arrow that leads back. */
#define ARROW "M10 2 L4 10 L10 18 Z"
/** @brief Side of the area that arrow lies in. */
#define ARROW_SIDE 20.0F

/**
 * @brief The head of a page on a narrow screen.
 * @return its state, with 4 columns of 80 points
 */
static compound_page_head head_of(void) {
    return (compound_page_head){.raster = {.columns = 4, .unit = 80.0F},
                                .title = "Hören",
                                .text = "Was beim Hören gilt.",
                                .back = {.path = ARROW, .width = ARROW_SIDE, .height = ARROW_SIDE}};
}

/** @brief The key asks for the way back, and the display takes no press. */
static void a_head_leads_back(void) {
    const compound_page_head state = head_of();
    ui_view *const view = ui_view_open(compound_page_head_kind(), NULL);
    CHECK(ui_view_update(view, &state, NOW), "a head was refused");
    ui_press press = {.step = UI_PRESS_DOWN, .x = 42.0F, .y = 28.0F, .time = NOW};
    (void)ui_view_press(view, &press);
    press.step = UI_PRESS_UP;
    const ui_action action = ui_view_press(view, &press);
    CHECK(action.name == COMPOUND_PAGE_HEAD_BACK, "the key answers %u", (unsigned)action.name);
    CHECK(ui_view_part_at(view, 100.0F, 100.0F, NOW) == UI_PART_NONE, "the display takes a press");
    ui_view_close(view);
}

/** @brief Heads nobody can show are refused. */
static void an_impossible_head_is_refused(void) {
    const compound_page_head good = head_of();
    compound_page_head wrong[] = {good, good, good, good, good};
    wrong[0].title = NULL;
    wrong[1].text = NULL;
    wrong[2].raster.columns = COMPOUND_LEAST_COLUMNS - 1;
    wrong[3].raster.unit = NAN;
    wrong[4].back.width = 0.0F;
    ui_view *const view = ui_view_open(compound_page_head_kind(), NULL);
    for (int index = 0; index < 5; index++) {
        CHECK(!ui_view_update(view, &wrong[index], NOW), "head %d was shown", index);
    }
    ui_view_close(view);
}

void test_page_head(void) {
    a_head_leads_back();
    an_impossible_head_is_refused();
}
