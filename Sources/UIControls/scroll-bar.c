/**
 * @file scroll-bar.c
 * @brief A scroll bar: where its slider stands, and what a hand on it, a click beside it and a key ask the list for.
 */
#include "caps.h"
#include "motion.h"
#include "openings.h"
#include "ring.h"
#include "shades.h"
#include <controls/scroll-bar.h>
#include <kit/kind.h>

/** @brief What of the track shows around the slider, in points. */
#define WALL 1.0F
/** @brief How far beside the track a hand still reaches it, in points. */
#define REACH CONTROL_SCROLL_BAR_REACH
/** @brief Places a slider in the hand has per point. At rest it stands on whole points. */
#define PLACES_IN_HAND 2.0F

_Static_assert(CONTROL_SCROLL_BAR_ROOM >= REACH + CONTROL_RING_ROOM, "The ring of a scroll bar lies within its surface");

/** @brief The piece of the track a slider covers. */
typedef struct {
    float top;    /**< @brief Where it begins, on the surface. */
    float length; /**< @brief Its length in points. */
} span;

/** @brief What a scroll bar remembers. */
typedef struct {
    control_scroll_bar shown;               /**< @brief The last state. */
    uint32_t track;                         /**< @brief Number of the picture of the track, #UI_PICTURE_NONE at first. */
    uint32_t slider;                        /**< @brief Number of the picture of the slider. */
    span place;                             /**< @brief Where the slider lies at rest. */
    bool held;                              /**< @brief True while a hand holds it. */
    float grab;                             /**< @brief How far below its upper end the hand holds it, in points. */
    float hand;                             /**< @brief Where the hand is, on the surface. */
    ui_moment way[CONTROL_PASSAGE_MOMENTS]; /**< @brief The moments of `course`. */
    ui_course course;                       /**< @brief The way of the slider, without a moment while it rests. */
} remembered;

/**
 * @brief The last position there is.
 * @param state the state
 * @return the rows that are never in sight together with the first one, 0 or more
 */
static float last_position(const control_scroll_bar *state) {
    return state->rows > state->seen ? (float)(state->rows - state->seen) : 0.0F;
}

/**
 * @brief Length of the slider. It is as much of the track as the rows in sight are of all rows.
 * @param state the state
 * @return the length in points
 */
static float slider_length(const control_scroll_bar *state) {
    const float share = ui_number_share((float)state->seen / (float)state->rows);
    return fmaxf(roundf(state->height * share), CONTROL_SCROLL_BAR_SHORTEST) - 2.0F * WALL;
}

/**
 * @brief How far the slider can go.
 * @param state the state
 * @return the way in points
 */
static float travel(const control_scroll_bar *state) { return state->height - 2.0F * WALL - slider_length(state); }

/**
 * @brief Where the slider begins at a position.
 * @param state    the state
 * @param position the position, 0 to last_position()
 * @return its exact place on the surface
 */
static float top_at(const control_scroll_bar *state, float position) {
    const float last = last_position(state);
    return CONTROL_SCROLL_BAR_ROOM + WALL + (last > 0.0F ? position / last * travel(state) : 0.0F);
}

/**
 * @brief Where the slider begins for a state. A position behind the last one counts as the last one.
 * @param state the state
 * @return its exact place on the surface, while the slider itself stands on whole points
 */
static float exact_top(const control_scroll_bar *state) { return top_at(state, fminf(state->position, last_position(state))); }

/**
 * @brief The middle of a piece of the track.
 * @param piece the piece
 * @return its place on the surface
 */
static float middle_of(span piece) { return piece.top + piece.length / 2.0F; }

/**
 * @brief Where the slider is seen, on its way or at rest.
 * @param bar  the scroll bar
 * @param time now
 * @return the piece of the track it covers now
 */
static span seen_at(const remembered *bar, double time) {
    if (bar->course.count == 0) {
        return bar->place;
    }
    // A course resizes a part around its middle.
    const ui_moment now = ui_course_at(&bar->course, time);
    const float length = bar->place.length * now.scale_y;
    return (span){middle_of(bar->place) + now.y - length / 2.0F, length};
}

/**
 * @brief Whether a state can be shown, as ui_kind::fits says.
 * @param given the state, a ::control_scroll_bar
 * @return false when a number of it is out of range
 */
static bool fits(const void *given) {
    const control_scroll_bar *const state = given;
    return control_is_metal(state->metal) && state->height >= CONTROL_SCROLL_BAR_SHORTEST &&
           state->height <= UI_LONGEST - 2.0F * CONTROL_SCROLL_BAR_ROOM && state->rows >= 1 && state->seen >= 1 &&
           state->position >= 0.0F && isfinite(state->position) && state->seconds >= 0.0 && isfinite(state->seconds);
}

float control_scroll_bar_travel(const control_scroll_bar *state) {
    return state != NULL && fits(state) ? fmaxf(travel(state), 0.0F) : 0.0F;
}

/**
 * @brief Whether two pieces of the track are the same.
 * @param one   a piece
 * @param other another one
 * @return true when they begin and end at the same places
 */
static bool are_same(span one, span other) {
    return fabsf(one.top - other.top) <= 0.0F && fabsf(one.length - other.length) <= 0.0F;
}

/**
 * @brief Brings the slider to its place and length for a new state, along a course where that takes time.
 * @param bar   the scroll bar with its last state
 * @param state the new state
 * @param time  now
 */
static void follow(remembered *bar, const control_scroll_bar *state, double time) {
    const bool first = bar->track == UI_PICTURE_NONE;
    const float places = bar->held ? PLACES_IN_HAND : 1.0F;
    const span place = {roundf(exact_top(state) * places) / places, slider_length(state)};
    if (!first && are_same(place, bar->place)) {
        return;
    }
    const span from = first ? place : seen_at(bar, time);
    bar->place = place;
    bar->course.count = 0;
    if (state->seconds > 0.0 && !bar->held && !are_same(from, place)) {
        control_passage passage = {control_moment(0.0, 1.0F), control_moment(state->seconds, 1.0F), CONTROL_PACE_GLIDE};
        passage.from.y = middle_of(from) - middle_of(place);
        passage.from.scale_y = from.length / place.length;
        control_passage_moments(&passage, bar->way);
        bar->course = (ui_course){bar->way, CONTROL_PASSAGE_MOMENTS, time, false};
    }
}

/**
 * @brief Arranges a scroll bar, as ui_kind::arrange says.
 * @param memory  the scroll bar
 * @param given   its new state, a ::control_scroll_bar
 * @param time    now
 * @param letters not needed, because a scroll bar has no text
 * @param parts   receives track, slider and, while it is focused, its ring
 * @return the parts
 */
static ui_arranged arrange(void *memory, const void *given, double time, const ui_letters *letters, ui_part *parts) {
    (void)letters;
    remembered *const bar = memory;
    const control_scroll_bar *const state = given;
    const control_scroll_bar *const shown = &bar->shown;
    bar->slider = ui_picture_number(bar->slider, fabsf(slider_length(state) - bar->place.length) > 0.0F);
    follow(bar, state, time);
    if (bar->held && (state->rows != shown->rows || state->seen != shown->seen || fabsf(state->height - shown->height) > 0.0F)) {
        // The same place of the hand means another position now, so the hand takes hold anew.
        bar->grab = bar->hand - exact_top(state);
    }
    bar->track = ui_picture_number(bar->track, state->metal != shown->metal || fabsf(state->height - shown->height) > 0.0F);
    bar->shown = *state;
    const ui_rect track = {CONTROL_SCROLL_BAR_ROOM, CONTROL_SCROLL_BAR_ROOM, CONTROL_SCROLL_BAR_WIDTH, state->height};
    const ui_rect area = ui_rect_grown(track, REACH);
    const float last = last_position(state);
    parts[0] = (ui_part){.name = CONTROL_SCROLL_BAR_AREA,
                         .picture = bar->track,
                         .place = area,
                         .touch = UI_TOUCH_TAKES,
                         .aid = {UI_AID_SLIDER, state->locked, fminf(state->position, last), 0.0F, last}};
    parts[1] = (ui_part){.name = CONTROL_SCROLL_BAR_SLIDER,
                         .picture = bar->slider,
                         .place = {track.x + WALL, bar->place.top, track.w - 2.0F * WALL, bar->place.length},
                         .course = bar->course.count > 0 ? &bar->course : NULL};
    if (state->focused) {
        parts[2] =
            (ui_part){.name = CONTROL_SCROLL_BAR_RING, .picture = bar->track, .place = ui_rect_grown(area, CONTROL_RING_ROOM)};
    }
    return (ui_arranged){state->focused ? 3 : 2, INFINITY};
}

/**
 * @brief Paints a part of a scroll bar, as ui_kind::paint says.
 * @param memory the scroll bar
 * @param part   the part
 * @param target its clear picture
 */
static void paint(const void *memory, const ui_part *part, ui_target *target) {
    const control_scroll_bar *const state = &((const remembered *)memory)->shown;
    const ui_rect whole = ui_target_area(target);
    if (part->name == CONTROL_SCROLL_BAR_AREA) {
        control_draw_track(target, ui_rect_grown(whole, -REACH), state->metal);
    } else if (part->name == CONTROL_SCROLL_BAR_SLIDER) {
        control_draw_slider(target, whole);
    } else {
        control_draw_ring(target, state->metal, CONTROL_RING_AREA_CORNER);
    }
}

/**
 * @brief Tells which position the held slider stands for.
 * @param bar  the scroll bar
 * @param hand where the hand is, on the surface
 * @return the action that asks the list for it, or none for a slider that has no way to go
 */
static ui_action drag(remembered *bar, float hand) {
    const control_scroll_bar *const state = &bar->shown;
    const float way = travel(state);
    bar->hand = hand;
    if (!bar->held || way <= 0.0F) {
        return (ui_action){UI_ACTION_NONE, 0.0F};
    }
    const float share = ui_number_share((hand - bar->grab - top_at(state, 0.0F)) / way);
    return (ui_action){CONTROL_SCROLL_BAR_DRAGGED, share * last_position(state)};
}

/**
 * @brief Asks the list to go on, unless a hand holds the slider.
 * @param bar  the scroll bar
 * @param rows how many rows, backwards for a negative number
 * @return the action
 */
static ui_action turn(const remembered *bar, int rows) {
    return bar->held ? (ui_action){UI_ACTION_NONE, 0.0F} : (ui_action){CONTROL_SCROLL_BAR_TURNED, (float)rows};
}

/**
 * @brief Lets a hand take hold of the slider. One on its way stops where it is seen. A click beside it turns a page to its side.
 * @param bar   the scroll bar
 * @param press where the hand is
 * @return the action
 */
static ui_action take_hold(remembered *bar, const ui_press *press) {
    const span seen = seen_at(bar, press->time);
    if (press->y < seen.top) {
        return turn(bar, -bar->shown.seen);
    }
    if (press->y > seen.top + seen.length) {
        return turn(bar, bar->shown.seen);
    }
    // At rest it stands beside its exact place by a part of a point, which moves nothing.
    const float exact = exact_top(&bar->shown);
    bar->held = true;
    bar->grab = press->y - (fabsf(exact - seen.top) < 1.0F ? exact : seen.top);
    bar->place.top = seen.top;
    bar->course.count = 0;
    return drag(bar, press->y);
}

/**
 * @brief Lets go of the slider.
 * @param bar the scroll bar
 * @return the action that lets the list settle, or none where no hand held it
 */
static ui_action let_go(remembered *bar) {
    const bool held = bar->held;
    bar->held = false;
    return (ui_action){held ? CONTROL_SCROLL_BAR_SETTLED : UI_ACTION_NONE, 0.0F};
}

/**
 * @brief Answers a press, as ui_kind::press says.
 * @param memory the scroll bar
 * @param part   its area, or NULL for a pointer beside it
 * @param press  what happened
 * @return one of the actions of a scroll bar, or none
 */
static ui_action press_bar(void *memory, const ui_part *part, const ui_press *press) {
    (void)part;
    remembered *const bar = memory;
    switch (press->step) {
    case UI_PRESS_DOWN:
        return take_hold(bar, press);
    case UI_PRESS_MOVED:
        return drag(bar, press->y);
    case UI_PRESS_UP:
    case UI_PRESS_CANCELED:
        return let_go(bar);
    case UI_PRESS_RAISED:
        return turn(bar, 1);
    case UI_PRESS_LOWERED:
        return turn(bar, -1);
    case UI_PRESS_RAISED_FAR:
        return turn(bar, bar->shown.seen);
    case UI_PRESS_LOWERED_FAR:
        return turn(bar, -bar->shown.seen);
    case UI_PRESS_MOST:
        return turn(bar, bar->shown.rows);
    case UI_PRESS_LEAST:
        return turn(bar, -bar->shown.rows);
    case UI_PRESS_OVER:
    case UI_PRESS_AWAY:
    case UI_PRESS_ROLLED:
    case UI_PRESS_NOTCHED:
    case UI_PRESS_CHOSEN:
        break;
    }
    return (ui_action){UI_ACTION_NONE, 0.0F};
}

const ui_kind *control_scroll_bar_kind(void) {
    static const ui_kind kind = {
        .memory = sizeof(remembered), .most_parts = 3, .fits = fits, .arrange = arrange, .paint = paint, .press = press_bar};
    return &kind;
}
