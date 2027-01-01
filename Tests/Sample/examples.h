/**
 * @file examples.h
 * @brief Every component of the kit in every state, for trying out and for the reference pictures.
 *
 * The tests of the kit and the page `Web/Examples` show the same examples. An example consists of views that lie in front of each
 * other on one surface, the first one at the back. A host draws nothing itself. It shows the parts of the views at the places
 * named here.
 *
 * An example takes the actions of its views into their states, as an app would do it. So a switch changes and a fader moves.
 */
#ifndef EXAMPLES_H
#define EXAMPLES_H

#include <controls/metal.h>
#include <ui/font.h>
#include <ui/view.h>

/** @brief All examples on one metal. */
typedef struct examples examples;

/**
 * @brief Makes all examples.
 * @param metal the metal they are made of
 * @param font  the font of every word that is printed. It stays open as long as the examples
 * @return the examples, which examples_close() releases, or NULL when memory runs out
 */
examples *examples_open(control_metal metal, const ui_font *font);

/**
 * @brief Releases all examples.
 * @param set the examples, or NULL, which does nothing
 */
void examples_close(examples *set);

/**
 * @brief How many examples there are.
 * @param set the examples
 * @return their number
 */
int examples_count(const examples *set);

/**
 * @brief Name of the component an example shows. Those of one component follow each other.
 * @param set   the examples
 * @param index the example, 0 to below examples_count(), here and in every other function
 * @return the name in English
 */
const char *example_component(const examples *set, int index);

/**
 * @brief Name of the state it is in.
 * @param set   the examples
 * @param index the example
 * @return the name in English
 */
const char *example_state(const examples *set, int index);

/**
 * @brief Width of the surface of an example.
 * @param set   the examples
 * @param index the example
 * @return the width in points
 */
float example_width(const examples *set, int index);

/**
 * @brief Height of the surface of an example.
 * @param set   the examples
 * @param index the example
 * @return the height in points
 */
float example_height(const examples *set, int index);

/**
 * @brief How many views an example consists of.
 * @param set   the examples
 * @param index the example
 * @return their number
 */
int example_views(const examples *set, int index);

/**
 * @brief A view of an example. It belongs to the example.
 * @param set    the examples
 * @param index  the example
 * @param number the view, 0 to below example_views(), here and in every other function
 * @return the view
 */
const ui_view *example_view(const examples *set, int index, int number);

/**
 * @brief Where the surface of a view begins.
 * @param set    the examples
 * @param index  the example
 * @param number the view
 * @return its distance from the left edge of the example in points
 */
float example_x(const examples *set, int index, int number);

/**
 * @brief Where the surface of a view begins downwards.
 * @param set    the examples
 * @param index  the example
 * @param number the view
 * @return its distance from the upper edge of the example in points
 */
float example_y(const examples *set, int index, int number);

/**
 * @brief How dark everything behind a view is, such as the page behind an alert.
 * @param set    the examples
 * @param index  the example
 * @param number the view
 * @return the opacity of the black over the whole surface, 0 for none. It keeps every press from what lies behind it
 */
float example_shade(const examples *set, int index, int number);

/**
 * @brief Arranges all views of an example. It comes first, and again at example_next().
 * @param set   the examples
 * @param index the example
 * @param time  seconds as for ui_view_update()
 * @return false when the kit cannot show one of them
 */
bool example_update(const examples *set, int index, double time);

/**
 * @brief When an example changes by itself.
 * @param set   the examples
 * @param index the example
 * @return the time for the next example_update(), or infinity
 */
double example_next(const examples *set, int index);

/**
 * @brief Reports what somebody does to a view, takes the answer into its state, and arranges the example again.
 * @param set    the examples
 * @param index  the example
 * @param number the view
 * @param press  what happened, on the surface of the view
 * @return true when the view asked for something
 */
bool example_press(const examples *set, int index, int number, const ui_press *press);

/**
 * @brief Checksum over everything a host learns about an example: places, roles, values, courses and every pixel.
 * @param set   the examples
 * @param index the example after example_update()
 * @param scale pixels per point, #UI_COARSEST to #UI_FINEST
 * @param sum   the checksum it continues, such as that of the same example on another metal
 * @return the checksum, or 0 when a part cannot be painted
 */
uint64_t example_sum(const examples *set, int index, float scale, uint64_t sum);

#endif
