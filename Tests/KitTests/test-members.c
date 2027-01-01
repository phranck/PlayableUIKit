/**
 * @file test-members.c
 * @brief A component that consists of others: an invented row of invented buttons, and rows within a row.
 */
#include "check.h"
#include <kit/members.h>
#include <math.h>
#include <string.h>

/** @brief The part of an invented button, and the one that is only there while a pointer is over it. */
enum { FACE = 1, GLOW = 2 };
/** @brief Its action. */
enum { PUSHED = 3 };
/** @brief Most buttons of a row in these tests. */
#define MOST 12
/** @brief Width and height of a button in points. */
#define SIDE 10.0F
/** @brief The time of these tests. */
#define NOW 50.0

/** @brief State of a button. */
typedef struct {
    int shade;   /**< @brief Opacity of its face, 0 to 255. A negative one is refused. */
    double next; /**< @brief When it changes by itself. */
} button;

/** @brief What a button remembers. */
typedef struct {
    int shade;       /**< @brief Opacity of its face. */
    uint32_t number; /**< @brief Number of its picture. */
    bool over;       /**< @brief True while a pointer is over it. */
} button_memory;

/** @brief Buttons that were released. Only one thread runs these tests. */
static int released;
/** @brief The last press a button was told. */
static ui_press seen;

/**
 * @brief Refuses a negative shade.
 * @param given a ::button
 * @return false for one
 */
static bool fits_button(const void *given) { return ((const button *)given)->shade >= 0; }

/**
 * @brief Arranges a button.
 * @param memory  a ::button_memory
 * @param given   a ::button
 * @param time    not read
 * @param letters not read
 * @param parts   receives the face, and the glow while a pointer is over it
 * @return the parts
 */
static ui_arranged arrange_button(void *memory, const void *given, double time, const ui_letters *letters, ui_part *parts) {
    (void)time;
    (void)letters;
    button_memory *const own = memory;
    const button *const state = given;
    own->number = ui_picture_number(own->number, state->shade != own->shade);
    own->shade = state->shade;
    const ui_rect place = {0.0F, 0.0F, SIDE, SIDE};
    parts[0] =
        (ui_part){.name = FACE, .picture = own->number, .place = place, .touch = UI_TOUCH_TAKES, .aid = {.role = UI_AID_BUTTON}};
    parts[1] = (ui_part){.name = GLOW, .place = place};
    return (ui_arranged){own->over ? 2 : 1, state->next};
}

/**
 * @brief Fills the face with its shade.
 * @param memory a ::button_memory
 * @param part   not read
 * @param target the target
 */
static void paint_button(const void *memory, const ui_part *part, ui_target *target) {
    (void)part;
    ui_draw_rect(target, ui_target_area(target), ui_color_dark(((const button_memory *)memory)->shade));
}

/**
 * @brief A button acts when it is lifted or chosen, with the place of the press as its value.
 * @param memory a ::button_memory
 * @param part   its face, or NULL
 * @param press  what happened
 * @return the action
 */
static ui_action press_button(void *memory, const ui_part *part, const ui_press *press) {
    button_memory *const own = memory;
    seen = *press;
    if (press->step == UI_PRESS_OVER || press->step == UI_PRESS_AWAY) {
        own->over = part != NULL;
    }
    const bool acts = press->step == UI_PRESS_UP || press->step == UI_PRESS_CHOSEN;
    return (ui_action){acts ? PUSHED : UI_ACTION_NONE, press->x};
}

/**
 * @brief Counts a released button.
 * @param memory not read
 */
// NOLINTNEXTLINE(readability-non-const-parameter): `ui_kind` prescribes the type
static void close_button(void *memory) {
    (void)memory;
    released++;
}

/** @brief An invented button. */
static const ui_kind BUTTON = {.memory = sizeof(button_memory),
                               .most_parts = 2,
                               .fits = fits_button,
                               .arrange = arrange_button,
                               .paint = paint_button,
                               .press = press_button,
                               .close = close_button};

/** @brief State of a row. */
typedef struct {
    const ui_kind *kind;    /**< @brief What it consists of. */
    const void *each[MOST]; /**< @brief The states of its members. */
    uint32_t numbers[MOST]; /**< @brief Their numbers. */
    int count;              /**< @brief How many there are. */
} row;

/** @brief What a row remembers. */
typedef struct {
    ui_members members; /**< @brief Its members. */
    uint32_t pressed;   /**< @brief The member that was pressed last. */
} row_memory;

/**
 * @brief Accepts every row.
 * @param given not read
 * @return true
 */
static bool fits_row(const void *given) { return given != NULL; }

/**
 * @brief Puts the members side by side.
 * @param memory  a ::row_memory
 * @param given   a ::row
 * @param time    the present time
 * @param letters help of the host with letters
 * @param parts   receives the parts
 * @return the parts
 */
static ui_arranged arrange_row(void *memory, const void *given, double time, const ui_letters *letters, ui_part *parts) {
    row_memory *const own = memory;
    const row *const state = given;
    ui_gathering gathering = ui_members_begin(&own->members, time, letters, parts, MOST);
    for (int index = 0; index < state->count; index++) {
        ui_members_add(&gathering, state->numbers[index], state->kind, state->each[index], SIDE * (float)index, 5.0F);
    }
    return ui_members_end(&gathering);
}

/**
 * @brief Tells which member acts.
 * @param memory a ::row_memory
 * @param part   the part
 * @param press  what happened
 * @return the action of the member
 */
static ui_action press_row(void *memory, const ui_part *part, const ui_press *press) {
    row_memory *const own = memory;
    const ui_answer answer = ui_members_press(&own->members, part, press);
    own->pressed = answer.action.name != UI_ACTION_NONE ? answer.number : own->pressed;
    return (ui_action){answer.action.name, answer.action.name != UI_ACTION_NONE ? (float)answer.number : 0.0F};
}

/** @brief An invented row. */
static const ui_kind ROW = {.memory = sizeof(row_memory),
                            .most_parts = MOST,
                            .fits = fits_row,
                            .arrange = arrange_row,
                            .paint = ui_members_paint,
                            .press = press_row,
                            .close = ui_members_close};

/** @brief A dark and a light button that never change by themselves. */
static const button DARK = {200, INFINITY};
/** @brief The light one. */
static const button LIGHT = {90, INFINITY};

/**
 * @brief Opens a row of a dark and a light button, numbered 1 and 2.
 * @return the view, which ui_view_close() releases
 */
static ui_view *opened(void) {
    const row state = {.kind = &BUTTON, .each = {&DARK, &LIGHT}, .numbers = {1U, 2U}, .count = 2};
    ui_view *const view = ui_view_open(&ROW, NULL);
    CHECK(ui_view_update(view, &state, NOW), "a row was refused");
    return view;
}

/**
 * @brief Paints the face of a button and tells its shade.
 * @param view the row
 * @param name the part
 * @return opacity of its first pixel
 */
static uint32_t shade_of(const ui_view *view, uint32_t name) {
    uint32_t pixels[(int)SIDE * (int)SIDE] = {0U};
    CHECK(ui_view_paint(view, name, 1.0F, (uint8_t *)pixels), "part %u was refused", (unsigned)name);
    return pixels[0] >> 24U;
}

/** @brief The parts of every member are parts of the whole, at the place of the member, and each paints its own picture. */
static void members_become_parts(void) {
    ui_view *const view = opened();
    int count = 0;
    const ui_part *const parts = ui_view_parts(view, &count);
    CHECK(count == 2 && parts[1].name == ui_member_name(2U, FACE), "%d parts", count);
    CHECK(ui_member_number(parts[1].name) == 2U && ui_member_part(parts[1].name) == FACE, "part %u", (unsigned)parts[1].name);
    CHECK(parts[1].place.x == SIDE && parts[1].place.y == 5.0F, "at %g", (double)parts[1].place.x);
    CHECK(shade_of(view, parts[0].name) == 200U && shade_of(view, parts[1].name) == 90U, "the shades are mixed up");
    ui_view_close(view);
}

/** @brief A press reaches its member with the place on that member's own surface, and so does a key. */
static void a_press_reaches_its_member(void) {
    ui_view *const view = opened();
    (void)ui_view_press(view, &(ui_press){.step = UI_PRESS_DOWN, .x = 13.0F, .y = 9.0F, .time = NOW});
    CHECK(seen.x == 3.0F && seen.y == 4.0F, "at %g, %g", (double)seen.x, (double)seen.y);
    const ui_action action = ui_view_press(view, &(ui_press){.step = UI_PRESS_UP, .x = 14.0F, .y = 9.0F, .time = NOW});
    CHECK(action.name == PUSHED && action.value == 2.0F, "action %u of %g", (unsigned)action.name, (double)action.value);
    const ui_press chosen = {.step = UI_PRESS_CHOSEN, .part = ui_member_name(1U, FACE), .time = NOW};
    CHECK(ui_view_press(view, &chosen).value == 1.0F && seen.part == FACE, "a key reached part %u", (unsigned)seen.part);
    ui_view_close(view);
}

/** @brief A pointer that goes on to another member, or beside all of them, has left the one before. */
static void a_pointer_leaves_a_member(void) {
    const row state = {.kind = &BUTTON, .each = {&DARK, &LIGHT}, .numbers = {1U, 2U}, .count = 2};
    ui_view *const view = opened();
    const float places[] = {5.0F, 15.0F, 50.0F};
    const uint32_t glowing[] = {1U, 2U, 0U};
    for (int index = 0; index < UI_COUNT(places); index++) {
        (void)ui_view_press(view, &(ui_press){.step = UI_PRESS_OVER, .x = places[index], .y = 9.0F, .time = NOW});
        CHECK(ui_view_update(view, &state, NOW), "a row was refused");
        int count = 0;
        const ui_part *const parts = ui_view_parts(view, &count);
        uint32_t found = 0U;
        for (int each = 0; each < count; each++) {
            found += ui_member_part(parts[each].name) == GLOW ? ui_member_number(parts[each].name) : 0U;
        }
        CHECK(found == glowing[index], "at %g member %u glows", (double)places[index], (unsigned)found);
    }
    ui_view_close(view);
}

/** @brief A member that goes is released. One that comes back never has the number of a picture that was shown before. */
static void a_member_comes_and_goes(void) {
    ui_view *const view = opened();
    int count = 0;
    const uint32_t first = ui_view_parts(view, &count)[1].picture;
    released = 0;
    const row fewer = {.kind = &BUTTON, .each = {&DARK}, .numbers = {1U}, .count = 1};
    const row again = {.kind = &BUTTON, .each = {&DARK, &DARK}, .numbers = {1U, 2U}, .count = 2};
    CHECK(ui_view_update(view, &fewer, NOW) && released == 1, "%d members released", released);
    CHECK(ui_view_update(view, &again, NOW), "a row was refused");
    CHECK(ui_view_parts(view, &count)[1].picture != first, "picture %u again", (unsigned)first);
    ui_view_close(view);
    CHECK(released == 3, "%d members released", released);
}

/** @brief The whole changes as soon as one of its members does. */
static void the_first_change_counts(void) {
    const button early = {10, NOW + 2.0};
    const button late = {10, NOW + 3.0};
    const row state = {.kind = &BUTTON, .each = {&late, &early, &DARK}, .numbers = {1U, 2U, 3U}, .count = 3};
    ui_view *const view = ui_view_open(&ROW, NULL);
    CHECK(ui_view_update(view, &state, NOW) && ui_view_next(view) == NOW + 2.0, "it changes at %g", ui_view_next(view));
    ui_view_close(view);
}

/** @brief A state a member refuses and more parts than there is room for leave everything as it was. */
static void a_failing_member_changes_nothing(void) {
    ui_view *const view = opened();
    const button wrong = {-1, INFINITY};
    const row refused = {.kind = &BUTTON, .each = {&DARK, &wrong}, .numbers = {1U, 2U}, .count = 2};
    CHECK(!ui_view_update(view, &refused, NOW), "a wrong member was shown");
    int count = 0;
    const ui_part *const parts = ui_view_parts(view, &count);
    CHECK(count == 2 && shade_of(view, parts[1].name) == 90U, "%d parts", count);
    ui_view_close(view);
}

/** @brief A row of rows names every part once, and a press finds its way through all of them. */
static void members_have_members(void) {
    const row inner = {.kind = &BUTTON, .each = {&DARK, &LIGHT}, .numbers = {1U, 2U}, .count = 2};
    const row middle = {.kind = &ROW, .each = {&inner}, .numbers = {7U}, .count = 1};
    const row outer = {.kind = &ROW, .each = {&middle}, .numbers = {127U}, .count = 1};
    ui_view *const view = ui_view_open(&ROW, NULL);
    CHECK(ui_view_update(view, &outer, NOW), "a row of rows was refused");
    int count = 0;
    const uint32_t name = ui_view_parts(view, &count)[1].name;
    CHECK(name == ui_member_name(127U, ui_member_name(7U, ui_member_name(2U, FACE))), "part %u", (unsigned)name);
    CHECK(shade_of(view, name) == 90U, "it is the wrong button");
    const ui_press chosen = {.step = UI_PRESS_CHOSEN, .part = name, .time = NOW};
    CHECK(ui_view_press(view, &chosen).name == PUSHED, "the button did not act");
    ui_view_close(view);
}

/** @brief A trial finds a state that a member refuses, and opens no member for it. */
static void a_trial_only_asks(void) {
    const button wrong = {-1, INFINITY};
    ui_gathering trial = ui_members_trial();
    released = 0;
    ui_members_add(&trial, 1U, &BUTTON, &DARK, 0.0F, 0.0F);
    CHECK(ui_members_fit(&trial), "a good member was refused");
    ui_members_add(&trial, 2U, &BUTTON, &wrong, 0.0F, 0.0F);
    ui_members_add(&trial, 3U, &BUTTON, &LIGHT, 0.0F, 0.0F);
    CHECK(!ui_members_fit(&trial) && trial.members == NULL && released == 0, "a wrong member was accepted");
}

void test_members(void) {
    a_trial_only_asks();
    members_become_parts();
    a_press_reaches_its_member();
    a_pointer_leaves_a_member();
    a_member_comes_and_goes();
    the_first_change_counts();
    a_failing_member_changes_nothing();
    members_have_members();
}
