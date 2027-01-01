/**
 * @file example-controls.c
 * @brief Examples of the metal, its recesses, its lamps and everything in it that can be operated.
 */
#include "making.h"
#include <controls/caption.h>
#include <controls/fader.h>
#include <controls/plate.h>
#include <controls/recess.h>
#include <controls/scroll-bar.h>
#include <controls/tile.h>
#include <controls/writing.h>
#include <kit/number.h>
#include <math.h>

/** @brief Width of the plates and recesses in points. */
#define PLATE_WIDTH 180.0F
/** @brief Height of the plates. */
#define PLATE_HEIGHT 90.0F
/** @brief Radius of their corners. */
#define PLATE_CORNER 14.0F
/** @brief Height of the recesses. */
#define RECESS_HEIGHT 44.0F
/** @brief Radius of their corners. */
#define RECESS_CORNER 6.0F
/** @brief Width of the wide keys. */
#define WIDE_KEY 104.0F
/** @brief Side of a tile around a cap. */
#define TILE_SIDE 72.0F
/** @brief Width of the faders. */
#define FADER_WIDTH 200.0F
/** @brief Height of the scroll bars. */
#define BAR_HEIGHT 150.0F
/** @brief Rows of the list beside them. */
#define BAR_ROWS 20
/** @brief Rows of it in sight. */
#define BAR_SEEN 6
/** @brief Width of a line somebody writes. */
#define WRITING_WIDTH 220.0F
/** @brief Height of such a line. */
#define WRITING_HEIGHT 36.0F

/** @brief A plate and its name. */
typedef struct {
    const char *name;        /**< @brief Name of the example. */
    control_plate_lift lift; /**< @brief How far it is above the ground. */
    bool edged;              /**< @brief True for a raised edge. */
} named_plate;

/** @brief A recess and its name. */
typedef struct {
    const char *name;         /**< @brief Name of the example. */
    control_recess_form form; /**< @brief How it is made. */
    bool active;              /**< @brief True while somebody writes in it. */
} named_recess;

/** @brief A lamp and its name. */
typedef struct {
    const char *name;  /**< @brief Name of the example. */
    control_lamp lamp; /**< @brief Its state without metal and size. */
} named_lamp;

/** @brief What a lamp lies in, with its name. */
typedef struct {
    const char *name;        /**< @brief Name of the example. */
    control_lamp_bed bed;    /**< @brief The bed. */
    control_key_shape shape; /**< @brief Shape of the key that is the bed. Not read for a tile. */
    float width;             /**< @brief Width of the bed in points. */
    float height;            /**< @brief Its height. */
    float lamp_width;        /**< @brief Width of the lamp. */
    float lamp_height;       /**< @brief Its height. */
} named_bed;

/** @brief A shape of a key with its name and its size. */
typedef struct {
    const char *name;           /**< @brief Name of the component. */
    control_key_shape shape;    /**< @brief The shape. */
    float width;                /**< @brief Width in points. */
    float height;               /**< @brief Height in points. */
    float corner;               /**< @brief Radius of the corners at both ends, for the shapes that take one. */
    bool colored;               /**< @brief True when it takes a color. */
    bool lies;                  /**< @brief True when it lies in a recess of its own. */
    control_recess_form recess; /**< @brief The form of that recess. */
} named_shape;

/** @brief A color of a key and its name. */
typedef struct {
    const char *name;        /**< @brief Name of the example. */
    control_cap_color color; /**< @brief The color. */
} named_color;

/** @brief A state of a key and its name. */
typedef struct {
    const char *name; /**< @brief Name of the example. */
    bool down;        /**< @brief True while it is latched. */
    bool locked;      /**< @brief True while it cannot be operated. */
    bool focused;     /**< @brief True while the keyboard operates it. */
} named_mood;

/** @brief A fader and its name. */
typedef struct {
    const char *name;    /**< @brief Name of the example. */
    control_fader fader; /**< @brief Its state without metal and width. */
} named_fader;

/** @brief A scroll bar and its name. */
typedef struct {
    const char *name;       /**< @brief Name of the example. */
    control_scroll_bar bar; /**< @brief Its state without metal and height. */
} named_bar;

/** @brief A line somebody writes and its name. */
typedef struct {
    const char *name;        /**< @brief Name of the example. */
    control_writing writing; /**< @brief Its state without metal, type and size. */
} named_writing;

/** @brief What a line somebody writes changes. */
typedef struct {
    control_writing *writing; /**< @brief The line. */
    control_recess *recess;   /**< @brief The recess it lies in. */
} written;

/** @brief The plates. */
static const named_plate PLATES[] = {{"Flat", CONTROL_PLATE_FLAT, false},
                                     {"With an edge", CONTROL_PLATE_FLAT, true},
                                     {"Near", CONTROL_PLATE_NEAR, true},
                                     {"High", CONTROL_PLATE_HIGH, true}};
/** @brief The recesses. */
static const named_recess RECESSES[] = {
    {"Slot", CONTROL_SLOT, false},
    {"For a display", CONTROL_DISPLAY_RECESS, false},
    {"With a seam", CONTROL_SEAMED_RECESS, false},
    {"To write in", CONTROL_WRITING_RECESS, false},
    {"While somebody writes", CONTROL_WRITING_RECESS, true},
    {"To read in", CONTROL_READING_RECESS, false},
};
/** @brief The lamps in the plate. */
static const named_lamp LAMPS[] = {
    {"White", {.color = CONTROL_WHITE_LIGHT, .strength = 1.0F}},
    {"Green", {.color = CONTROL_GREEN_LIGHT, .strength = 1.0F}},
    {"Yellow", {.color = CONTROL_YELLOW_LIGHT, .strength = 1.0F}},
    {"Amber", {.color = CONTROL_AMBER_LIGHT, .strength = 1.0F}},
    {"Red", {.color = CONTROL_RED_LIGHT, .strength = 1.0F}},
    {"Blue", {.color = CONTROL_BLUE_LIGHT, .strength = 1.0F}},
    {"Out", {.color = CONTROL_GREEN_LIGHT}},
    {"Half", {.color = CONTROL_GREEN_LIGHT, .strength = 0.5F}},
    {"Blinking", {.color = CONTROL_RED_LIGHT, .strength = 1.0F, .blinks = true}},
    {"Blinking calmly", {.color = CONTROL_AMBER_LIGHT, .strength = 1.0F, .blinks = true, .calm = true}},
    {"Blinking with less motion", {.color = CONTROL_RED_LIGHT, .strength = 1.0F, .blinks = true, .still = true}},
};
/** @brief The other beds of a lamp. */
static const named_bed BEDS[] = {
    {"In a key of the toolbar", CONTROL_LAMP_IN_OVAL, CONTROL_OVAL, CONTROL_OVAL_WIDTH, CONTROL_OVAL_HEIGHT,
     CONTROL_OVAL_LAMP_WIDTH, CONTROL_OVAL_LAMP_HEIGHT},
    {"In a cap", CONTROL_LAMP_IN_CAP, CONTROL_ROUND, CONTROL_CAP_SIDE, CONTROL_CAP_SIDE, CONTROL_CAP_LAMP_SIZE,
     CONTROL_CAP_LAMP_SIZE},
    {"Long in a cap", CONTROL_LAMP_IN_CAP, CONTROL_SQUARE, WIDE_KEY, CONTROL_CAP_SIDE, CONTROL_LONG_LAMP_WIDTH,
     CONTROL_LONG_LAMP_HEIGHT},
    {"In a tile", CONTROL_LAMP_IN_TILE, CONTROL_TILE_KEY, TILE_SIDE, TILE_SIDE, CONTROL_CAP_LAMP_SIZE, CONTROL_CAP_LAMP_SIZE},
};
/** @brief The shapes of a key. */
static const named_shape SHAPES[] = {
    {"Key with a dish", CONTROL_DISH, CONTROL_DISH_SIDE, CONTROL_DISH_SIDE, CONTROL_DISH_CORNER, true, true, CONTROL_SLOT},
    {"Key of the toolbar", CONTROL_OVAL, CONTROL_OVAL_WIDTH, CONTROL_OVAL_HEIGHT, 0.0F, false, false, CONTROL_SLOT},
    {"Round key", CONTROL_ROUND, CONTROL_CAP_SIDE, CONTROL_CAP_SIDE, 0.0F, true, false, CONTROL_SLOT},
    {"Square key", CONTROL_SQUARE, CONTROL_CAP_SIDE, CONTROL_CAP_SIDE, 0.0F, true, false, CONTROL_SLOT},
    {"Flat key", CONTROL_FLAT, WIDE_KEY, CONTROL_FLAT_HEIGHT, CONTROL_OUTER_CORNER, true, true, CONTROL_SEAMED_RECESS},
    {"Tile as a key", CONTROL_TILE_KEY, WIDE_KEY, CONTROL_CAP_SIDE, CONTROL_OUTER_CORNER, false, true, CONTROL_SEAMED_RECESS},
    {"Picture as a key", CONTROL_PICTURE_KEY, TILE_SIDE, TILE_SIDE, 0.0F, false, false, CONTROL_SLOT},
};
/** @brief The colors of a key. */
static const named_color COLORS[] = {
    {"Gray", CONTROL_GRAY_CAP},
    {"Yellow", CONTROL_YELLOW_CAP},
    {"Red", CONTROL_RED_CAP},
    {"Green", CONTROL_GREEN_CAP},
    {"Amber of the display", CONTROL_AMBER_DISPLAY_CAP},
    {"Blue of the display", CONTROL_BLUE_DISPLAY_CAP},
    {"White of the display", CONTROL_WHITE_DISPLAY_CAP},
    {"Alarm", CONTROL_ALARM_CAP},
};
/** @brief The states of a key. */
static const named_mood MOODS[] = {{"Down", true, false, false}, {"Locked", false, true, false}, {"Focused", false, false, true}};
/** @brief The faders. */
static const named_fader FADERS[] = {
    {"Silent", {.level = 0.0F}},
    {"Half", {.level = 0.5F}},
    {"Full", {.level = 1.0F}},
    {"In steps", {.level = 0.4F, .snaps = true}},
    {"Locked", {.level = 0.5F, .locked = true}},
    {"Focused", {.level = 0.5F, .focused = true}},
};
/** @brief The scroll bars. */
static const named_bar BARS[] = {
    {"At the beginning", {.rows = BAR_ROWS, .seen = BAR_SEEN}},
    {"In between", {.rows = BAR_ROWS, .seen = BAR_SEEN, .position = 7.0F}},
    {"At the end", {.rows = BAR_ROWS, .seen = BAR_SEEN, .position = 14.0F}},
    {"Everything in sight", {.rows = BAR_SEEN, .seen = BAR_SEEN}},
    {"Locked", {.rows = BAR_ROWS, .seen = BAR_SEEN, .locked = true}},
    {"Focused", {.rows = BAR_ROWS, .seen = BAR_SEEN, .focused = true}},
};
/** @brief The lines somebody writes. */
static const named_writing WRITINGS[] = {
    {"Empty", {.text = ""}},
    {"At rest", {.text = "Tim"}},
    {"With the mark", {.text = "Tim", .mark = 3, .anchor = 3, .active = true}},
    {"With less motion", {.text = "Tim", .mark = 1, .anchor = 1, .active = true, .still = true}},
    {"With a selection", {.text = "Tim und Anna", .mark = 12, .anchor = 8, .active = true}},
    {"Hidden", {.text = "geheim", .mark = 6, .anchor = 6, .hidden = true, .active = true}},
    {"Longer than its field", {.text = "Ein Text, der viel länger ist als das Feld", .mark = 42, .anchor = 42, .active = true}},
    {"Locked", {.text = "Tim", .locked = true}},
};

/**
 * @brief Plates and recesses.
 * @param set the examples
 */
static void make_metal(examples *set) {
    for (int index = 0; index < UI_COUNT(PLATES); index++) {
        const control_plate plate = {.metal = set->metal,
                                     .lift = PLATES[index].lift,
                                     .width = PLATE_WIDTH,
                                     .height = PLATE_HEIGHT,
                                     .corner = PLATE_CORNER,
                                     .edged = PLATES[index].edged};
        example_begin(set, (example_title){"Plate", PLATES[index].name}, PLATE_WIDTH + 2.0F * CONTROL_PLATE_ROOM,
                      PLATE_HEIGHT + 2.0F * CONTROL_PLATE_ROOM);
        example_show(set, control_plate_kind(), example_keep(set, &plate, sizeof plate), 0.0F, 0.0F);
    }
    for (int index = 0; index < UI_COUNT(RECESSES); index++) {
        const control_recess recess = {.metal = set->metal,
                                       .form = RECESSES[index].form,
                                       .width = PLATE_WIDTH,
                                       .height = RECESS_HEIGHT,
                                       .corner = RECESS_CORNER,
                                       .active = RECESSES[index].active};
        (void)example_alone(set, (example_title){"Recess", RECESSES[index].name}, control_recess_kind(), &recess, sizeof recess,
                            (example_size){PLATE_WIDTH, RECESS_HEIGHT, CONTROL_RECESS_ROOM});
    }
}

/**
 * @brief Lamps in the plate and in keys.
 * @param set the examples
 */
static void make_lamps(examples *set) {
    for (int index = 0; index < UI_COUNT(LAMPS); index++) {
        control_lamp lamp = LAMPS[index].lamp;
        lamp.metal = set->metal;
        lamp.width = CONTROL_LAMP_SIZE;
        lamp.height = CONTROL_LAMP_SIZE;
        (void)example_alone(set, (example_title){"Lamp", LAMPS[index].name}, control_lamp_kind(), &lamp, sizeof lamp,
                            (example_size){CONTROL_LAMP_SIZE, CONTROL_LAMP_SIZE, CONTROL_LAMP_ROOM});
    }
    for (int index = 0; index < UI_COUNT(BEDS); index++) {
        const named_bed *const bed = &BEDS[index];
        const control_key key = {.metal = set->metal, .shape = bed->shape, .width = bed->width, .height = bed->height};
        (void)example_alone(set, (example_title){"Lamp", bed->name}, control_key_kind(), &key, sizeof key,
                            (example_size){bed->width, bed->height, CONTROL_KEY_ROOM});
        const control_lamp lamp = {.metal = set->metal,
                                   .width = bed->lamp_width,
                                   .height = bed->lamp_height,
                                   .color = CONTROL_GREEN_LIGHT,
                                   .strength = 1.0F,
                                   .bed = bed->bed};
        example_show(set, control_lamp_kind(), example_keep(set, &lamp, sizeof lamp),
                     EXAMPLE_MARGIN + (bed->width - bed->lamp_width) / 2.0F - CONTROL_LAMP_ROOM,
                     EXAMPLE_MARGIN + (bed->height - bed->lamp_height) / 2.0F - CONTROL_LAMP_ROOM);
    }
}

/**
 * @brief Lets a key latch, as one that switches does.
 * @param held   the ::control_key
 * @param action its action
 */
static void answer_key(void *held, ui_action action) {
    control_key *const key = held;
    if (action.name == CONTROL_KEY_PRESSED && key->use == CONTROL_SWITCHES) {
        key->on = !key->on;
        key->down = key->on;
    }
}

/**
 * @brief A key of a shape, with its recess where it has one.
 * @param set   the examples
 * @param shape the shape
 * @param name  name of the state
 * @param key   the state without metal, shape and size
 */
static void make_key(examples *set, const named_shape *shape, const char *name, control_key key) {
    key.metal = set->metal;
    key.shape = shape->shape;
    key.picture = shape->shape == CONTROL_PICTURE_KEY ? set->icon : NULL;
    key.width = shape->width;
    key.height = shape->height;
    key.left_corner = shape->corner;
    key.right_corner = shape->corner;
    example_begin_on_metal(set, (example_title){shape->name, name}, shape->width + 2.0F * EXAMPLE_MARGIN,
                           shape->height + 2.0F * EXAMPLE_MARGIN);
    if (shape->lies) {
        const control_recess recess = {
            .metal = set->metal, .form = shape->recess, .width = shape->width, .height = shape->height, .corner = shape->corner};
        example_show(set, control_recess_kind(), example_keep(set, &recess, sizeof recess), EXAMPLE_MARGIN - CONTROL_RECESS_ROOM,
                     EXAMPLE_MARGIN - CONTROL_RECESS_ROOM);
    }
    control_key *const kept = example_keep(set, &key, sizeof key);
    example_show(set, control_key_kind(), kept, EXAMPLE_MARGIN - CONTROL_KEY_ROOM, EXAMPLE_MARGIN - CONTROL_KEY_ROOM);
    example_let_answer(set, answer_key, kept);
}

/**
 * @brief Every shape of a key in every color and every state.
 * @param set the examples
 */
static void make_keys(examples *set) {
    for (int index = 0; index < UI_COUNT(SHAPES); index++) {
        const named_shape *const shape = &SHAPES[index];
        const int colors = shape->colored ? UI_COUNT(COLORS) : 1;
        for (int color = 0; color < colors; color++) {
            make_key(set, shape, shape->colored ? COLORS[color].name : "Up", (control_key){.color = COLORS[color].color});
        }
        for (int mood = 0; mood < UI_COUNT(MOODS); mood++) {
            const bool down = MOODS[mood].down;
            make_key(set, shape, MOODS[mood].name,
                     (control_key){.use = down ? CONTROL_SWITCHES : CONTROL_ACTS,
                                   .on = down,
                                   .down = down,
                                   .locked = MOODS[mood].locked,
                                   .focused = MOODS[mood].focused});
        }
    }
}

/**
 * @brief What is printed below a key.
 * @param set the examples
 */
static void make_captions(examples *set) {
    const char *const names[] = {"Word", "Minus", "Plus"};
    const control_caption captions[] = {{.metal = set->metal, .font = set->font, .text = "LAUTLOS"},
                                        {.metal = set->metal, .sign = CONTROL_MINUS_SIGN},
                                        {.metal = set->metal, .sign = CONTROL_PLUS_SIGN}};
    for (int index = 0; index < UI_COUNT(captions); index++) {
        (void)example_alone(set, (example_title){"Caption", names[index]}, control_caption_kind(), &captions[index],
                            sizeof captions[index],
                            (example_size){control_caption_width(&captions[index]), CONTROL_CAPTION_HEIGHT, 0.0F});
    }
}

/**
 * @brief Takes the level of a fader into its state.
 * @param held   the ::control_fader
 * @param action its action
 */
static void answer_fader(void *held, ui_action action) {
    control_fader *const fader = held;
    if (action.name == CONTROL_FADER_MOVED) {
        fader->level = action.value;
        fader->by_hand = true;
    }
}

/**
 * @brief Takes the position of a scroll bar into its state.
 * @param held   the ::control_scroll_bar
 * @param action its action
 */
static void answer_bar(void *held, ui_action action) {
    control_scroll_bar *const bar = held;
    const float last = fmaxf(0.0F, (float)(bar->rows - bar->seen));
    if (action.name == CONTROL_SCROLL_BAR_DRAGGED) {
        bar->position = action.value;
    }
    if (action.name == CONTROL_SCROLL_BAR_SETTLED) {
        bar->position = floorf(bar->position + 0.5F);
    }
    if (action.name == CONTROL_SCROLL_BAR_TURNED) {
        bar->position = fminf(last, fmaxf(0.0F, bar->position + action.value));
    }
}

/**
 * @brief Faders and scroll bars.
 * @param set the examples
 */
static void make_sliders(examples *set) {
    for (int index = 0; index < UI_COUNT(FADERS); index++) {
        control_fader fader = FADERS[index].fader;
        fader.metal = set->metal;
        fader.width = FADER_WIDTH;
        control_fader *const kept =
            example_alone(set, (example_title){"Fader", FADERS[index].name}, control_fader_kind(), &fader, sizeof fader,
                          (example_size){FADER_WIDTH, CONTROL_FADER_HEIGHT, CONTROL_FADER_ROOM});
        example_let_answer(set, answer_fader, kept);
    }
    for (int index = 0; index < UI_COUNT(BARS); index++) {
        control_scroll_bar bar = BARS[index].bar;
        bar.metal = set->metal;
        bar.height = BAR_HEIGHT;
        control_scroll_bar *const kept =
            example_alone(set, (example_title){"Scroll bar", BARS[index].name}, control_scroll_bar_kind(), &bar, sizeof bar,
                          (example_size){CONTROL_SCROLL_BAR_WIDTH, BAR_HEIGHT, CONTROL_SCROLL_BAR_ROOM});
        example_let_answer(set, answer_bar, kept);
    }
}

/**
 * @brief Puts the mark where somebody pressed, and lets that line take the keyboard.
 * @param held   the ::written
 * @param action the action of the line
 */
static void answer_writing(void *held, ui_action action) {
    const written *const line = held;
    line->writing->mark = (int)action.value;
    if (action.name == CONTROL_WRITING_PLACED) {
        line->writing->anchor = line->writing->mark;
    }
    line->writing->active = true;
    line->recess->active = true;
}

/**
 * @brief The lines somebody writes, each in its recess.
 * @param set the examples
 */
static void make_writings(examples *set) {
    for (int index = 0; index < UI_COUNT(WRITINGS); index++) {
        control_writing writing = WRITINGS[index].writing;
        writing.metal = set->metal;
        writing.type = example_type(set, 16.0F, 20.0F);
        writing.width = WRITING_WIDTH;
        writing.height = WRITING_HEIGHT;
        const control_recess recess = {.metal = set->metal,
                                       .form = CONTROL_WRITING_RECESS,
                                       .width = WRITING_WIDTH,
                                       .height = WRITING_HEIGHT,
                                       .corner = RECESS_CORNER,
                                       .active = writing.active};
        written line = {0};
        line.recess = example_alone(set, (example_title){"Text field", WRITINGS[index].name}, control_recess_kind(), &recess,
                                    sizeof recess, (example_size){WRITING_WIDTH, WRITING_HEIGHT, CONTROL_RECESS_ROOM});
        line.writing = example_keep(set, &writing, sizeof writing);
        example_show(set, control_writing_kind(), line.writing, EXAMPLE_MARGIN, EXAMPLE_MARGIN);
        example_let_answer(set, answer_writing, example_keep(set, &line, sizeof line));
    }
}

void make_controls(examples *set) {
    make_metal(set);
    make_lamps(set);
    make_keys(set);
    make_captions(set);
    make_sliders(set);
    make_writings(set);
}
