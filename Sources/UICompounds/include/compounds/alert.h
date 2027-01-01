/**
 * @file alert.h
 * @brief A question or a message above a page: a head with a title, a body with a text, and a darker foot with flat keys.
 *
 * The kind compound_alert_kind() takes a ::compound_alert as its state. The surface is as wide as ::compound_alert::width and as
 * high as compound_alert_height() tells, with #CONTROL_PANEL_ROOM on every side for its shadow. The host puts its middle into the
 * middle of the screen and covers the page behind it with black of the opacity #COMPOUND_ALERT_BACKDROP, which also keeps every
 * press from that page.
 *
 * The keys stand side by side at the right. Where they have no room for that, they lie below each other in the same order, each
 * as wide as the foot.
 *
 * The alert answers with #COMPOUND_ALERT_PRESSED and the place of the key.
 */
#ifndef COMPOUNDS_ALERT_H
#define COMPOUNDS_ALERT_H

#include <compounds/key.h>
#include <controls/panel.h>

/** @brief Width of an alert in points. A screen with less room gets a narrower one. */
#define COMPOUND_ALERT_WIDTH 320.0F
/** @brief Points of the page beside an alert at least. */
#define COMPOUND_ALERT_MARGIN 16.0F
/** @brief Opacity of the black behind an alert. */
#define COMPOUND_ALERT_BACKDROP 0.65F
/** @brief The most keys of an alert. */
#define COMPOUND_ALERT_KEYS 4

/** @brief The members of an alert, as ui_member_number() tells them. */
enum {
    COMPOUND_ALERT_PANEL = 1,                                        /**< @brief The ::control_panel. */
    COMPOUND_ALERT_TITLE,                                            /**< @brief The ::control_label with the title. */
    COMPOUND_ALERT_TEXT,                                             /**< @brief The ::control_label with the text. */
    COMPOUND_ALERT_KEY,                                              /**< @brief The first ::compound_key. The others follow. */
    COMPOUND_ALERT_RECESS = COMPOUND_ALERT_KEY + COMPOUND_ALERT_KEYS /**< @brief The ::control_recess of the first key. The others
                                                                        follow. */
};

/** @brief The action of an alert. */
enum {
    COMPOUND_ALERT_PRESSED = 1 /**< @brief A key was pressed. The value is its place among ::compound_alert::keys, from 0. */
};

/** @brief State of an alert. Every text is UTF-8 and only read during ui_view_update(). */
typedef struct {
    control_metal metal;      /**< @brief The metal it is made of. #CONTROL_LIGHT by default. */
    float width;              /**< @brief Width in points, #COMPOUND_ALERT_WIDTH or less. */
    const char *title;        /**< @brief What it is about. */
    control_type title_type;  /**< @brief How the title is set. */
    const char *text;         /**< @brief What it means. NULL, the default, or an empty one for a title alone. */
    control_type text_type;   /**< @brief How the text is set. Not read without one. */
    const compound_key *keys; /**< @brief The keys, only read during ui_view_update(). Each has a word. The alert makes them
                                 #CONTROL_FLAT and gives them their metal and their size. */
    int count;                /**< @brief Number of keys, 1 to #COMPOUND_ALERT_KEYS. */
} compound_alert;

/**
 * @brief The kind of an alert.
 * @return the kind for ui_view_open()
 */
const ui_kind *compound_alert_kind(void);

/**
 * @brief How high an alert is, without the room for its shadow.
 * @param state its state, which can be shown
 * @return the height in points
 */
float compound_alert_height(const compound_alert *state);

#endif
