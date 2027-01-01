/**
 * @file view.c
 * @brief What all views have in common: their memory, their parts, and which part a press belongs to.
 */
#include <kit/exact.h>
#include <kit/kind.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

struct ui_view {
    const ui_kind *kind; /**< @brief What it shows. */
    ui_letters letters;  /**< @brief Help of the host with letters. */
    void *memory;        /**< @brief What the kind remembers, or NULL when that is nothing. */
    ui_part *parts;      /**< @brief The parts it shows. */
    ui_part *spare;      /**< @brief Room for the next arrangement, so that a refused one leaves the parts alone. */
    int count;           /**< @brief Number of parts it shows. */
    double next;         /**< @brief When it changes by itself. */
    uint32_t held;       /**< @brief Part a pointer or finger went down on, or #UI_PART_NONE. */
    ui_press last;       /**< @brief The last step of that press. */
};

ui_view *ui_view_open(const ui_kind *kind, const ui_letters *letters) {
    ui_view *view = kind != NULL ? calloc(1U, sizeof *view) : NULL;
    if (view == NULL) {
        return NULL;
    }
    const size_t most = (size_t)kind->most_parts;
    view->kind = kind;
    view->letters = letters != NULL ? *letters : (ui_letters){NULL, NULL, NULL};
    view->next = INFINITY;
    view->parts = calloc(most, sizeof *view->parts);
    view->spare = calloc(most, sizeof *view->spare);
    view->memory = kind->memory > 0U ? calloc(1U, kind->memory) : NULL;
    if (view->parts == NULL || view->spare == NULL || (view->memory == NULL && kind->memory > 0U)) {
        // The kind has not seen this memory yet, so it has nothing to release in it
        free(view->memory);
        view->memory = NULL;
        view->kind = NULL;
        ui_view_close(view);
        return NULL;
    }
    return view;
}

void ui_view_close(ui_view *view) {
    if (view == NULL) {
        return;
    }
    if (view->kind != NULL && view->kind->close != NULL) {
        view->kind->close(view->memory);
    }
    free(view->memory);
    free(view->spare);
    free(view->parts);
    free(view);
}

/**
 * @brief Finds a part by its name.
 * @param view the view
 * @param name name of the part
 * @return the part, or NULL when the view does not show it
 */
static const ui_part *part_named(const ui_view *view, uint32_t name) {
    if (name == UI_PART_NONE) {
        return NULL;
    }
    for (int index = 0; index < view->count; index++) {
        if (view->parts[index].name == name) {
            return &view->parts[index];
        }
    }
    return NULL;
}

/**
 * @brief Whether a part takes a press at present.
 * @param part the part, or NULL
 * @return true for one that takes presses and is not disabled
 */
static bool takes_presses(const ui_part *part) { return part != NULL && part->touch == UI_TOUCH_TAKES && !part->aid.disabled; }

/**
 * @brief Whether keys and aids can operate a part at present, wherever it stands and whatever covers it.
 * @param part the part, or NULL
 * @return true for one that is more than decoration or a text, and not disabled
 */
static bool is_operable(const ui_part *part) {
    const ui_aid_role role = part != NULL && !part->aid.disabled ? part->aid.role : UI_AID_NONE;
    return role != UI_AID_NONE && role != UI_AID_TEXT;
}

/**
 * @brief Passes a press on to the kind.
 * @param view  the view
 * @param part  the part it belongs to, or NULL
 * @param press what happened
 * @return the action for the host
 */
static ui_action pass_on(ui_view *view, const ui_part *part, const ui_press *press) {
    return view->kind->press != NULL ? view->kind->press(view->memory, part, press) : (ui_action){UI_ACTION_NONE, 0.0F};
}

/**
 * @brief Takes the press away from a part. What the kind answers is dropped, because nothing the press began may happen.
 * @param view the view
 * @param part the part that holds the press, as it was shown last
 * @param time the present time
 */
static void cancel(ui_view *view, const ui_part *part, double time) {
    ui_press press = view->last;
    press.step = UI_PRESS_CANCELED;
    press.time = time;
    view->held = UI_PART_NONE;
    (void)pass_on(view, part, &press);
}

bool ui_view_update(ui_view *view, const void *state, double time) {
    if (view == NULL || state == NULL || !isfinite(time) || !view->kind->fits(state)) {
        return false;
    }
    const int most = view->kind->most_parts;
    memset(view->spare, 0, (size_t)most * sizeof *view->spare);
    const ui_arranged arranged = view->kind->arrange(view->memory, state, time, &view->letters, view->spare);
    if (arranged.count < 0 || arranged.count > most) {
        return false;
    }
    const ui_part *const held = part_named(view, view->held);
    ui_part *const parts = view->spare;
    view->spare = view->parts;
    view->parts = parts;
    view->count = arranged.count;
    view->next = arranged.next;
    if (held != NULL && !takes_presses(part_named(view, view->held))) {
        cancel(view, held, time);
        view->next = time;
    }
    return true;
}

const ui_part *ui_view_parts(const ui_view *view, int *count) {
    *count = view != NULL ? view->count : 0;
    return *count > 0 ? view->parts : NULL;
}

float ui_view_density(const ui_view *view, uint32_t name) {
    return view != NULL && view->kind->density != NULL ? view->kind->density(view->memory, name) : 0.0F;
}

double ui_view_next(const ui_view *view) { return view != NULL ? view->next : INFINITY; }

void ui_view_paint_on(const ui_view *view, uint32_t name, ui_target *target) {
    const ui_part *const part = part_named(view, name);
    if (part != NULL) {
        view->kind->paint(view->memory, part, target);
    }
}

bool ui_view_paint(const ui_view *view, uint32_t name, float scale, uint8_t *pixels) {
    const ui_part *part = view != NULL ? part_named(view, name) : NULL;
    ui_target target;
    if (part == NULL || part->picture == UI_PICTURE_NONE ||
        !ui_target_open(&target, part->place.w, part->place.h, scale, pixels)) {
        return false;
    }
    view->kind->paint(view->memory, part, &target);
    ui_target_close(&target);
    return true;
}

/**
 * @brief Whether some pixels in a row of two pictures differ.
 * @param one   the first of these pixels
 * @param other the same of the other picture
 * @param count number of pixels
 * @return true when at least one does
 */
static bool differ(const uint8_t *one, const uint8_t *other, int count) {
    return memcmp(one, other, (size_t)count * UI_PIXEL_BYTES) != 0;
}

ui_pixel_area ui_pixels_changed(const uint8_t *before, const uint8_t *after, int columns, int rows) {
    if (after == NULL || columns < 1 || rows < 1) {
        return (ui_pixel_area){0, 0, 0, 0};
    }
    if (before == NULL) {
        return (ui_pixel_area){0, 0, columns, rows};
    }
    const size_t row = (size_t)columns * UI_PIXEL_BYTES;
    int top = rows;
    int bottom = 0;
    int left = columns;
    int right = 0;
    for (int y = 0; y < rows; y++) {
        const uint8_t *const one = &before[(size_t)y * row];
        const uint8_t *const other = &after[(size_t)y * row];
        if (!differ(one, other, columns)) {
            continue;
        }
        top = top < y ? top : y;
        bottom = y + 1;
        // Only pixels outside of what is found already can make it wider
        int first = 0;
        while (first < left && !differ(&one[(size_t)first * UI_PIXEL_BYTES], &other[(size_t)first * UI_PIXEL_BYTES], 1)) {
            first++;
        }
        left = first;
        int end = columns;
        while (end > right && !differ(&one[(size_t)(end - 1) * UI_PIXEL_BYTES], &other[(size_t)(end - 1) * UI_PIXEL_BYTES], 1)) {
            end--;
        }
        right = end;
    }
    return bottom > 0 ? (ui_pixel_area){left, top, right - left, bottom - top} : (ui_pixel_area){0, 0, 0, 0};
}

/**
 * @brief A number between two others.
 * @param one   the number at 0
 * @param other the number at 1
 * @param share how far it is from the first one, 0 to 1
 * @return the number
 */
static float between(float one, float other, float share) { return one + (other - one) * share; }

ui_moment ui_moment_between(const ui_moment *from, const ui_moment *to, float share) {
    return (ui_moment){0.0,
                       between(from->x, to->x, share),
                       between(from->y, to->y, share),
                       between(from->scale_x, to->scale_x, share),
                       between(from->scale_y, to->scale_y, share),
                       between(from->angle, to->angle, share),
                       between(from->opacity, to->opacity, share)};
}

ui_moment ui_course_at(const ui_course *course, double time) {
    const ui_moment *const moments = course->moments;
    const double whole = moments[course->count - 1].at;
    double elapsed = time - course->start;
    if (course->repeats && elapsed > whole && whole > 0.0) {
        elapsed = fmod(elapsed, whole);
    }
    if (!(elapsed > 0.0)) {
        return moments[0];
    }
    for (int index = 1; index < course->count; index++) {
        const ui_moment *const from = &moments[index - 1];
        const ui_moment *const to = &moments[index];
        if (elapsed < to->at) {
            ui_moment moment = ui_moment_between(from, to, (float)((elapsed - from->at) / (to->at - from->at)));
            moment.at = elapsed;
            return moment;
        }
    }
    return moments[course->count - 1];
}

uint32_t ui_picture_number(uint32_t last, bool changed) {
    const uint32_t number = changed ? last + 1U : last;
    return number != UI_PICTURE_NONE ? number : UI_PICTURE_NONE + 1U;
}

/**
 * @brief Whether a part is seen at a point. The point takes the way of the course back, so it is compared with the place at rest.
 * @param part the part
 * @param x    the point on the surface
 * @param y    the same downwards
 * @param time when
 * @return true when it is
 */
static bool covers(const ui_part *part, float x, float y, double time) {
    const ui_rect place = part->place;
    if (part->course == NULL) {
        return ui_rect_contains(place, x, y);
    }
    const ui_moment moment = ui_course_at(part->course, time);
    if (moment.opacity <= 0.0F || fabsf(moment.scale_x) <= 0.0F || fabsf(moment.scale_y) <= 0.0F) {
        return false;
    }
    const float middle_x = place.x + place.w / 2.0F;
    const float middle_y = place.y + place.h / 2.0F;
    const float across = x - moment.x - middle_x;
    const float down = y - moment.y - middle_y;
    const double angle = ui_exact_radians(moment.angle);
    const float cosine = (float)ui_exact_cosine(angle);
    const float sine = (float)ui_exact_sine(angle);
    return ui_rect_contains(place, middle_x + (across * cosine + down * sine) / moment.scale_x,
                            middle_y + (down * cosine - across * sine) / moment.scale_y);
}

/**
 * @brief Finds the front part a press can reach.
 * @param view the view, or NULL
 * @param x place on the surface
 * @param y the same downwards
 * @param time when, on the clock of the view
 * @return the part that takes the press, or NULL for none
 */
static const ui_part *part_at(const ui_view *view, float x, float y, double time) {
    for (int index = view != NULL ? view->count - 1 : -1; index >= 0; index--) {
        const ui_part *part = &view->parts[index];
        if (part->touch != UI_TOUCH_PASSES && covers(part, x, y, time)) {
            return takes_presses(part) ? part : NULL;
        }
    }
    return NULL;
}

uint32_t ui_view_part_at(const ui_view *view, float x, float y, double time) {
    const ui_part *const part = part_at(view, x, y, time);
    return part != NULL ? part->name : UI_PART_NONE;
}

ui_action ui_view_press(ui_view *view, const ui_press *press) {
    const ui_action nothing = {UI_ACTION_NONE, 0.0F};
    if (view == NULL || press == NULL) {
        return nothing;
    }
    const ui_part *part = NULL;
    switch (press->step) {
    case UI_PRESS_OVER:
    case UI_PRESS_ROLLED:
    case UI_PRESS_NOTCHED:
        part = part_at(view, press->x, press->y, press->time);
        break;
    case UI_PRESS_AWAY:
        break;
    case UI_PRESS_DOWN:
        if (view->held != UI_PART_NONE) {
            cancel(view, part_named(view, view->held), press->time);
        }
        part = part_at(view, press->x, press->y, press->time);
        view->held = part != NULL ? part->name : UI_PART_NONE;
        view->last = *press;
        break;
    case UI_PRESS_MOVED:
        part = part_named(view, view->held);
        view->last = *press;
        break;
    case UI_PRESS_UP:
    case UI_PRESS_CANCELED:
        part = part_named(view, view->held);
        view->held = UI_PART_NONE;
        break;
    case UI_PRESS_CHOSEN:
    case UI_PRESS_RAISED:
    case UI_PRESS_LOWERED:
    case UI_PRESS_RAISED_FAR:
    case UI_PRESS_LOWERED_FAR:
    case UI_PRESS_MOST:
    case UI_PRESS_LEAST:
        part = part_named(view, press->part);
        return is_operable(part) ? pass_on(view, part, press) : nothing;
    }
    return part != NULL || press->step == UI_PRESS_OVER || press->step == UI_PRESS_AWAY ? pass_on(view, part, press) : nothing;
}
