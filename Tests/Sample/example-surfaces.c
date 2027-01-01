/**
 * @file example-surfaces.c
 * @brief Examples of words, signs, pictures, tiles, panels and longer texts.
 */
#include "making.h"
#include <controls/panel.h>
#include <controls/picture.h>
#include <controls/prose.h>
#include <controls/recess.h>
#include <controls/tile.h>
#include <kit/number.h>

/** @brief Width of the labels, tiles and grounds in points. */
#define GROUND_WIDTH 200.0F
/** @brief Height of a ground below a label or a sign. */
#define GROUND_HEIGHT 44.0F
/** @brief Side of a sign. */
#define SIGN_SIDE 28.0F
/** @brief Side of a picture. */
#define PICTURE_SIDE 48.0F
/** @brief Radius of the corners of a picture. */
#define PICTURE_CORNER 10.0F
/** @brief Height of the panels. */
#define PANEL_HEIGHT 120.0F
/** @brief Height of the foot of a panel. */
#define PANEL_FOOT 44.0F
/** @brief Width of the longer text. */
#define PROSE_WIDTH 280.0F
/** @brief Points between two of its paragraphs. */
#define PROSE_GAP 12.0F
/** @brief Points between it and the edge of its recess. */
#define PROSE_MARGIN 16.0F
/** @brief Words longer than a label. */
#define LONG_WORDS "Every word that is printed on the metal"

/** @brief What lies behind words and signs. */
typedef enum {
    ON_METAL, /**< @brief Only the plate. */
    ON_HEAD,  /**< @brief A dark head. */
    ON_KEY    /**< @brief A flat key in the color of the label. */
} ground;

/** @brief A label and its name. */
typedef struct {
    const char *name;    /**< @brief Name of the example. */
    ground behind;       /**< @brief What it lies on. */
    control_label label; /**< @brief Its state without metal, type and width. */
} named_label;

/** @brief A sign and its name. */
typedef struct {
    const char *name;     /**< @brief Name of the example. */
    ground behind;        /**< @brief What it lies on. */
    control_drawing sign; /**< @brief Its state without metal, outline and size. */
} named_sign;

/** @brief A picture and its name. */
typedef struct {
    const char *name; /**< @brief Name of the example. */
    float corner;     /**< @brief Radius of its corners. */
    bool dimmed;      /**< @brief True for one that cannot be operated. */
} named_picture;

/** @brief A tile and its name. */
typedef struct {
    const char *name;  /**< @brief Name of the example. */
    control_tile tile; /**< @brief Its state without metal and size. */
} named_tile;

/** @brief A panel and its name. */
typedef struct {
    const char *name; /**< @brief Name of the example. */
    float foot;       /**< @brief Height of its foot. */
    bool floats;      /**< @brief True for one above the page. */
} named_panel;

/** @brief The labels. */
static const named_label LABELS[] = {
    {"On the metal", ON_METAL, {.text = "On the metal"}},
    {"Softer", ON_METAL, {.ink = CONTROL_SOFT_INK, .text = "What explains something"}},
    {"Dimmed", ON_METAL, {.text = "Not at present", .dimmed = true}},
    {"In the middle", ON_METAL, {.text = "In the middle", .side = CONTROL_CENTER}},
    {"At the right", ON_METAL, {.text = "At the right", .side = CONTROL_RIGHT}},
    {"Cut off", ON_METAL, {.text = LONG_WORDS}},
    {"Several lines", ON_METAL, {.text = LONG_WORDS, .wraps = true}},
    {"On a head", ON_HEAD, {.ink = CONTROL_HEAD_INK, .text = "ON A HEAD"}},
    {"Name on a head", ON_HEAD, {.ink = CONTROL_HEAD_NAME_INK, .text = "NAME ON A HEAD"}},
    {"On a gray key", ON_KEY, {.ink = CONTROL_CAP_INK, .text = "Gray", .side = CONTROL_CENTER}},
    {"On a green key", ON_KEY, {.ink = CONTROL_CAP_INK, .cap = CONTROL_GREEN_CAP, .text = "Green", .side = CONTROL_CENTER}},
    {"On an alarming key", ON_KEY, {.ink = CONTROL_CAP_INK, .cap = CONTROL_ALARM_CAP, .text = "Alarm", .side = CONTROL_CENTER}},
};
/** @brief The signs. */
static const named_sign SIGNS[] = {
    {"On the metal", ON_METAL, {.ink = CONTROL_PRINT_INK}},
    {"Softer", ON_METAL, {.ink = CONTROL_SOFT_INK}},
    {"Dimmed", ON_METAL, {.dimmed = true}},
    {"On a head", ON_HEAD, {.ink = CONTROL_HEAD_INK}},
    {"On a gray key", ON_KEY, {.ink = CONTROL_CAP_INK}},
    {"On a yellow key", ON_KEY, {.ink = CONTROL_CAP_INK, .cap = CONTROL_YELLOW_CAP}},
    {"On an alarming key", ON_KEY, {.ink = CONTROL_CAP_INK, .cap = CONTROL_ALARM_CAP}},
};
/** @brief The pictures that lie on something. */
static const named_picture PICTURES[] = {
    {"With corners", 0.0F, false}, {"With round corners", PICTURE_CORNER, false}, {"Dimmed", PICTURE_CORNER, true}};
/** @brief The tiles. */
static const named_tile TILES[] = {
    {"Of the metal", {.left_corner = CONTROL_OUTER_CORNER, .right_corner = CONTROL_OUTER_CORNER}},
    {"At both ends", {.left_corner = CONTROL_OUTER_CORNER, .right_corner = CONTROL_INNER_CORNER}},
    {"Head", {.form = CONTROL_HEAD_TILE, .left_corner = CONTROL_OUTER_CORNER, .right_corner = CONTROL_OUTER_CORNER}},
    {"Floating head",
     {.form = CONTROL_HEAD_TILE, .left_corner = CONTROL_OUTER_CORNER, .right_corner = CONTROL_OUTER_CORNER, .floats = true}},
};
/** @brief The panels. */
static const named_panel PANELS[] = {
    {"Card", 0.0F, false}, {"Card with a foot", PANEL_FOOT, false}, {"Floating", PANEL_FOOT, true}};
/** @brief A longer text. */
static const char STORY[] = "Everything in playable is a podcast. Being on air is a sign on it.\n"
                            "More about it is on playable.at.";
/** @brief The link in it. */
static const control_prose_link STORY_LINK = {.from = 87U, .length = 11U};

/**
 * @brief Begins an example with what lies behind words or a sign.
 * @param set    the examples
 * @param title  its name
 * @param behind what that is
 * @param color  color of a key
 * @param height height of the ground in points
 */
static void begin_ground(examples *set, example_title title, ground behind, control_cap_color color, float height) {
    const example_size size = {GROUND_WIDTH, height, behind == ON_KEY ? CONTROL_KEY_ROOM : 0.0F};
    if (behind == ON_KEY) {
        const control_key key = {.metal = set->metal,
                                 .shape = CONTROL_FLAT,
                                 .color = color,
                                 .width = GROUND_WIDTH,
                                 .height = height,
                                 .left_corner = CONTROL_OUTER_CORNER,
                                 .right_corner = CONTROL_OUTER_CORNER};
        (void)example_alone(set, title, control_key_kind(), &key, sizeof key, size);
        return;
    }
    if (behind == ON_HEAD) {
        const control_tile head = {.metal = set->metal, .form = CONTROL_HEAD_TILE, .width = GROUND_WIDTH, .height = height};
        (void)example_alone(set, title, control_tile_kind(), &head, sizeof head, size);
        return;
    }
    example_begin_on_metal(set, title, GROUND_WIDTH + 2.0F * EXAMPLE_MARGIN, height + 2.0F * EXAMPLE_MARGIN);
}

/**
 * @brief Labels and signs.
 * @param set the examples
 */
static void make_words(examples *set) {
    for (int index = 0; index < UI_COUNT(LABELS); index++) {
        control_label label = LABELS[index].label;
        label.metal = set->metal;
        label.type = example_type(set, 15.0F, 20.0F);
        label.width = GROUND_WIDTH - 2.0F * PICTURE_CORNER;
        label.spoken = true;
        const float height = control_label_height(&label);
        const float ground_height = height > GROUND_HEIGHT ? height : GROUND_HEIGHT;
        begin_ground(set, (example_title){"Label", LABELS[index].name}, LABELS[index].behind, label.cap, ground_height);
        example_show(set, control_label_kind(), example_keep(set, &label, sizeof label), EXAMPLE_MARGIN + PICTURE_CORNER,
                     EXAMPLE_MARGIN + (ground_height - height) / 2.0F);
    }
    for (int index = 0; index < UI_COUNT(SIGNS); index++) {
        control_drawing sign = SIGNS[index].sign;
        sign.metal = set->metal;
        sign.outline = EXAMPLE_PLUS;
        sign.width = SIGN_SIDE;
        sign.height = SIGN_SIDE;
        begin_ground(set, (example_title){"Sign", SIGNS[index].name}, SIGNS[index].behind, sign.cap, GROUND_HEIGHT);
        example_show(set, control_sign_kind(), example_keep(set, &sign, sizeof sign),
                     EXAMPLE_MARGIN + (GROUND_WIDTH - SIGN_SIDE) / 2.0F, EXAMPLE_MARGIN + (GROUND_HEIGHT - SIGN_SIDE) / 2.0F);
    }
}

/**
 * @brief Pictures, one of them let into a cap.
 * @param set the examples
 */
static void make_pictures(examples *set) {
    for (int index = 0; index < UI_COUNT(PICTURES); index++) {
        const control_picture picture = {.picture = set->icon,
                                         .width = PICTURE_SIDE,
                                         .height = PICTURE_SIDE,
                                         .corner = PICTURES[index].corner,
                                         .dimmed = PICTURES[index].dimmed};
        (void)example_alone(set, (example_title){"Picture", PICTURES[index].name}, control_picture_kind(), &picture,
                            sizeof picture, (example_size){PICTURE_SIDE, PICTURE_SIDE, 0.0F});
    }
    const control_key cap = {.metal = set->metal, .shape = CONTROL_ROUND, .width = CONTROL_CAP_SIDE, .height = CONTROL_CAP_SIDE};
    (void)example_alone(set, (example_title){"Picture", "Let into a cap"}, control_key_kind(), &cap, sizeof cap,
                        (example_size){CONTROL_CAP_SIDE, CONTROL_CAP_SIDE, CONTROL_KEY_ROOM});
    const control_picture flag = {.picture = set->flag,
                                  .width = COMPOUND_FLAG_WIDTH,
                                  .height = COMPOUND_FLAG_HEIGHT,
                                  .corner = CONTROL_INNER_CORNER,
                                  .let_in = true,
                                  .metal = set->metal};
    example_show(set, control_picture_kind(), example_keep(set, &flag, sizeof flag),
                 EXAMPLE_MARGIN + (CONTROL_CAP_SIDE - COMPOUND_FLAG_WIDTH) / 2.0F - CONTROL_PICTURE_ROOM,
                 EXAMPLE_MARGIN + (CONTROL_CAP_SIDE - COMPOUND_FLAG_HEIGHT) / 2.0F - CONTROL_PICTURE_ROOM);
}

/**
 * @brief Tiles in their recess, and panels.
 * @param set the examples
 */
static void make_grounds(examples *set) {
    for (int index = 0; index < UI_COUNT(TILES); index++) {
        control_tile tile = TILES[index].tile;
        tile.metal = set->metal;
        const bool has_neighbor = tile.left_corner > tile.right_corner;
        tile.width = has_neighbor ? (GROUND_WIDTH - CONTROL_SEAM) / 2.0F : GROUND_WIDTH;
        tile.height = GROUND_HEIGHT;
        const control_recess recess = {.metal = set->metal,
                                       .form = CONTROL_SEAMED_RECESS,
                                       .width = GROUND_WIDTH,
                                       .height = GROUND_HEIGHT,
                                       .corner = CONTROL_OUTER_CORNER};
        (void)example_alone(set, (example_title){"Tile", TILES[index].name}, control_recess_kind(), &recess, sizeof recess,
                            (example_size){GROUND_WIDTH, GROUND_HEIGHT, CONTROL_RECESS_ROOM});
        const float top = EXAMPLE_MARGIN - (tile.floats ? CONTROL_SEAM : 0.0F);
        example_show(set, control_tile_kind(), example_keep(set, &tile, sizeof tile), EXAMPLE_MARGIN, top);
        if (has_neighbor) {
            control_tile neighbor = tile;
            neighbor.left_corner = tile.right_corner;
            neighbor.right_corner = tile.left_corner;
            example_show(set, control_tile_kind(), example_keep(set, &neighbor, sizeof neighbor),
                         EXAMPLE_MARGIN + tile.width + CONTROL_SEAM, EXAMPLE_MARGIN);
        }
    }
    for (int index = 0; index < UI_COUNT(PANELS); index++) {
        const control_panel panel = {.metal = set->metal,
                                     .width = GROUND_WIDTH,
                                     .height = PANEL_HEIGHT,
                                     .foot = PANELS[index].foot,
                                     .floats = PANELS[index].floats};
        (void)example_alone(set, (example_title){"Panel", PANELS[index].name}, control_panel_kind(), &panel, sizeof panel,
                            (example_size){GROUND_WIDTH, PANEL_HEIGHT, CONTROL_PANEL_ROOM});
    }
}

/**
 * @brief A longer text in its recess.
 * @param set the examples
 */
static void make_story(examples *set) {
    const control_prose prose = {.metal = set->metal,
                                 .type = example_type(set, 15.0F, 21.0F),
                                 .text = STORY,
                                 .width = PROSE_WIDTH,
                                 .gap = PROSE_GAP,
                                 .links = &STORY_LINK,
                                 .link_count = 1};
    const float height = control_prose_height(&prose);
    const control_recess recess = {.metal = set->metal,
                                   .form = CONTROL_READING_RECESS,
                                   .width = PROSE_WIDTH + 2.0F * PROSE_MARGIN,
                                   .height = height + 2.0F * PROSE_MARGIN,
                                   .corner = CONTROL_OUTER_CORNER};
    (void)example_alone(set, (example_title){"Text", "With a link"}, control_recess_kind(), &recess, sizeof recess,
                        (example_size){recess.width, recess.height, CONTROL_RECESS_ROOM});
    example_show(set, control_prose_kind(), example_keep(set, &prose, sizeof prose), EXAMPLE_MARGIN + PROSE_MARGIN,
                 EXAMPLE_MARGIN + PROSE_MARGIN);
}

void make_surfaces(examples *set) {
    make_words(set);
    make_pictures(set);
    make_grounds(set);
    make_story(set);
}
