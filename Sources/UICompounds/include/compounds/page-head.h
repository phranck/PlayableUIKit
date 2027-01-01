/**
 * @file page-head.h
 * @brief The head of a page: a round key that leads back, and below it the display with the title and what the last press means.
 *
 * The kind compound_page_head_kind() takes a ::compound_page_head as its state. The surface is as wide as all columns of
 * ::compound_page_head::raster and as high as compound_page_head_height() tells, with #COMPOUND_PAGE_HEAD_ROOM on every side. The
 * field of the page begins #COMPOUND_PAGE_HEAD_GAP below the head and at the same left edge.
 *
 * The head stands still while the field below it scrolls, so that its display never leaves the screen.
 *
 * The head answers with #COMPOUND_PAGE_HEAD_BACK.
 */
#ifndef COMPOUNDS_PAGE_HEAD_H
#define COMPOUNDS_PAGE_HEAD_H

#include <compounds/key.h>
#include <compounds/raster.h>
#include <controls/recess.h>
#include <displays/display.h>

/** @brief Points around a head for the ring of its key and the seam of its display. */
#define COMPOUND_PAGE_HEAD_ROOM CONTROL_KEY_ROOM
/** @brief Points from the key to the display, and from the display to the field: 8 of metal and the seams at both sides. */
#define COMPOUND_PAGE_HEAD_GAP (8.0F + 2.0F * CONTROL_SEAM)
/** @brief Width and height of the key that leads back, in points. */
#define COMPOUND_PAGE_HEAD_KEY 44.0F

/** @brief The members of a head, as ui_member_number() tells them. */
enum {
    COMPOUND_PAGE_HEAD_RECESS = 1, /**< @brief The ::control_recess around the display. */
    COMPOUND_PAGE_HEAD_SCREEN,     /**< @brief The ::display_screen, which has the place for aids. */
    COMPOUND_PAGE_HEAD_RETURN      /**< @brief The ::compound_key that leads back. */
};

/** @brief The action of a head. */
enum {
    COMPOUND_PAGE_HEAD_BACK = 1 /**< @brief The page before this one is wanted. It has no value. */
};

/** @brief State of a head. Every text is UTF-8 and only read during ui_view_update(). */
typedef struct {
    control_metal metal;       /**< @brief The metal it lies in. #CONTROL_LIGHT by default. */
    display_phosphor phosphor; /**< @brief Color of the light. #DISPLAY_BLUE by default. */
    compound_raster raster;    /**< @brief The raster of the field below, whose width the display has as well. */
    const char *title;         /**< @brief The name of the page. One that is too long runs. */
    const char *text;     /**< @brief What the page is for or what the last press means, on up to three lines. An empty one shows
                               nothing. */
    control_outline back; /**< @brief The sign on the key that leads back. Without a ::control_outline::path, the default, there
                               is no key, and the display begins at the upper edge. */
    bool focused;         /**< @brief True while the keyboard operates that key, which a ring shows. False by default. */
    bool still;           /**< @brief True for whoever wants less motion: a long title ends in an ellipsis instead of running.
                               False by default. */
} compound_page_head;

/**
 * @brief The kind of a head.
 * @return the kind for ui_view_open()
 */
const ui_kind *compound_page_head_kind(void);

/**
 * @brief How high a head is, without the room around it.
 * @param state its state
 * @return the height in points
 */
float compound_page_head_height(const compound_page_head *state);

#endif
