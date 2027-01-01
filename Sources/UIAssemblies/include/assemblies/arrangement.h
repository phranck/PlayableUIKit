/**
 * @file arrangement.h
 * @brief Where every part of a player stands on its plate.
 *
 * The places follow from the plate alone, before anything is drawn. A player has a large form with a cover, two displays and all
 * its keys, and a small one with a cover, one display and PLAY. Each form has its own order on a plate that is higher than wide
 * and on one that is wider than high.
 *
 * All places count from the upper left corner of the plate.
 */
#ifndef ASSEMBLIES_ARRANGEMENT_H
#define ASSEMBLIES_ARRANGEMENT_H

#include <stdbool.h>
#include <ui/geometry.h>

/** @brief Lamps over the three speed keys of the large player. */
#define ASSEMBLY_SPEED_LAMPS 11

/** @brief The keys that get a place. */
typedef enum {
    ASSEMBLY_KEY_BACK,     /**< @brief Back in an episode. */
    ASSEMBLY_KEY_PLAY,     /**< @brief PLAY, the only key every plate has a place for. */
    ASSEMBLY_KEY_AHEAD,    /**< @brief Ahead in an episode. */
    ASSEMBLY_KEY_SLOWER,   /**< @brief A step slower. */
    ASSEMBLY_KEY_NORMAL,   /**< @brief The usual speed. */
    ASSEMBLY_KEY_FASTER,   /**< @brief A step faster. */
    ASSEMBLY_KEY_STOP,     /**< @brief STOP. */
    ASSEMBLY_KEY_MUTE,     /**< @brief MUTE. */
    ASSEMBLY_KEY_CHAPTERS, /**< @brief The list of chapters. */
    ASSEMBLY_KEY_CHAT,     /**< @brief The chat of a broadcast, only on the large plate of a Mac. */
    ASSEMBLY_KEY_NEXT,     /**< @brief What comes next. On a Mac it has the place of #ASSEMBLY_KEY_CHAT. */
    ASSEMBLY_KEY_AIRPLAY,  /**< @brief The speakers. */
    ASSEMBLY_KEY_SHELF,    /**< @brief From the shelf into a window and back, only on a Mac. */
    ASSEMBLY_KEY_COLORS,   /**< @brief The first of three keys side by side for the color of the light. */
    ASSEMBLY_KEYS          /**< @brief How many places there are. No key. */
} assembly_key;

/** @brief What a plate belongs to. */
typedef enum {
    ASSEMBLY_ON_MAC,   /**< @brief A shelf or a window of a Mac, the default. */
    ASSEMBLY_ON_PHONE, /**< @brief The screen of an iPhone, up to its edges. */
    ASSEMBLY_ON_PAD    /**< @brief The screen of an iPad, up to its edges. */
} assembly_plate_kind;

/** @brief A plate that is to be arranged. */
typedef struct {
    assembly_plate_kind kind; /**< @brief What it belongs to. #ASSEMBLY_ON_MAC by default. */
    float width;              /**< @brief Width in points, without an extension for speakers. Above 0, up to #UI_LONGEST. */
    float height;             /**< @brief Height in points. Above 0, up to #UI_LONGEST. */
    bool large;               /**< @brief True for the large form. False by default. */
    float top;    /**< @brief How far the signs of an iPhone reach into it from above. 0 by default, others do not need it. */
    float side;   /**< @brief The same from the left and from the right. */
    float bottom; /**< @brief The same from below. */
} assembly_plate;

/** @brief The first rows of the lines on the large display. A broadcast has three lines, which share the free rows. */
typedef struct {
    int kind;       /**< @brief What it is, and the state at the right. */
    int name;       /**< @brief The podcast. */
    int title;      /**< @brief The episode. */
    int chapter;    /**< @brief The chapter. */
    int time;       /**< @brief The place in the episode and the time that is left. */
    int seek;       /**< @brief From here on down the display takes the pointer for the place in the episode. */
    int seek_bar;   /**< @brief The bar for that place. */
    int live_name;  /**< @brief The podcast of a broadcast. */
    int live_title; /**< @brief The title of a broadcast. */
    int live_time;  /**< @brief How long a broadcast runs, and its listeners. */
    int count;      /**< @brief All rows of the display. */
} assembly_lines;

/** @brief The place of a display. */
typedef struct {
    ui_rect glass; /**< @brief Its glass. */
    ui_rect dots;  /**< @brief The area of its dots within the glass. */
} assembly_display;

/** @brief The places on a plate. What a plate has no place for is 0 throughout. */
typedef struct {
    bool large;                   /**< @brief True for the large form. */
    bool lies;                    /**< @brief True for the small form on a plate that is wider than high. */
    bool low;                     /**< @brief True where the small display has only two lines of small letters. */
    float key_side;               /**< @brief Side of every key. */
    float caption_fall;           /**< @brief From the upper edge of a key to the line its caption stands on. */
    ui_rect cover;                /**< @brief The cover. Its recess reaches into it. */
    ui_point live;                /**< @brief The middle of the word LIVE, on the line it stands on. */
    float live_rise;              /**< @brief From there up to the middle of its lamp. */
    ui_point keys[ASSEMBLY_KEYS]; /**< @brief The upper left corner of each ::assembly_key. */
    ui_point pair;                /**< @brief The first key in the bank of STOP and MUTE beside an episode. */
    float speed_step;             /**< @brief From one of the eleven lamps of the speed to the next. */
    assembly_display upper;       /**< @brief The upper display, or the only one of the small form. */
    assembly_display lower;       /**< @brief The lower display. */
    assembly_display list;        /**< @brief The display of an open list, over the lower one or over both. */
    int columns;                  /**< @brief Columns of dots of the large displays. */
    int lower_rows;               /**< @brief Rows of dots of the lower display. */
    int list_rows;                /**< @brief Rows of dots of an open list. */
    assembly_lines lines;         /**< @brief The lines of the upper display. */
    int state_column;             /**< @brief The first column of the state. */
    int rest_column;              /**< @brief The first column of the time that is left, or of the number of listeners. */
    int strip_length;             /**< @brief Dots of the small display along its letters. */
    int strip_depth;              /**< @brief Dots of the small display across them. */
    ui_rect speakers; /**< @brief Where the speakers stand over the displays. A Mac has them on an extension instead. */
    int modules;      /**< @brief How many modules of speakers are in sight there at the same time. */
} assembly_arrangement;

/**
 * @brief Finds the places on a plate.
 * @param plate     the plate
 * @param broadcast true while a broadcast is played. STOP and MUTE then follow PLAY in one bank
 * @param places    receives the places, all 0 after a failure
 * @return false when a pointer is NULL, a number of the plate is out of range, or the plate is too small for its displays
 */
bool assembly_arrange(const assembly_plate *plate, bool broadcast, assembly_arrangement *places);

#endif
