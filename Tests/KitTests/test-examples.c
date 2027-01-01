/**
 * @file test-examples.c
 * @brief Every component in every state: it can be shown, aids find what can be operated, and it can be painted.
 */
#include "../Sample/examples.h"
#include "check.h"
#include <kit/number.h>
#include <stdlib.h>

/** @brief Any time. */
#define NOW 0.0
/** @brief Pixels per point of a part without a density of its own. */
#define SCALE 2.0F

/**
 * @brief Whether a role can be operated.
 * @param role the role
 * @return true when keys and aids do something with it
 */
static bool is_operated(ui_aid_role role) { return role != UI_AID_NONE && role != UI_AID_TEXT; }

/**
 * @brief Whether a part tells aids a value that fits its role.
 * @param aid what it tells
 * @return true when it does
 */
static bool has_value(const ui_aid *aid) {
    switch (aid->role) {
    case UI_AID_SLIDER:
        // A scroll bar with everything in sight has no way to go
        return aid->low <= aid->high && aid->value >= aid->low && aid->value <= aid->high;
    case UI_AID_SWITCH:
    case UI_AID_CHOICE:
        return !(aid->value > 0.0F) || !(aid->value < 1.0F);
    default:
        return true;
    }
}

/**
 * @brief Every part that can be operated says where it is, what it is and which value it has.
 * @param set   the examples
 * @param index the example
 */
static void aids_find_everything(const examples *set, int index) {
    for (int number = 0; number < example_views(set, index); number++) {
        int count = 0;
        const ui_part *const parts = ui_view_parts(example_view(set, index, number), &count);
        CHECK(count > 0, "%s, %s: view %d has no part", example_component(set, index), example_state(set, index), number);
        for (int each = 0; each < count; each++) {
            const ui_part *const part = &parts[each];
            const bool placed = part->place.w > 0.0F && part->place.h > 0.0F;
            CHECK(placed && has_value(&part->aid), "%s, %s: part %u of view %d, value %g", example_component(set, index),
                  example_state(set, index), (unsigned)part->name, number, (double)part->aid.value);
        }
    }
}

/**
 * @brief Operates every part with an aid once. An example can be shown afterwards as well.
 * @param set   the examples
 * @param index the example
 */
static void aids_operate_everything(const examples *set, int index) {
    for (int number = 0; number < example_views(set, index); number++) {
        const ui_view *const view = example_view(set, index, number);
        int count = 0;
        const ui_part *parts = ui_view_parts(view, &count);
        for (int each = 0; each < count; each++) {
            const ui_part part = parts[each];
            if (is_operated(part.aid.role)) {
                const ui_press press = {
                    .step = part.aid.role == UI_AID_SLIDER ? UI_PRESS_RAISED : UI_PRESS_CHOSEN, .part = part.name, .time = NOW};
                const bool asked = example_press(set, index, number, &press);
                CHECK(!asked || !part.aid.disabled, "%s, %s: part %u answers although it is locked",
                      example_component(set, index), example_state(set, index), (unsigned)part.name);
            }
            // The press has arranged the view again
            parts = ui_view_parts(view, &count);
        }
    }
    CHECK(example_update(set, index, NOW), "%s, %s: it was refused after a press", example_component(set, index),
          example_state(set, index));
}

/**
 * @brief Paints a part into memory with exactly the bytes its picture needs, so that the sanitizers notice each byte beside it.
 * @param view its view
 * @param part the part
 * @return false when it cannot be painted
 */
static bool part_paints(const ui_view *view, const ui_part *part) {
    const float density = ui_view_density(view, part->name);
    const float scale = density > 0.0F ? density : SCALE;
    const size_t bytes = (size_t)ui_pixels_of(part->place.w, scale) * (size_t)ui_pixels_of(part->place.h, scale) * UI_PIXEL_BYTES;
    uint8_t *const pixels = bytes > 0U ? malloc(bytes) : NULL;
    const bool painted = pixels != NULL && ui_view_paint(view, part->name, scale, pixels);
    free(pixels);
    return painted;
}

/**
 * @brief Every part with a picture can be painted.
 * @param set   the examples
 * @param index the example
 */
static void everything_paints(const examples *set, int index) {
    for (int number = 0; number < example_views(set, index); number++) {
        const ui_view *const view = example_view(set, index, number);
        int count = 0;
        const ui_part *const parts = ui_view_parts(view, &count);
        for (int each = 0; each < count; each++) {
            CHECK(parts[each].picture == UI_PICTURE_NONE || part_paints(view, &parts[each]), "%s, %s: part %u of view %d",
                  example_component(set, index), example_state(set, index), (unsigned)parts[each].name, number);
        }
    }
}

/**
 * @brief Checks all examples on one metal, before and after everything in them was operated.
 * @param set the examples
 */
static void on_one_metal(const examples *set) {
    CHECK(examples_count(set) > 0, "there are %d", examples_count(set));
    for (int index = 0; index < examples_count(set); index++) {
        CHECK(example_update(set, index, NOW), "%s, %s", example_component(set, index), example_state(set, index));
        aids_find_everything(set, index);
        everything_paints(set, index);
        aids_operate_everything(set, index);
        everything_paints(set, index);
    }
}

void test_examples(const char *assets) {
    static const control_metal metals[] = {CONTROL_LIGHT, CONTROL_MEDIUM, CONTROL_DARK};
    ui_font *const font = open_font(assets, "inter.ttf");
    for (int index = 0; index < UI_COUNT(metals); index++) {
        examples *const set = examples_open(metals[index], font);
        CHECK(set != NULL, "there are none on metal %d", index);
        if (set != NULL) {
            on_one_metal(set);
        }
        examples_close(set);
    }
    ui_font_close(font);
}
