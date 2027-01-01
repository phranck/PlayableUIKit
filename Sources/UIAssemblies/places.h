/**
 * @file places.h
 * @brief What the plates of all devices share: the measures of their parts, and how displays and banks of keys get their places.
 */
#ifndef ASSEMBLY_PLACES_H
#define ASSEMBLY_PLACES_H

#include <assemblies/arrangement.h>
#include <compounds/module.h>
#include <controls/caption.h>
#include <controls/lamp.h>
#include <controls/recess.h>
#include <displays/glass.h>
#include <kit/kind.h>
#include <kit/number.h>
#include <math.h>

/** @brief Points the wall of the recess around the cover and the displays covers. */
#define RECESS_WALL COMPOUND_MODULE_WALL
/** @brief Metal beside the glass on the large plate of a Mac. */
#define MAC_MARGIN 16.0F
/** @brief From the edge of the plate to a slot or the recess of a module. */
#define MAC_METAL_EDGE (MAC_MARGIN - RECESS_WALL)
/** @brief Metal between two slots side by side on a large plate. */
#define BANK_GAP COMPOUND_MODULE_GAP
/** @brief Keys of a bank for the speed, display colors or sound. */
#define BANK_KEYS 3
/** @brief Metal between two modules of speakers one below the other. */
#define MODULE_GAP 14.0F
/** @brief From the upper edge of a key to that of the lamp above it. */
#define LAMP_TOP (CONTROL_RECESS_GAP + CONTROL_LAMP_RISE + CONTROL_LAMP_SIZE / 2.0F)
/** @brief Side of the cover on a small plate that is higher than wide. */
#define SMALL_COVER 64.0F

/** @brief A bank of keys: which ones, from left to right. */
typedef struct {
    const assembly_key *keys; /**< @brief Its keys. */
    int count;                /**< @brief How many. */
} assembly_bank;

/**
 * @brief From the upper edge of a key to the line its caption stands on.
 * @param key side of the key
 * @return the distance in points
 */
static inline float assembly_caption_fall(float key) { return key + CONTROL_RECESS_GAP + CONTROL_CAPTION_DROP; }

/**
 * @brief The right edge of a rectangle.
 * @param area the rectangle
 * @return its distance from the left edge of the plate
 */
static inline float assembly_right_of(ui_rect area) { return area.x + area.w; }

/**
 * @brief The lower edge of a rectangle.
 * @param area the rectangle
 * @return its distance from the upper edge of the plate
 */
static inline float assembly_bottom_of(ui_rect area) { return area.y + area.h; }

/**
 * @brief How many rows of dots fit into a display.
 * @param height height of its glass
 * @return the rows, below 1 when there is no room for any
 */
int assembly_rows_in(float height);

/**
 * @brief The area of the dots that fills a display.
 * @param glass the glass
 * @return the area. The gap behind the last dot lies outside of it
 */
ui_rect assembly_dots_in(ui_rect glass);

/**
 * @brief A display with rows of dots from its upper edge. What they leave free lies below them.
 * @param glass the glass
 * @param rows  rows of dots
 * @return the display
 */
assembly_display assembly_display_from_top(ui_rect glass, int rows);

/**
 * @brief A display with rows of dots in its middle. What they leave free lies above and below them alike.
 * @param glass the glass
 * @param rows  rows of dots
 * @return the display
 */
assembly_display assembly_display_in_middle(ui_rect glass, int rows);

/**
 * @brief The glass over an upper and a lower display with the same left edge and the same width.
 * @param upper the glass of the upper one
 * @param lower the glass of the lower one
 * @return the glass from the upper edge of the first to the lower edge of the second
 */
ui_rect assembly_glass_over(ui_rect upper, ui_rect lower);

/**
 * @brief The lines of the large display.
 * @param air  free rows between two lines
 * @param edge free rows at the upper and at the lower edge
 * @return their rows
 */
assembly_lines assembly_lines_with(int air, int edge);

/**
 * @brief Puts the keys of a bank side by side.
 * @param places receives their places. Its ::assembly_arrangement::key_side is set
 * @param bank   the keys
 * @param first  the upper left corner of the first one
 */
void assembly_place_bank(assembly_arrangement *places, assembly_bank bank, ui_point first);

/**
 * @brief Puts the keys for speed and sound to the left end of two rows: the speed into the upper one, and into the lower one PLAY
 * with what an episode or a broadcast has beside it.
 * @param places    receives their places and the step of the lamps. Its ::assembly_arrangement::key_side is set
 * @param first     the upper left corner of the first key in the upper row
 * @param lower     the upper edge of the keys in the lower row
 * @param broadcast true for a broadcast
 */
void assembly_place_sound_keys(assembly_arrangement *places, ui_point first, float lower, bool broadcast);

/**
 * @brief Puts LIVE and the display between the cover and PLAY on a small plate that is higher than wide.
 * @param places receives their places. Its cover, its key PLAY and the place of LIVE from the left are set
 * @param spare  how much further right than in the middle of a glass without spare room its dots stand
 */
void assembly_place_upright_strip(assembly_arrangement *places, float spare);

/**
 * @brief Arranges a plate of a Mac.
 * @param places    receives the places. Its form, its key and what follows from them are set
 * @param plate     the plate
 * @param broadcast true for a broadcast
 */
void assembly_arrange_on_mac(assembly_arrangement *places, const assembly_plate *plate, bool broadcast);

/**
 * @brief Arranges a plate that is operated with fingers.
 * @param places    receives the places. Its form is set
 * @param plate     the plate
 * @param broadcast true for a broadcast
 */
void assembly_arrange_for_touch(assembly_arrangement *places, const assembly_plate *plate, bool broadcast);

#endif
