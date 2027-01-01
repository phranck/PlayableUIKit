/**
 * @file test-examples.c
 * @brief Every component in every state: it can be shown, aids find what can be operated, and it consists of the recorded pixels.
 */
#include "../Sample/checksum.h"
#include "../Sample/examples.h"
#include "check.h"
#include "recording.h"
#include <inttypes.h>
#include <kit/number.h>
#include <math.h>
#include <string.h>

/** @brief The time of the recording. */
#define NOW 0.0
/** @brief Pixels per point of the recorded pictures. */
#define SCALE 2.0F
/** @brief Number of metals. */
#define METALS 3

/** @brief The metals in the order of the recording. */
static const control_metal METAL[METALS] = {CONTROL_LIGHT, CONTROL_MEDIUM, CONTROL_DARK};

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
 * @brief Checks all examples on one metal.
 * @param set  the examples
 * @param sums checksum of each of them over the metals so far, which goes on
 */
static void on_one_metal(const examples *set, uint64_t sums[UI_COUNT(RECORDED_EXAMPLES)]) {
    CHECK(examples_count(set) == UI_COUNT(RECORDED_EXAMPLES), "there are %d", examples_count(set));
    for (int index = 0; index < examples_count(set) && index < UI_COUNT(RECORDED_EXAMPLES); index++) {
        CHECK(example_update(set, index, NOW), "%s, %s", example_component(set, index), example_state(set, index));
        aids_find_everything(set, index);
        sums[index] = example_sum(set, index, SCALE, sums[index]);
        CHECK(sums[index] != 0U, "%s, %s: it was not painted", example_component(set, index), example_state(set, index));
        aids_operate_everything(set, index);
    }
}

void test_examples(const char *assets) {
    static uint64_t sums[UI_COUNT(RECORDED_EXAMPLES)];
    ui_font *const font = open_font(assets, "inter.ttf");
    for (int index = 0; index < UI_COUNT(sums); index++) {
        sums[index] = CHECKSUM_START;
    }
    examples *set = NULL;
    for (int metal = 0; metal < METALS; metal++) {
        examples_close(set);
        set = examples_open(METAL[metal], font);
        CHECK(set != NULL, "there are none on metal %d", metal);
        if (set != NULL) {
            on_one_metal(set, sums);
        }
    }
    for (int index = 0; set != NULL && index < UI_COUNT(sums) && index < examples_count(set); index++) {
        CHECK(sums[index] == RECORDED_EXAMPLES[index], "0x%016" PRIX64 ", /* %s, %s */", sums[index],
              example_component(set, index), example_state(set, index));
    }
    examples_close(set);
    ui_font_close(font);
}
