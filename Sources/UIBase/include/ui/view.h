/**
 * @file view.h
 * @brief What a host exchanges with an interface of the kit: state and time in, parts out, a press in, an action out.
 *
 * A host is whoever shows an interface, such as an app or a web page. It works in this order:
 *
 * 1. ui_view_open() makes a view of a kind, such as a player. Everything the kit remembers about it lies in that object, so
 *    several views never disturb each other, and each may be used on a thread of its own, one call at a time.
 * 2. ui_view_update() receives the state to show and the time. ui_view_parts() then lists what is to be seen.
 * 3. The host shows the parts in their order, the first one at the back. Skip ui_view_paint() for #UI_PICTURE_NONE.
 *    Repaint when ui_part::picture, the part dimensions or the display scale changes. For motion alone, follow ui_part::course.
 * 4. The host reports what pointer, finger, keys and aids do with ui_view_press() and carries out the action it gets back. A
 *    press may change the picture without any action, such as a button that looks pressed. So every ui_view_press() is followed
 *    by ui_view_update(), with the changed state where there is one and with the same state otherwise.
 *
 * Only what has changed is drawn anew, because drawing costs time and battery. Reuse a cached image only at the same size and
 * scale. A host can skip pictures outside the visible area. A part with a new number often differs in a few pixels only, such as
 * the next second of a time. A host that keeps the former picture finds them with ui_pixels_changed():
 *
 * - With a layer for each part, it leaves a layer alone whose picture came out the same.
 * - Without layers, it composes all parts anew within the area that has changed, from back to front, because parts are
 *   translucent and lie on each other. Where a part changes its size or its place, moves, appears or vanishes, its old place and
 *   its new one both belong to that area.
 *
 * Every function accepts NULL for the view. Its description says what comes back then.
 *
 * The kit opens no file and no connection, starts no thread and reads no clock. It knows no language either: words arrive
 * translated within the state.
 */
#ifndef UI_VIEW_H
#define UI_VIEW_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <ui/geometry.h>

/** @brief Name of no part. A press that means none and a surface without a part have it. */
#define UI_PART_NONE 0U
/** @brief Number of the picture of a part that shows nothing itself and only marks a place. */
#define UI_PICTURE_NONE 0U
/** @brief Name of the action that asks a host for nothing. */
#define UI_ACTION_NONE 0U

/** @brief What a kind of interface consists of. Each module of the kit names its kinds in its own header. */
typedef struct ui_kind ui_kind;

/** @brief One interface on a surface of the host, with everything the kit remembers about it. */
typedef struct ui_view ui_view;

/** @brief Which letters of a host stand in for those of the kit. */
typedef enum {
    UI_LETTERS_TEXT, /**< @brief The plain letters of the system, for running text. The default. */
    UI_LETTERS_NAME  /**< @brief The heavy ones for large names. */
} ui_letters_face;

/** @brief One line of text in dots, as the kit asks a host for it. */
typedef struct {
    const char *text;     /**< @brief UTF-8 without a closing zero. */
    size_t length;        /**< @brief Bytes of `text`, at least 1. */
    ui_letters_face face; /**< @brief Which letters. #UI_LETTERS_TEXT by default. */
    float size;           /**< @brief Size of the font in dots, above 0. A script too tall for the grid gets a smaller one. */
    int rows;             /**< @brief Height of the grid in dots, at least 1. Ascenders and descenders lie within it. */
    int baseline; /**< @brief Number of rows above the line the letters stand on, 1 to `rows`. A script that needs more room
                       below that line may stand higher. */
} ui_letters_line;

/**
 * @brief Draws one line of text as a host does it, into a grid of dots.
 *
 * The kit asks for it where it has no dot pattern for a letter, because only a system knows every script and how its letters
 * join. The function is called during ui_view_update() and during every function that takes a ::ui_letters itself. It never keeps
 * `line` or `coverage`.
 *
 * @param host     the object of ui_letters::host
 * @param line     what to draw
 * @param columns  width of the grid in dots, and 0 for the first call, which only measures
 * @param coverage receives ui_letters_line::rows times `columns` bytes, row by row from the top. Each says how much of a dot is
 *                 covered, from 0 to 255. They are 0 before the call. It is NULL for the call that only measures
 * @return the columns the whole text needs, or 0 when the host cannot draw it
 */
typedef int ui_draw_letters(void *host, const ui_letters_line *line, int columns, uint8_t *coverage);

/**
 * @brief Tells where a text that is too long may end, because only a host knows where its letters may be parted.
 * @param host    the object of ui_letters::host
 * @param line    the text and its grid, as for ::ui_draw_letters
 * @param columns the room in dots, with that for an ellipsis behind the text
 * @return bytes of the text that fit together with an ellipsis, 0 when none does. The text ends behind a whole letter, and at
 * least its last one is always left out
 */
typedef size_t ui_fit_letters(void *host, const ui_letters_line *line, int columns);

/**
 * @brief The help of a host with letters.
 *
 * Callbacks run synchronously on the calling thread. Do not call back into the same view during a callback. Keep the host
 * object alive until ui_view_close() returns, or for the duration of a standalone call. The kit never releases it.
 */
typedef struct {
    ui_draw_letters *draw; /**< @brief Draws the letters, or NULL where a host cannot. Such letters then stay blank. */
    void *host;            /**< @brief Handed to `draw` and `fit` as it is. NULL by default. */
    ui_fit_letters *fit;   /**< @brief Tells where a text may be shortened, or NULL where nobody knows. The text then ends before
                                its first letter from the host. */
} ui_letters;

/**
 * @brief Where a part is at one moment of its course, compared with its place at rest.
 *
 * A host first resizes the part around its middle, then turns it around its middle, then moves it.
 */
typedef struct {
    double at;     /**< @brief Seconds since the start of the course. The first moment has 0, and they ascend. */
    float x;       /**< @brief Points the part has moved to the right. */
    float y;       /**< @brief Points the part has moved downwards. */
    float scale_x; /**< @brief Factor of the width around the middle of the part, 1 for its size at rest. */
    float scale_y; /**< @brief Factor of the height around the middle of the part, 1 for its size at rest. */
    float angle;   /**< @brief Turn around the middle of the part in degrees, clockwise. */
    float opacity; /**< @brief From 0, not to be seen, to 1. */
} ui_moment;

/** @brief The motion of a part. Between two moments every number changes evenly. */
typedef struct {
    const ui_moment *moments; /**< @brief The moments in their order. They stay valid until the next ui_view_update(). */
    int count;                /**< @brief Number of moments, at least 2. */
    double start; /**< @brief When the course starts, on the clock of ui_view_update(). It may lie in the past. Before it
                       the part is where the first moment puts it. */
    bool repeats; /**< @brief True when it begins again after its last moment, false when the part stays there. */
} ui_course;

/**
 * @brief What a part is for aids such as VoiceOver. A host says it with the words and means of its platform.
 *
 * Keys and aids operate every part whose role is neither #UI_AID_NONE nor #UI_AID_TEXT, whatever ui_part::touch says and whatever
 * lies in front of it.
 */
typedef enum {
    UI_AID_NONE,   /**< @brief Decoration, which aids pass over. The default. */
    UI_AID_TEXT,   /**< @brief Shows words or numbers and cannot be operated. */
    UI_AID_BUTTON, /**< @brief Does something when it is pressed. */
    UI_AID_SWITCH, /**< @brief Changes between off and on, 0 and 1 in ui_aid::value. */
    UI_AID_SLIDER, /**< @brief Has a value between ui_aid::low and ui_aid::high. */
    UI_AID_CHOICE, /**< @brief Chooses one of several things. ui_aid::value is 1 for the chosen one and 0 for the others. */
    UI_AID_FIELD,  /**< @brief Somebody writes in it. The host has a text field of the system in its place, which takes the typing
                      and tells aids the text. */
    UI_AID_LINK,   /**< @brief Leads to another place, such as a web page. */
    UI_AID_LIST    /**< @brief Holds lines, which are parts of their own. Keys move the choice from one line to another. */
} ui_aid_role;

/** @brief What an aid needs to know about a part, besides its name and its place. */
typedef struct {
    ui_aid_role role; /**< @brief What the part is. #UI_AID_NONE by default. */
    bool disabled;    /**< @brief True when it cannot be operated at present. It then takes no press but still keeps it from the
                           parts behind it. False by default. */
    float value;      /**< @brief Current value of a switch, slider or choice, 0 for every other role. */
    float low;        /**< @brief Lowest value of a slider, 0 for every other role. */
    float high;       /**< @brief Highest value of a slider, 0 for every other role. */
} ui_aid;

/**
 * @brief What pointer and finger do to a part. For keys and aids its role counts, see #ui_aid_role.
 *
 * A part that its course has made invisible lets every press through.
 */
typedef enum {
    UI_TOUCH_PASSES, /**< @brief The press goes through to what lies behind the part. The default. */
    UI_TOUCH_BLOCKS, /**< @brief The press ends here, and nothing happens. */
    UI_TOUCH_TAKES   /**< @brief The part takes the press, or blocks it as long as ui_aid::disabled is true. */
} ui_touch;

/** @brief One piece of an interface that a host shows. */
typedef struct {
    uint32_t name;    /**< @brief Which part it is, unique within a view and the same in every update. Never #UI_PART_NONE. */
    uint32_t picture; /**< @brief Changes whenever the part looks different, or #UI_PICTURE_NONE. */
    ui_rect place;    /**< @brief Where it rests on the surface. Its picture has this size. */
    const ui_course *course; /**< @brief How it moves, or NULL while it rests. Valid until the next ui_view_update(). */
    ui_touch touch;          /**< @brief What happens to a press on it. #UI_TOUCH_PASSES by default. */
    ui_aid aid;              /**< @brief What it is for aids. */
} ui_part;

/** @brief What pointer, finger, key or aid did. */
typedef enum {
    UI_PRESS_OVER,        /**< @brief A pointer moved without being pressed. */
    UI_PRESS_AWAY,        /**< @brief A pointer that was not pressed left the surface, so it is over nothing any more. */
    UI_PRESS_DOWN,        /**< @brief A pointer or finger went down. */
    UI_PRESS_MOVED,       /**< @brief It moved while it was down. */
    UI_PRESS_UP,          /**< @brief It was lifted. */
    UI_PRESS_CANCELED,    /**< @brief The system took it away, so nothing it began may happen. */
    UI_PRESS_ROLLED,      /**< @brief A trackpad or a smooth wheel turned by ui_press::turn points over the part at this place. */
    UI_PRESS_NOTCHED,     /**< @brief The same for a wheel with notches, of which ui_press::turn is the number. */
    UI_PRESS_CHOSEN,      /**< @brief A key or an aid operated the part ui_press::part. */
    UI_PRESS_RAISED,      /**< @brief A key or an aid asked the part ui_press::part for its next higher value. */
    UI_PRESS_LOWERED,     /**< @brief The same for its next lower value. */
    UI_PRESS_RAISED_FAR,  /**< @brief A key asked the part for a value a page higher. A part without pages does nothing. */
    UI_PRESS_LOWERED_FAR, /**< @brief The same for a value a page lower. */
    UI_PRESS_MOST,        /**< @brief A key asked the part for its highest value. */
    UI_PRESS_LEAST        /**< @brief The same for its lowest one. */
} ui_press_step;

/** @brief One step of what somebody does with an interface. */
typedef struct {
    ui_press_step step; /**< @brief What happened. */
    float x;            /**< @brief Where, on the surface of the view. Not read for #UI_PRESS_AWAY, a key or an aid. */
    float y;            /**< @brief The same downwards. */
    uint32_t part;      /**< @brief The part a key or an aid means. Not read for pointer and finger. */
    double time;        /**< @brief When, on the clock of ui_view_update(). */
    float turn; /**< @brief How far a wheel turned, above 0 towards the end of what it moves. Only read for #UI_PRESS_ROLLED
                     and #UI_PRESS_NOTCHED. */
} ui_press;

/** @brief What a host has to do. */
typedef struct {
    uint32_t name; /**< @brief One of the actions the module of the kind names in its header, or #UI_ACTION_NONE. */
    float value;   /**< @brief What goes with it, such as a volume. 0 where the action needs none. */
} ui_action;

/**
 * @brief Makes a view.
 * @param kind    what it shows. It has to stay as it is until the view is closed
 * @param letters copied callback table, or NULL for none. The host pointer is borrowed as described in ::ui_letters
 * @return the view, which ui_view_close() releases, or NULL when `kind` is NULL or memory runs out
 */
ui_view *ui_view_open(const ui_kind *kind, const ui_letters *letters);

/**
 * @brief Releases a view with everything it remembers. Its parts and courses are gone afterwards.
 * @param view the view, or NULL, which does nothing
 */
void ui_view_close(ui_view *view);

/**
 * @brief Arranges a view for a state and a time.
 *
 * A part that is pressed and now gone or disabled loses its press. The view then changes once more, so ui_view_next() returns
 * `time`.
 *
 * @param view  the view
 * @param state what to show, of the type the header of its kind names. It is only read during the call
 * @param time  seconds on a clock of the host that never goes back. Any zero will do, as long as it stays the same
 * @return false when `view` or `state` is NULL, `time` is no finite number or the view cannot be arranged. The parts and their
 *         pictures then stay as they were
 */
bool ui_view_update(ui_view *view, const void *state, double time);

/**
 * @brief The parts of the last successful ui_view_update().
 * @param view  the view, or NULL, which has none
 * @param count receives their number, 0 before the first update
 * @return the parts from back to front, valid until the next ui_view_update(), or NULL when there is none
 */
const ui_part *ui_view_parts(const ui_view *view, int *count);

/**
 * @brief Whether a picture has a fixed density, such as one pixel for each dot of a display.
 *
 * A host may use this scale for ui_view_paint() and enlarge the picture to ui_part::place without smoothing. Ask again
 * when ui_part::picture changes. The view and its parts remain with their owner and are left unchanged.
 *
 * @param view the view after ui_view_update(), or NULL
 * @param name name of a part of that view
 * @return pixels per point from #UI_COARSEST to #UI_FINEST, or zero to use the scale of the screen. Zero also for a
 *         missing view, an absent part or a part without a picture
 */
float ui_view_density(const ui_view *view, uint32_t name);

/**
 * @brief When a view changes without a new state, such as a clock at the next minute.
 * @param view the view, or NULL, which never changes
 * @return the time for the next ui_view_update(), or infinity when only a new state or a press changes it
 */
double ui_view_next(const ui_view *view);

/**
 * @brief Paints the picture of a part.
 * @param view   the view after ui_view_update()
 * @param name   name of the part
 * @param scale  pixels per point, #UI_COARSEST to #UI_FINEST. See ui_view_density() for pictures with a fixed scale
 * @param pixels receives premultiplied BGRA without padding, #UI_PIXEL_BYTES per pixel and aligned to them. ui_pixels_of() tells
 *               how many pixels the width and the height of ui_part::place are
 * @return false when `view` or `pixels` is NULL, the view has no such part, the part has no picture, a size is out of range or
 *         memory runs out
 */
bool ui_view_paint(const ui_view *view, uint32_t name, float scale, uint8_t *pixels);

/**
 * @brief Finds what differs between two pictures of a part, such as the one on the screen and the next one.
 *
 * Both have the same size. The function sees only the pictures, so a host itself counts the old and the new place of a part that
 * changes its size or its place, moves, appears or vanishes.
 *
 * @param before  the older picture, as ui_view_paint() wrote it, or NULL when there is none or it has another size
 * @param after   the newer one in the same size, or NULL when there is none
 * @param columns width of both in pixels
 * @param rows    height of both in pixels
 * @return the smallest area with every pixel that differs: an empty one when none does, a side is below 1 or `after` is NULL, and
 *         the whole picture when only `before` is NULL
 */
ui_pixel_area ui_pixels_changed(const uint8_t *before, const uint8_t *after, int columns, int rows);

/**
 * @brief Finds the part that would take a press. A part on its course is found where it is at that time.
 * @param view the view after ui_view_update()
 * @param x    place on the surface
 * @param y    the same downwards
 * @param time when, on the clock of ui_view_update()
 * @return the front part at this place that takes a press, or #UI_PART_NONE when there is none, a part in front of it blocks the
 *         press or `view` is NULL
 */
uint32_t ui_view_part_at(const ui_view *view, float x, float y, double time);

/**
 * @brief Reports what somebody does.
 *
 * The part a press goes down on keeps it until it is lifted or canceled, wherever it moves in the meantime. A view follows one
 * pointer or finger at a time. One that goes down while another one is down cancels the press of the other one, and the host then
 * reports nothing more of that other one, because the view would take it for the new one.
 *
 * @param view  the view after ui_view_update()
 * @param press what happened
 * @return what the host has to do, with the name #UI_ACTION_NONE where there is nothing to do or `view` or `press` is NULL
 */
ui_action ui_view_press(ui_view *view, const ui_press *press);

#endif
