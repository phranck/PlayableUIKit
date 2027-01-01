/**
 * @file message.h
 * @brief A short message in the middle of a display, alone or with a word on a lit ground below it.
 */
#ifndef DISPLAYS_MESSAGE_H
#define DISPLAYS_MESSAGE_H

#include <displays/pane.h>

/** @brief Words on the lower display. The host owns the UTF-8 strings. They are read only during display_write_message(). */
typedef struct {
    const char *text;  /**< @brief Required message. */
    const char *retry; /**< @brief Word below it to try again, or NULL by default to center the message alone. */
    display_tone tone; /**< @brief Light of the message, from #DISPLAY_GHOST (the default) through #DISPLAY_PEAK. */
    int inset;         /**< @brief Columns on each side when shortening a message on a sample page.
                            Zero by default to leave the full message, clipped by the display. */
} display_message;

/**
 * @brief Writes a centered message and the optional word below it without clearing the other dots.
 * @param shown open display, retained by the caller
 * @param message what to write. A positive inset must leave room for at least one column
 * @param letters help of the host, or NULL for the display lettering alone
 * @return false without a display or message, with an invalid inset or tone, or if shortening runs out of memory
 */
bool display_write_message(display *shown, const display_message *message, const ui_letters *letters);

/** @brief The only part of a notice. Unwritten dots let the light below show through. */
enum { DISPLAY_NOTICE_WORDS = 1 };

/** @brief State of a centered message over the dots of a display. The origin is its first dot. The notice has no glass
 * or shade of its own. It takes no presses. The host gives the display its spoken name and any action for the message.
 * The strings belong to the host and are read only during ui_view_update(). */
typedef struct {
    display_message message;   /**< @brief Required words and light. A positive inset must leave at least one column. */
    display_phosphor phosphor; /**< @brief Color of the dots. #DISPLAY_BLUE by default. */
    int columns;               /**< @brief Dots across the display, at least one and at most #UI_LONGEST points. */
    int rows;                  /**< @brief Dots down the display, with the same limits. The words are clipped where necessary. */
} display_notice;

/**
 * @brief The kind of a ::display_notice. Only the rows with words have a picture. Put it below the shade.
 * @return the shared kind for ui_view_open(). It stays valid and needs no release
 */
const ui_kind *display_notice_kind(void);

#endif
