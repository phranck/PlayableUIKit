/**
 * @file making.h
 * @brief How the files `example-*.c` make the examples.
 *
 * Each of them begins an example and adds views to it. States and what they point to are copied into memory of the examples. When
 * memory or room runs out, nothing more is added and examples_open() returns NULL, so nobody else checks for that.
 */
#ifndef MAKING_H
#define MAKING_H

#include "examples.h"
#include <compounds/alert.h>
#include <displays/display.h>

/** @brief The most examples. */
#define EXAMPLES_MOST 320
/** @brief The most pieces of memory they keep. */
#define EXAMPLES_KEPT 1024
/** @brief The most displays a host draws into, one for each style of an analyzer. */
#define EXAMPLES_DRAWN 4
/** @brief The most views of an example. */
#define EXAMPLE_VIEWS 6
/** @brief Points of metal around a component at least. */
#define EXAMPLE_MARGIN 14.0F

/**
 * @brief Takes an action into the state of a view.
 * @param held   what the example keeps for it
 * @param action the action, never #UI_ACTION_NONE
 */
typedef void example_answer(void *held, ui_action action);

/** @brief One view of an example. */
typedef struct {
    ui_view *view;          /**< @brief The view. */
    const void *state;      /**< @brief Its state. */
    float x;                /**< @brief Where its surface begins. */
    float y;                /**< @brief The same downwards. */
    float shade;            /**< @brief Opacity of the black behind it. 0 by default. */
    example_answer *answer; /**< @brief Takes its actions, or NULL where they change nothing, the default. */
    void *held;             /**< @brief Handed to `answer`. */
} example_layer;

/** @brief One example. */
typedef struct {
    const char *component;               /**< @brief Name of what it shows. */
    const char *state;                   /**< @brief Name of its state. */
    float width;                         /**< @brief Width of its surface in points. */
    float height;                        /**< @brief Height of its surface in points. */
    example_layer layers[EXAMPLE_VIEWS]; /**< @brief Its views from the back. */
    int count;                           /**< @brief Their number. */
} example;

struct examples {
    control_metal metal;               /**< @brief The metal of all of them. */
    const ui_font *font;               /**< @brief The font of every printed word. */
    ui_picture *icon;                  /**< @brief A square picture, such as the icon of an app. */
    ui_picture *flag;                  /**< @brief A wide picture, such as a flag. */
    display *drawings[EXAMPLES_DRAWN]; /**< @brief What a host draws into displays, such as an analyzer. */
    int drawing_count;                 /**< @brief Their number. */
    example all[EXAMPLES_MOST];        /**< @brief The examples. */
    int count;                         /**< @brief Their number. */
    void *kept[EXAMPLES_KEPT];         /**< @brief Memory of the states. */
    int kept_count;                    /**< @brief Number of its pieces. */
    bool failed;                       /**< @brief True when memory or room ran out. */
};

/** @brief What an example is called. */
typedef struct {
    const char *component; /**< @brief The component. */
    const char *state;     /**< @brief Its state. */
} example_title;

/** @brief How large a component is. */
typedef struct {
    float width;  /**< @brief Its width in points. */
    float height; /**< @brief Its height. */
    float room;   /**< @brief Points its surface has on every side beyond that. */
} example_size;

/** @brief A chevron that leads back. */
extern const control_outline EXAMPLE_BACK;
/** @brief A chevron that leads on. */
extern const control_outline EXAMPLE_ON;
/** @brief A plus. */
extern const control_outline EXAMPLE_PLUS;
/** @brief A minus. */
extern const control_outline EXAMPLE_MINUS;

/**
 * @brief Begins an example whose surface is empty.
 * @param set    the examples
 * @param title  its name
 * @param width  width of its surface in points
 * @param height height of its surface in points
 */
void example_begin(examples *set, example_title title, float width, float height);

/**
 * @brief Begins an example on a plate of metal.
 * @param set    the examples
 * @param title  its name
 * @param width  width of the plate in points
 * @param height height of the plate in points
 */
void example_begin_on_metal(examples *set, example_title title, float width, float height);

/**
 * @brief Copies something a state consists of or points to.
 * @param set   the examples
 * @param bytes what to copy
 * @param size  its bytes, at least 1
 * @return the copy, which stays as long as the examples, or NULL when there is no room
 */
void *example_keep(examples *set, const void *bytes, size_t size);

/**
 * @brief Adds a view in front of the others.
 * @param set   the examples
 * @param kind  what it shows
 * @param state its state, which stays as long as the examples, such as one from example_keep()
 * @param x     where its surface begins
 * @param y     the same downwards
 */
void example_show(examples *set, const ui_kind *kind, const void *state, float x, float y);

/**
 * @brief Lets the view added last take its actions into its state.
 * @param set    the examples
 * @param answer takes them
 * @param held   what it needs for that, which stays as long as the examples
 */
void example_let_answer(examples *set, example_answer *answer, void *held);

/**
 * @brief Darkens everything behind the view added last.
 * @param set     the examples
 * @param opacity how much, 0 to 1
 */
void example_darken(examples *set, float opacity);

/**
 * @brief Moves a pointer over a place of the view added last.
 * @param set the examples
 * @param x   the place on its surface
 * @param y   the same downwards
 */
void example_point_at(examples *set, float x, float y);

/**
 * @brief An example of one component in the middle of a plate.
 * @param set   the examples
 * @param title its name
 * @param kind  the component
 * @param state its state, which is copied
 * @param size  bytes of the state
 * @param place how large the component is
 * @return the copy of the state, or NULL when there is no room
 */
void *example_alone(examples *set, example_title title, const ui_kind *kind, const void *state, size_t size, example_size place);

/**
 * @brief How words are set.
 * @param set  the examples
 * @param size size of the letters in points
 * @param line height of a line in points
 * @return the font of the examples in this size
 */
control_type example_type(const examples *set, float size, float line);

/**
 * @brief Changes a key as an app does it when it was pressed: a switch goes to its other side, and a choice is on.
 * @param key the key, whose lamp shows the change
 */
void example_press_key(compound_key *key);

/**
 * @brief The alert that asks before somebody signs out.
 * @param set the examples
 * @return its state, without keys when there is no room. Nobody can measure it then
 */
compound_alert example_question(examples *set);

/**
 * @brief Adds everything that shows something in dots.
 * @param set the examples
 */
void make_displays(examples *set);

/**
 * @brief Adds the metal and everything that lies in it.
 * @param set the examples
 */
void make_controls(examples *set);

/**
 * @brief Adds words, signs, pictures, tiles and panels.
 * @param set the examples
 */
void make_surfaces(examples *set);

/**
 * @brief Adds the finished components that consist of others.
 * @param set the examples
 */
void make_compounds(examples *set);

/**
 * @brief Adds whole pages.
 * @param set the examples
 */
void make_pages(examples *set);

#endif
