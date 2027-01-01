/**
 * @file test-arrangement.c
 * @brief Plates of a player nobody can arrange.
 */
#include "check.h"
#include <assemblies/arrangement.h>
#include <kit/number.h>
#include <math.h>

/** @brief Plates nobody can arrange are refused, and nothing is left of them. */
static void an_impossible_plate_is_refused(void) {
    const assembly_plate good = {.width = 436.0F, .height = 526.0F, .large = true};
    assembly_plate wrong[] = {good, good, good, good, good, good, good};
    wrong[0].width = NAN;
    wrong[1].height = 0.0F;
    wrong[2].height = 2.0F * UI_LONGEST;
    wrong[3].bottom = -1.0F;
    wrong[4].top = INFINITY;
    // NOLINTNEXTLINE(clang-analyzer-optin.core.EnumCastOutOfRange): a host may hand over any number.
    wrong[5].kind = (assembly_plate_kind)(ASSEMBLY_ON_PAD + 1);
    wrong[6].large = false;
    wrong[6].height = 200.0F;
    wrong[6].width = 78.0F;
    for (int index = 0; index < UI_COUNT(wrong); index++) {
        assembly_arrangement places = {.large = false};
        CHECK(assembly_arrange(&good, false, &places) && places.columns > 0 && places.cover.w > 0.0F, "a plate was refused");
        CHECK(!assembly_arrange(&wrong[index], false, &places), "plate %d was arranged", index);
        CHECK(places.columns == 0 && places.cover.w == 0.0F && places.cover.h == 0.0F, "plate %d left something", index);
    }
    assembly_arrangement places = {.large = false};
    CHECK(!assembly_arrange(NULL, false, &places) && !assembly_arrange(&good, false, NULL), "nothing was arranged");
}

void test_arrangement(void) { an_impossible_plate_is_refused(); }
