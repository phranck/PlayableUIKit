/**
 * @file raster.c
 * @brief Divides the width of a screen into columns.
 */
#include <compounds/raster.h>
#include <controls/recess.h>
#include <kit/kind.h>
#include <math.h>

/** @brief Width of a column in points that their number aims at. */
#define AIM 96.0F
/** @brief The share of the list where the page has only the fewest columns. */
#define LIST_SHARE 0.4F
/** @brief Widths of columns are multiples of one part in so many of a point, which are whole pixels on every screen. */
#define STEPS 2.0F

/**
 * @brief The width of a column, when a number of them fills some room.
 * @param room  the room in points
 * @param count number of columns
 * @return the width, rounded down to a whole step, or 0 when there is no room
 */
static float unit_of(float room, int count) {
    const float width = (room - (float)(count - 1) * CONTROL_SEAM) / (float)count;
    return width > 0.0F ? floorf(width * STEPS) / STEPS : 0.0F;
}

/**
 * @brief How many columns come closest to the width they aim at.
 * @param room  the room in points
 * @param least fewest columns
 * @return the number
 */
static int columns_of(float room, int least) {
    const int columns = (int)roundf((room + CONTROL_SEAM) / (AIM + CONTROL_SEAM));
    return columns > least ? columns : least;
}

compound_raster compound_raster_of(float screen) {
    if (!ui_side_fits(screen, 0.0F)) {
        return (compound_raster){COMPOUND_LEAST_COLUMNS, 0.0F};
    }
    const float room = screen - 2.0F * (COMPOUND_FIELD_MARGIN + CONTROL_SEAM);
    const int columns = columns_of(room, COMPOUND_LEAST_COLUMNS);
    return (compound_raster){columns, unit_of(room, columns)};
}

compound_raster_pair compound_raster_pair_of(float screen) {
    const compound_raster none = {COMPOUND_LEAST_COLUMNS, 0.0F};
    if (!ui_side_fits(screen, 0.0F)) {
        return (compound_raster_pair){none, none};
    }
    const float room = screen - 4.0F * (COMPOUND_FIELD_MARGIN + CONTROL_SEAM);
    // Between the last column of the list and the first one of the page there is no seam but the metal
    const int all = columns_of(room + CONTROL_SEAM, 2 * COMPOUND_LEAST_COLUMNS);
    const int columns = all - COMPOUND_LEAST_COLUMNS;
    const compound_raster page = {columns, columns == COMPOUND_LEAST_COLUMNS ? unit_of(room * (1.0F - LIST_SHARE), columns)
                                                                             : unit_of(room + CONTROL_SEAM, all)};
    const float list = room - compound_raster_span(&page, columns);
    const float seams = (float)(COMPOUND_LEAST_COLUMNS - 1) * CONTROL_SEAM;
    const float unit = page.unit > 0.0F ? (list - seams) / (float)COMPOUND_LEAST_COLUMNS : 0.0F;
    return (compound_raster_pair){{COMPOUND_LEAST_COLUMNS, unit}, page};
}

float compound_raster_span(const compound_raster *raster, int count) {
    return (float)count * raster->unit + (float)(count - 1) * CONTROL_SEAM;
}
