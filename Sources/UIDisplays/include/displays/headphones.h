/**
 * @file headphones.h
 * @brief The headphones before a listener count on a small display.
 *
 * display_headphones_kind() takes a ::display_headphones. Put the picture above the dots but below the shade.
 * The surface has the size of the dots alone. It takes no presses and has no separate spoken name.
 */
#ifndef DISPLAYS_HEADPHONES_H
#define DISPLAYS_HEADPHONES_H

#include <displays/pane.h>

/** @brief Columns of the sign including both earpieces. */
#define DISPLAY_HEADPHONES_COLUMNS 9
/** @brief Rows of the sign, from the band to the bottom of the earpieces. */
#define DISPLAY_HEADPHONES_ROWS 7

/** @brief The only part of the sign. */
enum { DISPLAY_HEADPHONES_SIGN = 1 };

/** @brief State of the sign, copied by ui_view_update(). */
typedef struct {
    display_phosphor phosphor; /**< @brief Color of the dots, #DISPLAY_BLUE by default. */
    bool narrow;               /**< @brief True for the thinner earpieces of the sample page. False by default. */
} display_headphones;

/**
 * @brief The kind of the listener sign.
 * @return the shared kind for ui_view_open(). It stays valid and needs no release
 */
const ui_kind *display_headphones_kind(void);

#endif
