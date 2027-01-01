/**
 * @file test-picture.c
 * @brief A picture of the host, and a key that is one, without the picture.
 */
#include "check.h"
#include <controls/key.h>
#include <controls/picture.h>

/** @brief Width and height of the pictures in points. */
#define SIDE 48.0F
/** @brief Any time, because nothing here moves. */
#define NOW 100.0

/** @brief A picture that is missing is refused, on a surface of its own as well as on a key. */
static void an_impossible_picture_is_refused(void) {
    static const uint8_t green[] = {0U, 200U, 0U, 255U};
    ui_picture *const picture = ui_picture_copy(green, 1, 1);
    CHECK(picture != NULL, "no picture");
    control_picture state = {.picture = picture, .width = SIDE, .height = SIDE};
    ui_view *const view = ui_view_open(control_picture_kind(), NULL);
    CHECK(ui_view_update(view, &state, NOW), "a picture was refused");
    state.picture = NULL;
    CHECK(!ui_view_update(view, &state, NOW), "no picture was shown");
    ui_view_close(view);
    control_key shown = {.shape = CONTROL_PICTURE_KEY, .width = SIDE, .height = SIDE, .picture = picture};
    ui_view *const key = ui_view_open(control_key_kind(), NULL);
    CHECK(ui_view_update(key, &shown, NOW), "a key with a picture was refused");
    shown.picture = NULL;
    CHECK(!ui_view_update(key, &shown, NOW), "a key without its picture was shown");
    ui_view_close(key);
    ui_picture_close(picture);
}

void test_picture(void) { an_impossible_picture_is_refused(); }
