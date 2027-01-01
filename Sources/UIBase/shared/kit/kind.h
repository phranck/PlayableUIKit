/**
 * @file kind.h
 * @brief How a module of the kit describes a kind of interface. Hosts only see it by its name, through `ui/view.h`.
 */
#ifndef KIT_KIND_H
#define KIT_KIND_H

#include <kit/draw.h>
#include <ui/view.h>

/** @brief What a kind reports after it arranged its parts. */
typedef struct {
    int count;   /**< @brief Number of parts written, 0 to ui_kind::most_parts, or #UI_ARRANGED_NOT. */
    double next; /**< @brief When the view changes by itself, as ui_view_next() returns it. */
} ui_arranged;

/** @brief Value of ui_arranged::count when the parts could not be arranged. */
#define UI_ARRANGED_NOT (-1)

/**
 * @brief Whether a side of something can be painted together with what lies around it.
 * @param side the length a host gives, in points
 * @param room points around it at each end
 * @return false for one that is no number, not above 0 or too long
 */
static inline bool ui_side_fits(float side, float room) { return side > 0.0F && side <= UI_LONGEST - 2.0F * room; }

/**
 * @brief Whether a length may be 0, such as the radius of a corner.
 * @param length the length a host gives, in points
 * @return false for one that is no number, below 0 or too long
 */
static inline bool ui_length_fits(float length) { return length >= 0.0F && length <= UI_LONGEST; }

/** @brief A kind of interface. All functions get the memory of one view, which is 0 throughout before the first call. */
struct ui_kind {
    size_t memory;  /**< @brief Bytes a view of this kind remembers, 0 for none. */
    int most_parts; /**< @brief The most parts it ever shows, at least 1. */

    /**
     * @brief Whether a state can be shown. A view asks before anything in its memory changes, because the parts of the last state
     * are painted from it again when the new one is refused.
     * @param state the state of the host, never NULL
     * @return false when a number of it is out of range or something it needs is missing
     */
    bool (*fits)(const void *state);

    /**
     * @brief Arranges the parts.
     * @param memory  what the view remembers. Courses may lie in it
     * @param state   the state of the host, which `fits` accepted
     * @param time    the time of the host in seconds
     * @param letters help of the host with letters. Only this function may ask for it
     * @param parts   receives the parts from back to front, room for ui_kind::most_parts of them, all 0 before the call
     * @return the number of parts and the time of the next change, or #UI_ARRANGED_NOT when memory runs out
     */
    ui_arranged (*arrange)(void *memory, const void *state, double time, const ui_letters *letters, ui_part *parts);

    /**
     * @brief Paints one part.
     * @param memory what the view remembers
     * @param part   the part, as `arrange` wrote it
     * @param target a clear picture in the size of the part
     */
    void (*paint)(const void *memory, const ui_part *part, ui_target *target);

    /**
     * @brief Answers a press. NULL for a kind nobody can operate.
     * @param memory what the view remembers
     * @param part   the part the press belongs to, or NULL for a pointer over none and for #UI_PRESS_AWAY
     * @param press  what happened. #UI_PRESS_CANCELED also comes when the part is gone or disabled, or another press begins. Its
     *               place is then that of the last press, `part` is what `arrange` wrote before the present state, so its course
     *               must not be read any more, and the action is not carried out
     * @return the action for the host
     */
    ui_action (*press)(void *memory, const ui_part *part, const ui_press *press);

    /**
     * @brief Releases what the memory refers to, but not the memory itself. NULL where it refers to nothing.
     * @param memory what the view remembers
     */
    void (*close)(void *memory);

    /**
     * @brief Optional scale of a picture. NULL where every part uses the scale of the screen.
     * @param memory what the view remembers
     * @param name part number, which may be absent from the current state
     * @return its pixels per point, zero for an absent part or one without a fixed density
     */
    float (*density)(const void *memory, uint32_t name);
};

/**
 * @brief Paints a part of a view into a picture that is open already, for a component the view is a member of.
 * @param view   the view after ui_view_update()
 * @param name   name of one of its parts that has a picture
 * @param target a clear picture in the size of the part
 */
void ui_view_paint_on(const ui_view *view, uint32_t name, ui_target *target);

/**
 * @brief A moment between two others. All of its numbers but the time lie as far on the way as asked.
 * @param from  the moment at 0
 * @param to    the moment at 1
 * @param share how far it is from the first one, 0 to 1
 * @return the moment, with the time 0
 */
ui_moment ui_moment_between(const ui_moment *from, const ui_moment *to, float share);

/**
 * @brief Where a course has got to.
 * @param course the course
 * @param time   the time, on the clock of ui_course::start
 * @return the moment at that time
 */
ui_moment ui_course_at(const ui_course *course, double time);

/**
 * @brief The next value of ui_part::picture.
 * @param last    the last one, or #UI_PICTURE_NONE before the first picture
 * @param changed true when the part looks different now
 * @return the number, never #UI_PICTURE_NONE
 */
uint32_t ui_picture_number(uint32_t last, bool changed);

/** @brief A grid of dots with letters of the host. */
typedef struct {
    uint8_t *coverage; /**< @brief How much of each dot is covered, 0 to 255, row by row. NULL for an empty grid. */
    int columns;       /**< @brief Width in dots. */
    int rows;          /**< @brief Height in dots. */
} ui_dots;

/** @brief The widest grid ui_dots_open() accepts, in dots. A text that is wider has to be shortened first. */
#define UI_DOTS_WIDEST 16384

/**
 * @brief Asks the host to draw letters the kit has no dot pattern for.
 * @param dots    receives the grid, which ui_dots_close() releases. It is empty after a failure
 * @param letters help of the host
 * @param line    the text and how it stands in the grid
 * @return false when the host cannot draw the text, it is empty or wider than #UI_DOTS_WIDEST, its size is not above 0,
 *         the line does not fit into its grid, or memory runs out
 */
bool ui_dots_open(ui_dots *dots, const ui_letters *letters, const ui_letters_line *line);

/**
 * @brief Releases a grid and leaves it empty.
 * @param dots the grid, which may be empty already
 */
void ui_dots_close(ui_dots *dots);

#endif
