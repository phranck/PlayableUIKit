/**
 * @file motion.c
 * @brief Path of a book from the shelf to its place in front of it.
 */
#include <books/book.h>
#include <kit/exact.h>
#include <kit/number.h>
#include <math.h>

/**
 * @brief Soft run from 0 to 1 between two points in time.
 * @param from when it starts
 * @param to   when it ends, after `from`
 * @param time the present time
 * @return 0 before the start, 1 after the end
 */
static float ease(float from, float to, float time) {
    const float share = ui_number_share((time - from) / (to - from));
    return share * share * share * (share * (share * 6.0F - 15.0F) + 10.0F);
}

/**
 * @brief Whether a rectangle is a place a book can stand in.
 * @param place the rectangle
 * @return true when its values are finite and its size is above 0
 */
static bool is_place(const ui_rect *place) {
    return isfinite(place->x) && isfinite(place->y) && isfinite(place->w) && isfinite(place->h) && place->w > 0.0F &&
           place->h > 0.0F;
}

bool book_motion(const ui_rect *from, const ui_rect *to, float hover, book_frame *frames) {
    if (!is_place(from) || !is_place(to) || !isfinite(hover)) {
        return false;
    }
    const float scale = from->h / to->h;
    const float across = to->x - from->x - from->w;
    const float depth = BOOK_PERSPECTIVE * (1.0F - 1.0F / scale);
    const float height = (from->y + from->h / 2.0F - to->y - to->h / 2.0F) / scale;
    const float reach = to->w * 0.55F;
    for (int index = 0; index < BOOK_FRAMES; index++) {
        const float time = (float)index / (float)(BOOK_FRAMES - 1);
        const float pull = 1.0F - (float)ui_exact_power((double)(1.0F - fminf(1.0F, time / 0.46F)), 2.4);
        const float turn = ease(0.2F, 0.9F, time);
        const float side = ease(0.16F, 0.94F, time);
        book_frame *frame = &frames[index];
        frame->x = across * side;
        frame->y = height * (1.0F - pull) - 9.0F * ease(0.05F, 0.35F, time) * (1.0F - ease(0.7F, 1.0F, time));
        frame->z = depth + (reach - depth) * pull - reach * ease(0.42F, 1.0F, time);
        frame->scale_y = 1.0F + (hover - 1.0F) * (1.0F - pull);
        frame->angle = -90.0F * turn;
        frame->shade_front = 0.5F * (1.0F - turn);
        frame->shade_spine = 0.5F * turn;
        frame->cast_opacity = ease(0.0F, 0.6F, time);
        frame->cast_x = (from->x - to->x) * (1.0F - side);
        frame->cast_scale = fmaxf(from->w / to->w, turn);
    }
    return true;
}
