/**
 * @file raster.h
 * @brief The sizes of the tiles in a field: how many columns a screen has, how wide they are, and how high each sort of tile is.
 *
 * All tiles of a field are equally wide, and that width follows from the screen. The heights are the same on every screen. A
 * finger does not grow with the screen, so a key keeps its size and the tile around it grows. A field lies in a
 * #CONTROL_SEAMED_RECESS as wide as compound_raster_span() over all of its columns, in the middle of its screen.
 */
#ifndef COMPOUNDS_RASTER_H
#define COMPOUNDS_RASTER_H

/** @brief Fewest columns of a field, because a row of keys may need as many. */
#define COMPOUND_LEAST_COLUMNS 4
/** @brief Points of metal beside a field at least. What a screen has left over goes there as well, so that all tiles stay equal.
 */
#define COMPOUND_FIELD_MARGIN 8.0F
/** @brief Height of a way to another page in points. */
#define COMPOUND_WAY_HEIGHT 48.0F
/** @brief Height of a head with a name or with words, in points. */
#define COMPOUND_HEAD_HEIGHT 32.0F
/** @brief Height of a head with a name and the words of the keys below it, in points. */
#define COMPOUND_WORDED_HEAD_HEIGHT 48.0F
/** @brief Height of a row of keys in points. A row of pictures is as high as a column is wide. */
#define COMPOUND_KEYS_HEIGHT 64.0F
/** @brief Height of the display above a field in points. */
#define COMPOUND_DISPLAY_HEIGHT 128.0F

/** @brief The columns of a field. */
typedef struct {
    int columns; /**< @brief Their number, at least #COMPOUND_LEAST_COLUMNS. */
    float unit;  /**< @brief Width of each in points, 0 where a screen has no room for them. */
} compound_raster;

/** @brief The columns of two fields side by side. */
typedef struct {
    compound_raster list; /**< @brief The left field with the list of pages. */
    compound_raster page; /**< @brief The right one with the page that was chosen. */
} compound_raster_pair;

/**
 * @brief The raster of a field that is alone on its screen.
 * @param screen width of the screen in points, without its safe areas
 * @return the columns, whose width is a multiple of half a point
 */
compound_raster compound_raster_of(float screen);

/**
 * @brief The rasters of two fields on one screen.
 *
 * Each has #COMPOUND_FIELD_MARGIN at both sides, so there is twice as much between them. The list has #COMPOUND_LEAST_COLUMNS, as
 * wide as those of the page. Only where the page has no more of them either, the list takes two fifths of the room, so that the
 * columns of the page are wider. The list also takes what is left over, so the width of its columns may be any number.
 *
 * @param screen width of the screen in points, without its safe areas
 * @return both rasters
 */
compound_raster_pair compound_raster_pair_of(float screen);

/**
 * @brief How wide some tiles side by side are, with the seams between them.
 * @param raster the raster
 * @param count  number of columns, at least 1
 * @return the width in points
 */
float compound_raster_span(const compound_raster *raster, int count);

#endif
