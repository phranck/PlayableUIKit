/**
 * @file tiles.h
 * @brief What compounds have in common: where a column of a field begins, blank tiles, keys that fill a tile, recesses and
 * displays.
 */
#ifndef TILES_H
#define TILES_H

#include <compounds/key.h>
#include <compounds/raster.h>
#include <controls/recess.h>
#include <displays/screen.h>
#include <kit/members.h>

/** @brief The most columns of a field that can be shown. A screen of #UI_LONGEST has fewer. */
#define COMPOUND_MOST_COLUMNS 64

/**
 * @brief Whether a field can have a raster of a host.
 * @param raster the raster
 * @return false when it has too few or too many columns, or their width is out of range
 */
bool compound_raster_fits(const compound_raster *raster);

/**
 * @brief Where a column begins.
 * @param raster the raster
 * @param column the column, from 0
 * @return the place in points
 */
float compound_column_start(const compound_raster *raster, int column);

/**
 * @brief Adds a tile without a key.
 * @param gathering the arrangement
 * @param number    number of the member
 * @param metal     its metal
 * @param place     where it lies
 */
void compound_add_tile(ui_gathering *gathering, uint32_t number, control_metal metal, ui_rect place);

/**
 * @brief Adds a key in a tile of the field. It is a picture or round, with the size that belongs to it.
 * @param gathering the arrangement
 * @param number    number of the member
 * @param key       what the host says about the key
 * @param metal     the metal of the field
 * @param place     where its tile lies
 */
void compound_add_key(ui_gathering *gathering, uint32_t number, const compound_key *key, control_metal metal, ui_rect place);

/**
 * @brief Adds the recess something lies in.
 * @param gathering the arrangement
 * @param number    number of the member
 * @param recess    the recess. Its size is that of the place
 * @param place     what lies in it
 */
void compound_add_recess(ui_gathering *gathering, uint32_t number, control_recess recess, ui_rect place);

/** @brief The numbers of the two members a display in the metal consists of. */
typedef struct {
    uint32_t recess; /**< @brief That of its ::control_recess. */
    uint32_t screen; /**< @brief That of its ::display_screen. */
} compound_display_numbers;

/**
 * @brief Adds a display with the seam around it.
 * @param gathering the arrangement
 * @param numbers   numbers of its members
 * @param metal     the metal it lies in
 * @param screen    the display
 * @param x         where its glass begins
 * @param y         the same downwards
 */
void compound_add_display(ui_gathering *gathering, compound_display_numbers numbers, control_metal metal,
                          const display_screen *screen, float x, float y);

#endif
