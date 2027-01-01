/**
 * @file examples.c
 * @brief Keeps the examples, arranges them and lets them answer.
 */
#include "examples.h"
#include "checksum.h"
#include "making.h"
#include <controls/plate.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

/** @brief Pixels of a side of the square picture. */
#define ICON_SIDE 128
/** @brief Pixels of the longer side of the wide picture. */
#define FLAG_WIDTH 144
/** @brief Pixels of its shorter side. */
#define FLAG_HEIGHT 102
/** @brief Pixels of a stripe in both. */
#define STRIPE 32
/** @brief Red of every second stripe. The others have none. */
#define STRIPE_RED 200
/** @brief Pixels of the larger one of both pictures. */
#define PICTURE_PIXELS ((size_t)ICON_SIDE * ICON_SIDE)

const control_outline EXAMPLE_BACK = {
    .path = "M15.4 4.6 L8 12 L15.4 19.4 L17 17.8 L11.2 12 L17 6.2 Z", .width = 24.0F, .height = 24.0F};
const control_outline EXAMPLE_ON = {
    .path = "M8.6 4.6 L16 12 L8.6 19.4 L7 17.8 L12.8 12 L7 6.2 Z", .width = 24.0F, .height = 24.0F};
const control_outline EXAMPLE_PLUS = {
    .path = "M10.8 4 H13.2 V10.8 H20 V13.2 H13.2 V20 H10.8 V13.2 H4 V10.8 H10.8 Z", .width = 24.0F, .height = 24.0F};
const control_outline EXAMPLE_MINUS = {.path = "M4 10.8 H20 V13.2 H4 Z", .width = 24.0F, .height = 24.0F};

/**
 * @brief Makes a picture with stripes and a different color at every place.
 * @param width  width in pixels
 * @param height height in pixels, and both together at most #PICTURE_PIXELS
 * @return the picture, or NULL when memory runs out
 */
static ui_picture *striped(int width, int height) {
    uint8_t *const pixels = malloc(PICTURE_PIXELS * UI_PIXEL_BYTES);
    if (pixels == NULL) {
        return NULL;
    }
    uint8_t *pixel = pixels;
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++, pixel += UI_PIXEL_BYTES) {
            pixel[0] = (uint8_t)(x * UINT8_MAX / width);
            pixel[1] = (uint8_t)(y * UINT8_MAX / height);
            pixel[2] = (uint8_t)((x + y) / STRIPE % 2 * STRIPE_RED);
            pixel[3] = UINT8_MAX;
        }
    }
    ui_picture *const picture = ui_picture_copy(pixels, width, height);
    free(pixels);
    return picture;
}

/**
 * @brief The view added last.
 * @param set the examples
 * @return the view, or NULL when something is missing already
 */
static example_layer *last_layer(examples *set) {
    if (set->failed || set->count == 0) {
        return NULL;
    }
    example *const made = &set->all[set->count - 1];
    return made->count > 0 ? &made->layers[made->count - 1] : NULL;
}

void example_begin(examples *set, example_title title, float width, float height) {
    if (set->failed || set->count == EXAMPLES_MOST) {
        set->failed = true;
        return;
    }
    set->all[set->count] = (example){.component = title.component, .state = title.state, .width = width, .height = height};
    set->count++;
}

void example_begin_on_metal(examples *set, example_title title, float width, float height) {
    example_begin(set, title, width, height);
    const control_plate plate = {.metal = set->metal, .width = width, .height = height};
    example_show(set, control_plate_kind(), example_keep(set, &plate, sizeof plate), -CONTROL_PLATE_ROOM, -CONTROL_PLATE_ROOM);
}

void *example_keep(examples *set, const void *bytes, size_t size) {
    void *const copy = set->kept_count < EXAMPLES_KEPT ? malloc(size) : NULL;
    if (copy == NULL) {
        set->failed = true;
        return NULL;
    }
    memcpy(copy, bytes, size);
    set->kept[set->kept_count] = copy;
    set->kept_count++;
    return copy;
}

void example_show(examples *set, const ui_kind *kind, const void *state, float x, float y) {
    if (set->failed || set->count == 0) {
        return;
    }
    example *const made = &set->all[set->count - 1];
    ui_view *const view = made->count < EXAMPLE_VIEWS ? ui_view_open(kind, NULL) : NULL;
    if (view == NULL) {
        set->failed = true;
        return;
    }
    made->layers[made->count] = (example_layer){.view = view, .state = state, .x = x, .y = y};
    made->count++;
}

void example_let_answer(examples *set, example_answer *answer, void *held) {
    example_layer *const layer = last_layer(set);
    if (layer != NULL) {
        layer->answer = answer;
        layer->held = held;
    }
}

void example_darken(examples *set, float opacity) {
    example_layer *const layer = last_layer(set);
    if (layer != NULL) {
        layer->shade = opacity;
    }
}

void example_point_at(examples *set, float x, float y) {
    const example_layer *const layer = last_layer(set);
    if (layer != NULL && ui_view_update(layer->view, layer->state, 0.0)) {
        const ui_press press = {.step = UI_PRESS_OVER, .x = x, .y = y};
        (void)ui_view_press(layer->view, &press);
    }
}

void *example_alone(examples *set, example_title title, const ui_kind *kind, const void *state, size_t size, example_size place) {
    const float margin = fmaxf(EXAMPLE_MARGIN, place.room);
    example_begin_on_metal(set, title, place.width + 2.0F * margin, place.height + 2.0F * margin);
    void *const kept = example_keep(set, state, size);
    example_show(set, kind, kept, margin - place.room, margin - place.room);
    return kept;
}

control_type example_type(const examples *set, float size, float line) {
    return (control_type){.font = set->font, .size = size, .line = line};
}

void example_press_key(compound_key *key) {
    if (key->key.use == CONTROL_ACTS) {
        return;
    }
    key->key.on = key->key.use == CONTROL_CHOOSES || !key->key.on;
    key->lamp.strength = key->key.on ? 1.0F : 0.0F;
}

examples *examples_open(control_metal metal, const ui_font *font) {
    examples *const set = calloc(1U, sizeof *set);
    if (set == NULL) {
        return NULL;
    }
    set->metal = metal;
    set->font = font;
    set->icon = striped(ICON_SIDE, ICON_SIDE);
    set->flag = striped(FLAG_WIDTH, FLAG_HEIGHT);
    set->failed = set->icon == NULL || set->flag == NULL;
    make_displays(set);
    make_controls(set);
    make_surfaces(set);
    make_compounds(set);
    make_pages(set);
    if (set->failed) {
        examples_close(set);
        return NULL;
    }
    return set;
}

void examples_close(examples *set) {
    if (set == NULL) {
        return;
    }
    for (int index = 0; index < set->count; index++) {
        for (int number = 0; number < set->all[index].count; number++) {
            ui_view_close(set->all[index].layers[number].view);
        }
    }
    for (int index = 0; index < set->kept_count; index++) {
        free(set->kept[index]);
    }
    for (int index = 0; index < set->drawing_count; index++) {
        display_close(set->drawings[index]);
    }
    ui_picture_close(set->icon);
    ui_picture_close(set->flag);
    free(set);
}

int examples_count(const examples *set) { return set->count; }

const char *example_component(const examples *set, int index) { return set->all[index].component; }

const char *example_state(const examples *set, int index) { return set->all[index].state; }

float example_width(const examples *set, int index) { return set->all[index].width; }

float example_height(const examples *set, int index) { return set->all[index].height; }

int example_views(const examples *set, int index) { return set->all[index].count; }

const ui_view *example_view(const examples *set, int index, int number) { return set->all[index].layers[number].view; }

float example_x(const examples *set, int index, int number) { return set->all[index].layers[number].x; }

float example_y(const examples *set, int index, int number) { return set->all[index].layers[number].y; }

float example_shade(const examples *set, int index, int number) { return set->all[index].layers[number].shade; }

bool example_update(const examples *set, int index, double time) {
    const example *const shown = &set->all[index];
    bool every = true;
    for (int number = 0; number < shown->count; number++) {
        const example_layer *const layer = &shown->layers[number];
        every = ui_view_update(layer->view, layer->state, time) && every;
        // A press that the state took away changes the view once more
        if (ui_view_next(layer->view) <= time) {
            every = ui_view_update(layer->view, layer->state, time) && every;
        }
    }
    return every;
}

double example_next(const examples *set, int index) {
    const example *const shown = &set->all[index];
    double next = (double)INFINITY;
    for (int number = 0; number < shown->count; number++) {
        const double own = ui_view_next(shown->layers[number].view);
        next = own < next ? own : next;
    }
    return next;
}

bool example_press(const examples *set, int index, int number, const ui_press *press) {
    const example_layer *const layer = &set->all[index].layers[number];
    const ui_action action = ui_view_press(layer->view, press);
    const bool asked = action.name != UI_ACTION_NONE;
    if (asked && layer->answer != NULL) {
        layer->answer(layer->held, action);
    }
    (void)example_update(set, index, press->time);
    return asked;
}

/**
 * @brief Continues a checksum with a number.
 * @param sum    the checksum so far
 * @param number the number
 * @return the checksum after it
 */
static uint64_t with_number(uint64_t sum, float number) { return checksum(sum, &number, sizeof number); }

/**
 * @brief Continues a checksum with what a host learns about a part, except for its picture.
 * @param sum  the checksum so far
 * @param part the part
 * @return the checksum after it
 */
static uint64_t with_part(uint64_t sum, const ui_part *part) {
    const uint32_t whole[] = {part->name, part->touch, part->aid.role, part->aid.disabled ? 1U : 0U};
    const float numbers[] = {part->place.x,   part->place.y, part->place.w, part->place.h,
                             part->aid.value, part->aid.low, part->aid.high};
    sum = checksum(checksum(sum, whole, sizeof whole), numbers, sizeof numbers);
    if (part->course == NULL) {
        return sum;
    }
    for (int index = 0; index < part->course->count; index++) {
        const ui_moment *const moment = &part->course->moments[index];
        const float place[] = {(float)moment->at, moment->x,     moment->y,      moment->scale_x,
                               moment->scale_y,   moment->angle, moment->opacity};
        sum = checksum(sum, place, sizeof place);
    }
    return with_number(sum, part->course->repeats ? 1.0F : 0.0F);
}

/**
 * @brief Continues a checksum with the picture of a part.
 * @param sum   the checksum so far, changed only when the part was painted
 * @param view  the view
 * @param part  its part
 * @param scale pixels per point
 * @return false when it cannot be painted
 */
static bool add_picture(uint64_t *sum, const ui_view *view, const ui_part *part, float scale) {
    const size_t bytes = (size_t)ui_pixels_of(part->place.w, scale) * (size_t)ui_pixels_of(part->place.h, scale) * UI_PIXEL_BYTES;
    uint8_t *const pixels = bytes > 0U ? malloc(bytes) : NULL;
    const bool painted = pixels != NULL && ui_view_paint(view, part->name, scale, pixels);
    if (painted) {
        *sum = checksum(*sum, pixels, bytes);
    }
    free(pixels);
    return painted;
}

uint64_t example_sum(const examples *set, int index, float scale, uint64_t sum) {
    const example *const shown = &set->all[index];
    sum = with_number(with_number(sum, shown->width), shown->height);
    for (int number = 0; number < shown->count; number++) {
        const example_layer *const layer = &shown->layers[number];
        sum = with_number(with_number(with_number(sum, layer->x), layer->y), layer->shade);
        int count = 0;
        const ui_part *const parts = ui_view_parts(layer->view, &count);
        for (int each = 0; each < count; each++) {
            sum = with_part(sum, &parts[each]);
            if (parts[each].picture != UI_PICTURE_NONE && !add_picture(&sum, layer->view, &parts[each], scale)) {
                return 0U;
            }
        }
    }
    return sum;
}
