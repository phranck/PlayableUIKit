/**
 * @file motion.c
 * @brief Passages from one moment to another along the curves of CSS.
 */
#include "motion.h"

/** @brief The two middle points of a curve, as `cubic-bezier()` of CSS takes them. */
typedef struct {
    float x1; /**< @brief Share of the time at the first one. */
    float y1; /**< @brief Share of the way there. */
    float x2; /**< @brief Share of the time at the second one. */
    float y2; /**< @brief Share of the way there. */
} curve;

/** @brief The curve of each pace. */
static const curve CURVES[] = {
    [CONTROL_PACE_EVEN] = {1.0F / 3.0F, 1.0F / 3.0F, 2.0F / 3.0F, 2.0F / 3.0F},
    [CONTROL_PACE_QUICK] = {0.3F, 0.7F, 0.4F, 1.0F},
    [CONTROL_PACE_SOFT] = {0.42F, 0.0F, 0.58F, 1.0F},
    [CONTROL_PACE_GLIDE] = {0.2F, 0.85F, 0.2F, 1.0F},
};

/**
 * @brief One coordinate of a curve from 0 to 1.
 * @param first  that of its first middle point
 * @param second that of its second one
 * @param along  how far along the curve, 0 to 1
 * @return the coordinate, exactly 0 and 1 at both ends
 */
static float on_curve(float first, float second, float along) {
    const float rest = 1.0F - along;
    return 3.0F * rest * rest * along * first + 3.0F * rest * along * along * second + along * along * along;
}

ui_moment control_moment(double at, float opacity) {
    return (ui_moment){.at = at, .scale_x = 1.0F, .scale_y = 1.0F, .opacity = opacity};
}

void control_passage_moments(const control_passage *passage, ui_moment *moments) {
    const curve pace = CURVES[passage->pace];
    for (int index = 0; index < CONTROL_PASSAGE_MOMENTS; index++) {
        const float along = (float)index / (float)(CONTROL_PASSAGE_MOMENTS - 1);
        moments[index] = ui_moment_between(&passage->from, &passage->to, on_curve(pace.y1, pace.y2, along));
        moments[index].at = passage->from.at + (passage->to.at - passage->from.at) * (double)on_curve(pace.x1, pace.x2, along);
    }
}
