/**
 * @file seek.h
 * @brief A seek bar with a mark for each chapter and a handle that covers the marks it passes.
 *
 * The kind display_seek_kind() takes a ::display_seek as its state. Its part lies over the dots of a display and under the
 * shade of its glass. Its size in points is display_field_length() of the columns by display_field_length() of
 * #DISPLAY_SEEK_ROWS. A change of position only changes its picture at the next whole step.
 *
 * The bar lets presses through. The player puts a sliding area over it for a pointer, a finger and aids.
 */
#ifndef DISPLAYS_SEEK_H
#define DISPLAYS_SEEK_H

#include <displays/glass.h>

/** @brief Columns of the handle, with a dark column on either side wherever there is room. */
#define DISPLAY_SEEK_HANDLE 3
/** @brief Rows of the bar, including the marks above it. */
#define DISPLAY_SEEK_ROWS 6

/** @brief The part of a seek bar. */
enum {
    DISPLAY_SEEK_BAR = 1 /**< @brief The dots of the bar, its marks and its handle. */
};

/** @brief A seek bar. Only the light and the width are needed while the duration is unknown. */
typedef struct {
    display_phosphor phosphor; /**< @brief Color of the light. #DISPLAY_BLUE by default. */
    int columns;               /**< @brief Width in dots, at least #DISPLAY_SEEK_HANDLE and at most #UI_LONGEST points across. */
    bool known;                /**< @brief True with a duration. False by default, for an empty bar without marks or handle. */
    int place;                 /**< @brief Step of the handle from 0, the default, to `columns` minus #DISPLAY_SEEK_HANDLE. */
    const int *marks; /**< @brief Distinct chapter steps in ascending order, in the same range as `place`. The host owns the
                           array, read only during ui_view_update(). `NULL` by default, for no marks. */
    int count;        /**< @brief Number of marks, from 0, the default, to one per step including both ends. */
    bool keeps_marks; /**< @brief True to reuse the marks on the same width, ignoring marks and count. Without a previous
                           bar of that width or a known duration the marks are empty. False by default. */
} display_seek;

/**
 * @brief The kind of a seek bar.
 * @return the shared kind for ui_view_open(). It stays valid and needs no release
 */
const ui_kind *display_seek_kind(void);

#endif
