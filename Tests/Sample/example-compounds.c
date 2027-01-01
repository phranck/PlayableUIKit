/**
 * @file example-compounds.c
 * @brief Examples of the finished components that consist of others, up to an alert.
 */
#include "making.h"
#include <compounds/cover.h>
#include <compounds/module.h>
#include <compounds/page-head.h>
#include <compounds/way.h>
#include <controls/tile.h>
#include <kit/number.h>

/** @brief The raster of the heads of a page. */
static const compound_raster RASTER = {.columns = COMPOUND_LEAST_COLUMNS, .unit = 88.0F};
/** @brief Width of a tile around a key in points. */
#define TILE_WIDTH 88.0F
/** @brief Width of a flat key with a word. */
#define WORD_KEY 130.0F
/** @brief Side of a cover in points. */
#define COVER_SIDE 110.0F
/** @brief Radius of its corners. */
#define COVER_CORNER 5.0F

/** @brief A key and its name. */
typedef struct {
    const char *name; /**< @brief Name of the example. */
    compound_key key; /**< @brief Its state without what depends on the examples. */
    bool sign;        /**< @brief True for a plus on it. */
    bool flag;        /**< @brief True for a small picture on it. */
} named_key;

/** @brief A module and its name. */
typedef struct {
    const char *name;       /**< @brief Name of the example. */
    compound_module module; /**< @brief Its state without metal, width and font. */
} named_module;

/** @brief A cover and its name. */
typedef struct {
    const char *name;     /**< @brief Name of the example. */
    compound_cover cover; /**< @brief Its state without metal and size. It has a picture when there is no initial. */
} named_cover;

/** @brief A way and its name. */
typedef struct {
    const char *name; /**< @brief Name of the example. */
    compound_way way; /**< @brief Its state without metal, width and types. */
    bool picture;     /**< @brief True for a picture before its name. */
} named_way;

/** @brief A head of a page and its name. */
typedef struct {
    const char *name;        /**< @brief Name of the example. */
    compound_page_head head; /**< @brief Its state without metal and raster. */
    bool leads_back;         /**< @brief True for a key that leads back. */
} named_head;

/** @brief A lamp that shines. */
#define LIT_LAMP {.there = true, .color = CONTROL_GREEN_LIGHT, .strength = 1.0F}
/** @brief A lamp that is out. */
#define DARK_LAMP {.there = true, .color = CONTROL_GREEN_LIGHT}
/** @brief A round key. */
#define ROUND .shape = CONTROL_ROUND, .width = CONTROL_CAP_SIDE, .height = CONTROL_CAP_SIDE
/** @brief A flat key. */
#define FLAT                                                                                                                     \
    .shape = CONTROL_FLAT, .width = WORD_KEY, .height = CONTROL_FLAT_HEIGHT, .left_corner = CONTROL_OUTER_CORNER,                \
    .right_corner = CONTROL_OUTER_CORNER

/** @brief The keys. */
static const named_key KEYS[] = {
    {"Lamp off", {.key = {ROUND, .use = CONTROL_SWITCHES}, .lamp = DARK_LAMP}, false, false},
    {"Lamp on", {.key = {ROUND, .use = CONTROL_SWITCHES, .on = true}, .lamp = LIT_LAMP}, false, false},
    {"Sign", {.key = {ROUND}}, true, false},
    {"Sign on yellow", {.key = {ROUND, .color = CONTROL_YELLOW_CAP}}, true, false},
    {"Small picture", {.key = {ROUND}}, false, true},
    {"Word", {.key = {FLAT}, .word = "Cancel"}, false, false},
    {"Lamp and word", {.key = {FLAT, .use = CONTROL_SWITCHES, .on = true}, .lamp = LIT_LAMP, .word = "AirPlay"}, false, false},
    {"Sign and word", {.key = {FLAT, .color = CONTROL_BLUE_DISPLAY_CAP}, .word = "Import"}, true, false},
    {"In a tile",
     {.key = {ROUND, .use = CONTROL_SWITCHES}, .tile_width = TILE_WIDTH, .tile_height = COMPOUND_KEYS_HEIGHT, .lamp = DARK_LAMP},
     false,
     false},
    {"Lamp in the corner of its tile",
     {.key = {ROUND, .use = CONTROL_SWITCHES, .on = true},
      .tile_width = TILE_WIDTH,
      .tile_height = COMPOUND_KEYS_HEIGHT,
      .lamp = LIT_LAMP,
      .lamp_in_corner = true},
     false,
     true},
    {"Picture in a tile",
     {.key = {.shape = CONTROL_PICTURE_KEY,
              .width = CONTROL_CAP_SIDE,
              .height = CONTROL_CAP_SIDE,
              .use = CONTROL_SWITCHES,
              .on = true},
      .tile_width = TILE_WIDTH,
      .tile_height = TILE_WIDTH,
      .lamp = LIT_LAMP},
     false,
     false},
    {"Down", {.key = {ROUND, .down = true}, .lamp = LIT_LAMP}, false, false},
    {"Locked", {.key = {FLAT, .locked = true}, .lamp = DARK_LAMP, .word = "Locked"}, false, false},
    {"Focused", {.key = {FLAT, .focused = true}, .word = "Focused"}, false, false},
};
/** @brief The modules. */
static const named_module MODULES[] = {
    {"Display alone", {.name = "No speakers", .detail = "Look for some", .lit = true}},
    {"Key without a fader",
     {.name = "Mac",
      .detail = "Built in",
      .lit = true,
      .has_key = true,
      .lamp = LIT_LAMP,
      .key = {.use = CONTROL_SWITCHES, .on = true}}},
    {"Speaker that plays",
     {.name = "Küche",
      .detail = "HomePod mini",
      .lit = true,
      .has_key = true,
      .key = {.color = CONTROL_GREEN_CAP, .use = CONTROL_SWITCHES, .on = true, .down = true},
      .lamp = LIT_LAMP,
      .caption = "SOLO",
      .has_fader = true,
      .fader = {.level = 0.6F}}},
    {"Speaker that is silent",
     {.name = "Wohnzimmer",
      .detail = "HomePod",
      .has_key = true,
      .key = {.color = CONTROL_GREEN_CAP, .use = CONTROL_SWITCHES},
      .lamp = DARK_LAMP,
      .caption = "SOLO",
      .has_fader = true,
      .fader = {.level = 0.3F}}},
    {"More contrast", {.name = "Bad", .detail = "HomePod", .strong = true, .has_key = true, .lamp = DARK_LAMP}},
};
/** @brief The covers. */
static const named_cover COVERS[] = {
    {"Picture", {.pointed = false}},
    {"Can grow", {.pointed = true}},
    {"Can shrink", {.arrows = CONTROL_GLASS_SMALLER, .pointed = true}},
    {"Initial", {.initial = "P"}},
    {"Initial in amber", {.initial = "Ä", .phosphor = DISPLAY_AMBER}},
};
/** @brief The ways. */
static const named_way WAYS[] = {
    {"Name and note", {.name = "Player", .note = "Light"}, false},
    {"Picture and second line", {.name = "AirplayKit", .line = "Play on several speakers", .note = "Free"}, true},
    {"Its page is open", {.name = "Player", .lamp = LIT_LAMP, .open = true}, false},
    {"Its page is not open", {.name = "Account", .note = "tim", .lamp = DARK_LAMP}, false},
    {"Too long", {.name = "A page whose name is longer than its way", .note = "and a longer note"}, false},
    {"Locked", {.name = "Locked", .locked = true}, false},
    {"Focused", {.name = "Focused", .focused = true}, false},
};
/** @brief The heads of a page. */
static const named_head HEADS[] = {
    {"First page", {.title = "Settings", .text = "Choose what to change."}, false},
    {"Page with a way back", {.title = "Player", .text = "The metal is light."}, true},
    {"Long title",
     {.title = "A page with a very long name", .text = "The title runs. This text has room on up to three lines."},
     true},
    {"Less motion", {.title = "A page with a very long name", .text = "", .still = true}, true},
    {"Focused", {.phosphor = DISPLAY_AMBER, .title = "Player", .text = "The keyboard is on the key.", .focused = true}, true},
};

/**
 * @brief Lets a key with a lamp switch.
 * @param held   the ::compound_key
 * @param action its action
 */
static void answer_key(void *held, ui_action action) {
    if (action.name == CONTROL_KEY_PRESSED) {
        example_press_key(held);
    }
}

/**
 * @brief Finished keys, some of them in a tile.
 * @param set the examples
 */
static void make_keys(examples *set) {
    for (int index = 0; index < UI_COUNT(KEYS); index++) {
        compound_key key = KEYS[index].key;
        key.key.metal = set->metal;
        key.key.picture = key.key.shape == CONTROL_PICTURE_KEY ? set->icon : NULL;
        key.flag = KEYS[index].flag ? set->flag : NULL;
        key.sign = KEYS[index].sign ? EXAMPLE_PLUS : (control_outline){0};
        key.type = example_type(set, 15.0F, 20.0F);
        const bool tiled = key.tile_width > 0.0F;
        const example_size size = {tiled ? key.tile_width : key.key.width, tiled ? key.tile_height : key.key.height,
                                   tiled ? 0.0F : CONTROL_KEY_ROOM};
        compound_key *const kept =
            example_alone(set, (example_title){"Finished key", KEYS[index].name}, compound_key_kind(), &key, sizeof key, size);
        example_let_answer(set, answer_key, kept);
    }
}

/**
 * @brief Takes the key and the fader of a module into its state.
 * @param held   the ::compound_module
 * @param action its action
 */
static void answer_module(void *held, ui_action action) {
    compound_module *const module = held;
    if (action.name == COMPOUND_MODULE_PRESSED && module->key.use == CONTROL_SWITCHES) {
        module->key.on = !module->key.on;
        module->key.down = module->has_fader && module->key.on;
        module->lit = module->key.on;
        module->lamp.strength = module->key.on ? 1.0F : 0.0F;
    }
    if (action.name == COMPOUND_MODULE_MOVED) {
        module->fader.level = action.value;
        module->fader.by_hand = true;
    }
}

/**
 * @brief Modules, such as those of the speakers.
 * @param set the examples
 */
static void make_modules(examples *set) {
    for (int index = 0; index < UI_COUNT(MODULES); index++) {
        compound_module module = MODULES[index].module;
        module.metal = set->metal;
        module.width = COMPOUND_MODULE_WIDTH;
        module.font = set->font;
        compound_module *const kept =
            example_alone(set, (example_title){"Module", MODULES[index].name}, compound_module_kind(), &module, sizeof module,
                          (example_size){COMPOUND_MODULE_WIDTH, COMPOUND_MODULE_HEIGHT, COMPOUND_MODULE_ROOM});
        example_let_answer(set, answer_module, kept);
    }
}

/**
 * @brief Covers with a picture and with an initial.
 * @param set the examples
 */
static void make_covers(examples *set) {
    for (int index = 0; index < UI_COUNT(COVERS); index++) {
        compound_cover cover = COVERS[index].cover;
        cover.metal = set->metal;
        cover.picture = cover.initial == NULL ? set->icon : NULL;
        cover.side = COVER_SIDE;
        cover.corner = COVER_CORNER;
        (void)example_alone(set, (example_title){"Cover", COVERS[index].name}, compound_cover_kind(), &cover, sizeof cover,
                            (example_size){COVER_SIDE, COVER_SIDE, COMPOUND_COVER_ROOM});
    }
}

/**
 * @brief Opens or closes the page of a way that has a lamp.
 * @param held   the ::compound_way
 * @param action its action
 */
static void answer_way(void *held, ui_action action) {
    compound_way *const way = held;
    if (action.name == CONTROL_KEY_PRESSED && way->lamp.there) {
        way->open = !way->open;
        way->lamp.strength = way->open ? 1.0F : 0.0F;
    }
}

/**
 * @brief Ways and heads of a page.
 * @param set the examples
 */
static void make_page_parts(examples *set) {
    const float width = compound_raster_span(&RASTER, RASTER.columns);
    for (int index = 0; index < UI_COUNT(WAYS); index++) {
        compound_way way = WAYS[index].way;
        way.metal = set->metal;
        way.width = width;
        way.picture = WAYS[index].picture ? set->icon : NULL;
        way.name_type = example_type(set, 16.0F, 20.0F);
        way.line_type = example_type(set, 12.0F, 16.0F);
        way.note_type = example_type(set, 14.0F, 18.0F);
        way.sign = way.lamp.there ? (control_outline){0} : EXAMPLE_ON;
        compound_way *const kept = example_alone(set, (example_title){"Way to a page", WAYS[index].name}, compound_way_kind(),
                                                 &way, sizeof way, (example_size){width, compound_way_height(&way), 0.0F});
        example_let_answer(set, answer_way, kept);
    }
    for (int index = 0; index < UI_COUNT(HEADS); index++) {
        compound_page_head head = HEADS[index].head;
        head.metal = set->metal;
        head.raster = RASTER;
        head.back = HEADS[index].leads_back ? EXAMPLE_BACK : (control_outline){0};
        (void)example_alone(set, (example_title){"Head of a page", HEADS[index].name}, compound_page_head_kind(), &head,
                            sizeof head, (example_size){width, compound_page_head_height(&head), COMPOUND_PAGE_HEAD_ROOM});
    }
}

/**
 * @brief Gives an alert its metal, its types and its keys.
 * @param set   the examples
 * @param alert its state without them
 * @param keys  its keys without types
 * @param count number of keys, 1 to #COMPOUND_ALERT_KEYS
 * @return the state. It has no keys when there is no room, and nobody can measure it then
 */
static compound_alert finished_alert(examples *set, compound_alert alert, const compound_key *keys, int count) {
    compound_key typed[COMPOUND_ALERT_KEYS] = {0};
    for (int index = 0; index < count; index++) {
        typed[index] = keys[index];
        typed[index].type = example_type(set, 15.0F, 20.0F);
    }
    alert.metal = set->metal;
    alert.width = COMPOUND_ALERT_WIDTH;
    alert.title_type = example_type(set, 18.0F, 24.0F);
    alert.text_type = example_type(set, 14.0F, 19.0F);
    alert.keys = example_keep(set, typed, sizeof typed);
    alert.count = count;
    return alert;
}

compound_alert example_question(examples *set) {
    const compound_key keys[] = {{.key = {.color = CONTROL_YELLOW_CAP}, .word = "Cancel"},
                                 {.key = {.color = CONTROL_ALARM_CAP}, .word = "Sign out"}};
    return finished_alert(set, (compound_alert){.title = "Sign out?", .text = "Your podcasts stay on this device."}, keys,
                          UI_COUNT(keys));
}

/**
 * @brief An alert on the metal.
 * @param set   the examples
 * @param name  name of its state
 * @param alert its state
 */
static void make_alert(examples *set, const char *name, compound_alert alert) {
    const float height = alert.keys != NULL ? compound_alert_height(&alert) : 0.0F;
    (void)example_alone(set, (example_title){"Alert", name}, compound_alert_kind(), &alert, sizeof alert,
                        (example_size){COMPOUND_ALERT_WIDTH, height, CONTROL_PANEL_ROOM});
}

/**
 * @brief The alerts.
 * @param set the examples
 */
static void make_alerts(examples *set) {
    const compound_key fine[] = {{.word = "OK"}};
    const compound_key lengthy[] = {{.key = {.color = CONTROL_YELLOW_CAP}, .word = "Keep everything as it is"},
                                    {.key = {.color = CONTROL_ALARM_CAP}, .word = "Remove from all devices"}};
    const compound_alert saved = {.title = "Everything is saved"};
    const compound_alert removal = {.title = "Remove the podcast?", .text = "Its episodes go with it."};
    make_alert(set, "Title alone", finished_alert(set, saved, fine, UI_COUNT(fine)));
    make_alert(set, "Question", example_question(set));
    make_alert(set, "Long keys", finished_alert(set, removal, lengthy, UI_COUNT(lengthy)));
}

void make_compounds(examples *set) {
    make_keys(set);
    make_modules(set);
    make_page_parts(set);
    make_alerts(set);
    make_covers(set);
}
