/**
 * @file writing.h
 * @brief One line somebody writes: the text, the mark between its characters, and the selection.
 *
 * The kind control_writing_kind() takes a ::control_writing as its state. The surface is as large as the field, which lies in a
 * ::control_recess of the form #CONTROL_WRITING_RECESS. The text stands #CONTROL_WRITING_MARGIN from both ends and moves so that
 * the mark is always in sight. Without the keyboard it shows its beginning.
 *
 * The kit takes no typing, because only a system knows every keyboard, its dictation and its passwords. The host has a text field
 * of the system in the same place, which nobody sees, and hands its text, its mark and its selection over after every change. A
 * press on the line answers with the character it means, and the host puts the mark of its own field there.
 *
 * Places are counted in characters of Unicode from the beginning of the text, 0 for the place before the first one. A press may
 * mean a place within several characters that look like one. The field of the system knows better, so its answer counts.
 */
#ifndef CONTROLS_WRITING_H
#define CONTROLS_WRITING_H

#include <controls/label.h>

/** @brief Points between the text and both ends of the field. */
#define CONTROL_WRITING_MARGIN 10.0F
/** @brief The most characters of a line. */
#define CONTROL_WRITING_MOST 1024

/** @brief The parts of a line. */
enum {
    CONTROL_WRITING_FIELD = 1, /**< @brief The whole field, which has no picture and takes the press. */
    CONTROL_WRITING_SELECTION, /**< @brief The ground of the selected characters, only while there are some. */
    CONTROL_WRITING_TEXT,      /**< @brief The text, only while there is one. */
    CONTROL_WRITING_MARK /**< @brief The mark, only for whoever writes and has nothing selected. Its course lets it blink. */
};

/** @brief The actions of a line. */
enum {
    CONTROL_WRITING_PLACED = 1, /**< @brief The mark goes to the place in the value, and nothing is selected any more. */
    CONTROL_WRITING_EXTENDED    /**< @brief The mark goes there, and everything up to where the press began is selected. */
};

/** @brief State of a line. */
typedef struct {
    control_metal metal; /**< @brief The metal around the field. #CONTROL_LIGHT by default. */
    control_type type;   /**< @brief How the text is set. */
    const char *text;    /**< @brief The text in UTF-8, only read during ui_view_update(). It may be empty. */
    float width;         /**< @brief Width of the field in points, above twice #CONTROL_WRITING_MARGIN. */
    float height;        /**< @brief Its height in points, at least that of a line. */
    int mark;            /**< @brief Place of the mark, 0 to the number of characters. */
    int anchor;          /**< @brief Where the selection began. The same as `mark` while nothing is selected. */
    bool hidden;         /**< @brief True for a password, which shows a dot for each character. False by default. */
    bool active;         /**< @brief True while the keyboard writes here. False by default. */
    bool still;          /**< @brief True for whoever wants less motion: the mark does not blink. False by default. */
    bool locked;         /**< @brief True while nobody can write here. False by default. */
} control_writing;

/**
 * @brief The kind of a line somebody writes.
 * @return the kind for ui_view_open()
 */
const ui_kind *control_writing_kind(void);

#endif
