/**
 * @file controls.c
 * @brief Makes a press callable from JavaScript, which takes no structure as a result.
 *
 * A page calls every other function of a view as it is. It writes the states itself and reads the parts itself, at the places
 * `values.c` tells it. A page has one thread, and only that one calls the kit.
 */
#include <emscripten/emscripten.h>
#include <ui/view.h>

/** @brief What the press reported last asks for. */
static ui_action last_action;

/**
 * @brief Reports what somebody does, see ui_view_press().
 * @param view  the view after ui_view_update()
 * @param press what happened
 * @return what the page has to do, valid until the next call. `values.c` tells the page where its fields lie
 */
EMSCRIPTEN_KEEPALIVE const ui_action *page_press(ui_view *view, const ui_press *press) {
    last_action = ui_view_press(view, press);
    return &last_action;
}
