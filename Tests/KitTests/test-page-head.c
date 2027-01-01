/**
 * @file test-page-head.c
 * @brief The head of a page: where its key and its display lie, what it answers, and when its title runs.
 */
#include "check.h"
#include <compounds/page-head.h>
#include <displays/pane.h>
#include <math.h>
#include <ui/member.h>

/** @brief Any time. */
#define NOW 100.0
/** @brief How much two places may differ, in points. */
#define EXACT 0.001F
/** @brief An arrow that leads back. */
#define ARROW "M10 2 L4 10 L10 18 Z"
/** @brief Side of the area that arrow lies in. */
#define ARROW_SIDE 20.0F
/** @brief A title that is longer than the display. */
#define ENDLESS "Benachrichtigungen, wenn ein Podcast auf Sendung geht oder eine Folge erscheint"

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

/**
 * @brief A part of a member.
 * @param view   the head
 * @param member number of the member
 * @param name   name the part has within it
 * @return the part, all 0 when it is not there
 */
static ui_part part_of(const ui_view *view, uint32_t member, uint32_t name) {
    int count = 0;
    const ui_part *const parts = ui_view_parts(view, &count);
    for (int index = 0; index < count; index++) {
        if (parts[index].name == ui_member_name(member, name)) {
            return parts[index];
        }
    }
    return (ui_part){0};
}

/** @brief The key stands above the display, and the display is as wide as the field. */
static void a_head_has_its_places(void) {
    const compound_page_head state = head_of();
    ui_view *const view = ui_view_open(compound_page_head_kind(), NULL);
    CHECK(ui_view_update(view, &state, NOW), "a head was refused");
    CHECK(fabsf(compound_page_head_height(&state) - 183.0F) < EXACT, "it is %g high", (double)compound_page_head_height(&state));
    const ui_part glass = part_of(view, COMPOUND_PAGE_HEAD_SCREEN, DISPLAY_PANE_FRAME);
    CHECK(fabsf(glass.place.x - 6.0F) < EXACT && fabsf(glass.place.y - 61.0F) < EXACT, "the display begins at %g",
          (double)glass.place.y);
    CHECK(fabsf(glass.place.w - 324.5F) < EXACT && fabsf(glass.place.h - 128.0F) < EXACT, "it is %g wide", (double)glass.place.w);
    CHECK(glass.aid.role == UI_AID_TEXT, "aids do not read it");
    ui_press press = {.step = UI_PRESS_DOWN, .x = 42.0F, .y = 28.0F, .time = NOW};
    (void)ui_view_press(view, &press);
    press.step = UI_PRESS_UP;
    const ui_action action = ui_view_press(view, &press);
    CHECK(action.name == COMPOUND_PAGE_HEAD_BACK, "the key answers %u", (unsigned)action.name);
    CHECK(ui_view_part_at(view, 100.0F, 100.0F, NOW) == UI_PART_NONE, "the display takes a press");
    ui_view_close(view);
}

/** @brief A page nothing leads back from has the display alone. */
static void a_first_page_has_no_key(void) {
    compound_page_head state = head_of();
    ui_view *const view = ui_view_open(compound_page_head_kind(), NULL);
    CHECK(ui_view_update(view, &state, NOW), "a head was refused");
    state.back = (control_outline){0};
    CHECK(ui_view_update(view, &state, NOW), "a head without a key was refused");
    CHECK(fabsf(compound_page_head_height(&state) - 128.0F) < EXACT, "it is %g high", (double)compound_page_head_height(&state));
    CHECK(fabsf(part_of(view, COMPOUND_PAGE_HEAD_SCREEN, DISPLAY_PANE_FRAME).place.y - 6.0F) < EXACT, "the display lies lower");
    CHECK(ui_view_part_at(view, 42.0F, 28.0F, NOW) == UI_PART_NONE, "its key is still there");
    ui_view_close(view);
}

/**
 * @brief When a head changes by itself.
 * @param state the head
 * @return the time, infinite for one that rests, or 0 for one that is refused
 */
static double next_of(const compound_page_head *state) {
    ui_view *const view = ui_view_open(compound_page_head_kind(), NULL);
    const double next = ui_view_update(view, state, NOW) ? ui_view_next(view) : 0.0;
    ui_view_close(view);
    return next;
}

/** @brief A long title runs, but not for whoever wants less motion. */
static void a_long_title_runs(void) {
    compound_page_head state = head_of();
    CHECK(isinf(next_of(&state)), "a short title runs");
    state.title = ENDLESS;
    CHECK(next_of(&state) > NOW && isfinite(next_of(&state)), "a long title rests");
    state.still = true;
    CHECK(isinf(next_of(&state)), "it runs all the same");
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
    a_head_has_its_places();
    a_first_page_has_no_key();
    a_long_title_runs();
    an_impossible_head_is_refused();
}
