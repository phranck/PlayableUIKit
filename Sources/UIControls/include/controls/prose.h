/**
 * @file prose.h
 * @brief A longer text to read, in paragraphs and with links.
 *
 * The kind control_prose_kind() takes a ::control_prose as its state. The surface is as wide as ::control_prose::width and as
 * high as control_prose_height() tells. Its ground is clear, so it lies on whatever is behind it.
 *
 * Every paragraph is a part that aids read. The host tells them its words. A link has a part on each of its lines, and the first
 * one of them is what aids operate.
 */
#ifndef CONTROLS_PROSE_H
#define CONTROLS_PROSE_H

#include <controls/label.h>
#include <stddef.h>

/** @brief The most paragraphs of a text. */
#define CONTROL_PROSE_PARAGRAPHS 40
/** @brief The most links in a text. */
#define CONTROL_PROSE_LINKS 24
/** @brief The most lines of a link that take a press. One that is longer takes it on its first lines. */
#define CONTROL_PROSE_LINK_LINES 4

/** @brief The parts of a text. */
enum {
    CONTROL_PROSE_PARAGRAPH = 1, /**< @brief The first paragraph. The others follow. */
    /** @brief The first line of the first link. Its other lines follow, and then those of the next link. */
    CONTROL_PROSE_LINK = CONTROL_PROSE_PARAGRAPH + CONTROL_PROSE_PARAGRAPHS
};

/** @brief The action of a text. */
enum {
    CONTROL_PROSE_FOLLOWED = 1 /**< @brief A link was pressed. The value is its place among ::control_prose::links, from 0. */
};

/** @brief A piece of a text that leads somewhere. It is underlined in red. */
typedef struct {
    size_t from;   /**< @brief Where it begins in the text, in bytes. */
    size_t length; /**< @brief Its bytes, at least 1. It ends within the text. */
} control_prose_link;

/** @brief State of a text. */
typedef struct {
    control_metal metal; /**< @brief The metal it belongs to. #CONTROL_LIGHT by default. */
    control_type type;   /**< @brief How it is set. */
    const char *text;    /**< @brief The words in UTF-8, only read during ui_view_update(). At least one character. A line feed
                              ends a paragraph, and one space stands between two words. The font has every character. */
    float width;         /**< @brief Room for a line in points, above 0. */
    float gap;           /**< @brief Additional room between two paragraphs in points. 0 by default. */
    const control_prose_link *links; /**< @brief The links, only read during ui_view_update(). NULL for none, the default. */
    int link_count;                  /**< @brief Number of links, 0, the default, to #CONTROL_PROSE_LINKS. */
} control_prose;

/**
 * @brief The kind of a text.
 * @return the kind for ui_view_open(). It refuses a text that is higher than #UI_LONGEST
 */
const ui_kind *control_prose_kind(void);

/**
 * @brief How high a text is.
 * @param state its state. Its links are not read
 * @return the height in points, at least that of a line, which also comes back for a text nobody can set
 */
float control_prose_height(const control_prose *state);

#endif
