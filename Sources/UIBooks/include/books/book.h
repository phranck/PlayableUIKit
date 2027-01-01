/**
 * @file book.h
 * @brief Draws and moves the podcast books of the shelf, identically in the app and in the browser.
 *
 * The library computes finished pixels. A host only decodes covers, shows the images and plays the motion.
 *
 * Sizes are points, measured from the top left corner. All functions that paint accept a width and a height from 1 to
 * #UI_LONGEST points and a scale from #UI_COARSEST to #UI_FINEST pixels per point. They refuse everything else, NaN included,
 * and leave the pixels alone.
 *
 * ui_pixels_of() tells how many pixels the width and the height of a picture are. A host provides #UI_PIXEL_BYTES for each.
 *
 * Fonts, textures and the cover belong to the library as a whole, so one thread at a time uses it.
 */
#ifndef BOOKS_BOOK_H
#define BOOKS_BOOK_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <ui/geometry.h>

/** @brief Number of motion frames returned by book_motion(). */
#define BOOK_FRAMES 49
/** @brief Duration of the pull-out motion in milliseconds. */
#define BOOK_DURATION_MS 820
/** @brief Viewing distance of the perspective in points. */
#define BOOK_PERSPECTIVE 1900.0F
/** @brief Vertical growth of a spine under the pointer; its width never changes. */
#define BOOK_HOVER_SCALE 1.028F
/** @brief Duration of that growth in milliseconds. */
#define BOOK_HOVER_MS 160
/** @brief Height in points over which scrolling text runs out at both ends. */
#define BOOK_FADE 14.0F
/** @brief Height of a button in points; its ends are half circles. */
#define BOOK_BUTTON_HEIGHT 38.0F
/** @brief Size of the lettering on buttons in points, set in #BOOK_BUTTON_FONT. */
#define BOOK_BUTTON_TEXT 13.0F
/** @brief Height of a button on a compact front in points. */
#define BOOK_SMALL_BUTTON_HEIGHT 30.0F
/** @brief Height of a low button in points, see `low_buttons` of ::book_info. */
#define BOOK_LOW_BUTTON_HEIGHT 28.0F
/** @brief Height of a low button on a compact front in points. */
#define BOOK_LOW_SMALL_BUTTON_HEIGHT 26.0F
/** @brief Size of the lettering on the buttons of a compact front in points. */
#define BOOK_SMALL_BUTTON_TEXT 12.0F
/** @brief Edge length of the drawn close cross in points, whose lines end in half circles. */
#define BOOK_CROSS 10.0F
/** @brief Thickness of its lines in points. */
#define BOOK_CROSS_LINE 2.0F
/** @brief Highest number of a binding. Some numbers below it are free, see book_is_binding(). */
#define BOOK_BINDINGS 42
/** @brief Number of title fonts without a name of their own among the assets. They have the highest numbers. */
#define BOOK_MORE_TITLES 59
/** @brief Highest number of a title font. */
#define BOOK_TITLE_FONTS (32 + BOOK_MORE_TITLES)
/** @brief The most parts of a title. */
#define BOOK_PARTS 24
/** @brief Width of the narrowest book in points. It stays as it is, or every book would get another width. */
#define BOOK_NARROWEST 46
/** @brief Width of the widest book in points. It stays as it is for the same reason. */
#define BOOK_WIDEST 58
/** @brief Length of a permanent ID with its closing zero. */
#define BOOK_ID_BYTES 37
/** @brief Font of the lettering on buttons. */
#define BOOK_BUTTON_FONT BOOK_ASSET_FIGTREE

/**
 * @brief Bundled fonts and textures a host has to load once. All fonts are TrueType, all textures PNG.
 *
 * Those from #BOOK_ASSET_ITALIC up to #BOOK_ASSET_EDGE_TOP may wait until a title needs them. Without its font a title has that
 * of the binding.
 */
// NOLINTNEXTLINE(cert-int09-c,readability-enum-initial-value): one name stands for a whole row of fonts
typedef enum {
    BOOK_ASSET_SOURCE_SERIF,   /**< @brief Title font; also holds Greek and Cyrillic for all serif titles. */
    BOOK_ASSET_GELASIO,        /**< @brief Title font with serifs. */
    BOOK_ASSET_BASKERVVILLE,   /**< @brief Title font with serifs. */
    BOOK_ASSET_VOLLKORN,       /**< @brief Title font with serifs. */
    BOOK_ASSET_GARAMOND,       /**< @brief Title font with serifs. */
    BOOK_ASSET_LORA,           /**< @brief Title font with serifs. */
    BOOK_ASSET_PLAYFAIR,       /**< @brief Title font with serifs. */
    BOOK_ASSET_INTER,          /**< @brief Title font; also holds Greek and Cyrillic for all other titles. */
    BOOK_ASSET_FIGTREE,        /**< @brief Title font without serifs. */
    BOOK_ASSET_JOST,           /**< @brief Title font without serifs. */
    BOOK_ASSET_CABIN,          /**< @brief Title font without serifs. */
    BOOK_ASSET_YSABEAU,        /**< @brief Title font without serifs. */
    BOOK_ASSET_ARIMO,          /**< @brief Title font without serifs. */
    BOOK_ASSET_NUNITO,         /**< @brief Title font with round ends. */
    BOOK_ASSET_ROUNDED,        /**< @brief Title font with round ends. */
    BOOK_ASSET_JETBRAINS_MONO, /**< @brief Title font of a typewriter. */
    BOOK_ASSET_BITTER,         /**< @brief Title font with strong serifs. */
    BOOK_ASSET_COURIER_PRIME,  /**< @brief Title font of a typewriter. */
    BOOK_ASSET_INITIAL_SERIF,  /**< @brief Heavy capitals for the large initial. */
    BOOK_ASSET_INITIAL_SANS,   /**< @brief The same without serifs. */
    BOOK_ASSET_TEXT,           /**< @brief Font of the description. */
    BOOK_ASSET_TEXT_MORE,      /**< @brief Greek and Cyrillic for the description. */
    BOOK_ASSET_HAN,            /**< @brief Chinese and Japanese for everything. */
    BOOK_ASSET_HANGUL,         /**< @brief Korean for everything. */
    BOOK_ASSET_ITALIC,         /**< @brief The first font that only the title on a spine uses, see book_title_font(). */
    BOOK_ASSET_FAT_SLAB,       /**< @brief Only for the title on a spine. */
    BOOK_ASSET_POPPINS,        /**< @brief Only for the title on a spine. */
    BOOK_ASSET_ARCHIVO_BLACK,  /**< @brief Only for the title on a spine. */
    BOOK_ASSET_BARLOW_BOLD,    /**< @brief Only for the title on a spine. */
    BOOK_ASSET_BARLOW_MEDIUM,  /**< @brief Only for the title on a spine. */
    BOOK_ASSET_HUMANIST,       /**< @brief Only for the title on a spine. */
    BOOK_ASSET_HEAVY_ROUND,    /**< @brief Only for the title on a spine. */
    BOOK_ASSET_NARROW,         /**< @brief Only for the title on a spine. */
    BOOK_ASSET_BEBAS,          /**< @brief Only for the title on a spine. */
    BOOK_ASSET_PIXEL,          /**< @brief Only for the title on a spine. */
    BOOK_ASSET_BANGERS,        /**< @brief Only for the title on a spine. */
    BOOK_ASSET_FJALLA,         /**< @brief Only for the title on a spine. */
    BOOK_ASSET_CHUNKY,         /**< @brief Only for the title on a spine. */
    BOOK_ASSET_MORE_TITLES, /**< @brief The first of #BOOK_MORE_TITLES fonts in a row that are also only for the title on a spine.
                             */
    BOOK_ASSET_EDGE_TOP = BOOK_ASSET_MORE_TITLES +
        BOOK_MORE_TITLES,   /**< @brief The first texture: alpha mask of the worn top edge. */
    BOOK_ASSET_EDGE_BOTTOM, /**< @brief Alpha mask of the worn bottom edge. */
    BOOK_ASSET_WEAR_TOP,    /**< @brief Rubbed color at the top of the spine. */
    BOOK_ASSET_WEAR_BOTTOM, /**< @brief Rubbed color at the bottom of the spine. */
    BOOK_ASSET_COUNT        /**< @brief Number of assets. */
} book_asset;

/** @brief A piece of the title in the look it has on the cover. */
typedef struct {
    const char *text; /**< @brief Its letters in UTF-8. Every space of the title belongs to a part. */
    int font;       /**< @brief Number of its font, see book_title_font(). The binding decides when no font has it, such as 0. */
    uint32_t color; /**< @brief Its color as 0xRRGGBB. It becomes lighter or darker where nobody could read it. */
} book_part;

/** @brief What the podcast itself contributes to its book. Strings are UTF-8 and stay owned by the caller. */
typedef struct {
    const char *id;      /**< @brief Permanent identifier; the look of the book follows from it. */
    const char *title;   /**< @brief Title of the podcast. */
    const char *text;    /**< @brief Description printed on the front. */
    const char *creator; /**< @brief Who makes the podcast, on a line of its own above the description, or NULL. */
    uint32_t color;      /**< @brief Color of the book as 0xRRGGBB. */
    uint32_t ink;        /**< @brief Color of the lettering as 0xRRGGBB. */
    int binding;         /**< @brief Assigned number of the binding. The identifier decides when no binding has it, such as 0. */
    int title_font; /**< @brief Number of the font of the whole title on the spine, see book_title_font(). The binding decides
                       when no font has it, such as 0. */
    const book_part *parts; /**< @brief The title on the spine in pieces, which replace `title` and `title_font` there, or NULL.
                                 Together they spell the title, whose letters may differ in case only. A host ensures that. */
    int part_count;         /**< @brief Number of parts. Below 1 and above #BOOK_PARTS there are none. */
    float wear;             /**< @brief Horizontal offset of the worn edges in points. NaN and infinity count as 0. */
    bool english;           /**< @brief True for a spine that always reads from top to bottom. */
    const char *note;       /**< @brief Small addition behind the title on the spine, or NULL. */
    bool short_note; /**< @brief True for a note that may end in an ellipsis, such as the title of an episode. Another one is left
                          out where it has no room. */
    bool live;       /**< @brief True on air, for larger lettering. */
    bool strong_note; /**< @brief True for a note as strong as the title, for readers who need more contrast. */
    float controls;   /**< @brief Height at the foot of the spine that stays free for the controls of the host, in points. */
    float reserve;    /**< @brief Height above the controls that the title leaves free as well, while the note may stand there. */
    bool
        contents; /**< @brief True for a front with a compact head, and below it a glued-on sheet for the contents of the host. */
    bool compact; /**< @brief True when such a front has little room, so its head and everything in it is smaller. */
    bool low_buttons; /**< @brief True for low buttons on the front, for a host that is operated with a pointer. A finger needs
                         the usual ones. */
    uint32_t paper;   /**< @brief Color of that sheet as 0xRRGGBB. */
} book_info;

/** @brief Places on the front that a host fills with something the user can operate. book_paint_front() fills it. */
typedef struct {
    ui_rect text;      /**< @brief Window onto the description, in points. */
    float text_height; /**< @brief Full height of the description. It scrolls when this exceeds the window; above a sheet it is
                          cut there. */
    ui_rect actions;   /**< @brief Room for the buttons. */
    float centered;    /**< @brief 1 when buttons stand in the middle, otherwise 0. */
    ui_rect close;     /**< @brief Area of the close button; the cross stands in its middle. */
    ui_rect sheet;     /**< @brief The glued-on sheet, empty on a front without one. */
    float small;       /**< @brief 1 on a compact front, whose buttons are smaller, otherwise 0. */
} book_layout;

/** @brief Place of one button and of the lettering on it. A host adds no measure of its own. */
typedef struct {
    ui_rect box;     /**< @brief The button on the front, in points. */
    float text_x[2]; /**< @brief Where the lettering starts, from the left of the button, for either label. */
    float baseline;  /**< @brief Baseline of the lettering, from the top of the button. */
} book_button;

/** @brief Whether book_fit_buttons() could place the buttons. */
typedef enum {
    BOOK_ROW_FAILED,   /**< @brief Nothing was placed: an asset or a string of the book is missing, or a size is impossible. */
    BOOK_ROW_FITS,     /**< @brief All buttons lie within their room. */
    BOOK_ROW_TOO_LARGE /**< @brief The buttons were placed and need more than their room. */
} book_row;

/** @brief What the pointer does to a button. */
typedef enum {
    BOOK_BUTTON_IDLE, /**< @brief Nothing. The default. */
    BOOK_BUTTON_OVER, /**< @brief It is above the button. */
    BOOK_BUTTON_DOWN  /**< @brief It presses the button. */
} book_button_state;

/** @brief One frame of the pull-out motion. */
typedef struct {
    float x;            /**< @brief Translation of the book to the right in points. */
    float y;            /**< @brief The same downwards. */
    float z;            /**< @brief The same towards the viewer. */
    float scale_y;      /**< @brief Vertical growth left over from hovering. */
    float angle;        /**< @brief Rotation around the hinge in degrees. */
    float shade_front;  /**< @brief Darkness of the front, 0 to 1. */
    float shade_spine;  /**< @brief Darkness of the spine, 0 to 1. */
    float cast_opacity; /**< @brief Opacity of the shadow behind the book, 0 to 1. */
    float cast_x;       /**< @brief Translation of that shadow in points. */
    float cast_scale;   /**< @brief Horizontal scale of that shadow. */
} book_frame;

/** @brief How the front of a book carries its cover. The spine follows it. */
typedef enum {
    BOOK_FRONT_EDGE,     /**< @brief The cover reaches the upper edge and ends sharply. */
    BOOK_FRONT_RUNNING,  /**< @brief It runs out towards the words. */
    BOOK_FRONT_MELTING,  /**< @brief It runs out on all sides. */
    BOOK_FRONT_SOFTENED, /**< @brief The whole front is a soft copy of it. */
    BOOK_FRONT_RECESS,   /**< @brief It is let into the binding. */
    BOOK_FRONT_FRAME,    /**< @brief An embossed frame holds it. */
    BOOK_FRONTS          /**< @brief Number of fronts. */
} book_front;

/**
 * @brief Name of the file an asset comes from. A host looks for it wherever it keeps the bundled files.
 * @param asset the asset
 * @return the name with its extension, or NULL for #BOOK_ASSET_COUNT
 */
const char *book_asset_file(book_asset asset);

/**
 * @brief Loads one bundled asset. The bytes are copied.
 * @param asset which one it is
 * @param data  bytes of its file
 * @param size  number of bytes
 * @return false when the asset cannot be read
 */
bool book_load(book_asset asset, const uint8_t *data, size_t size);

/**
 * @brief Uses pixels a host has already decoded as the cover of the following calls. The pixels are copied.
 * @param pixels premultiplied BGRA without padding, or NULL for a podcast without a cover
 * @param width  width in pixels
 * @param height height in pixels
 * @return false when there is no cover afterwards
 */
bool book_use_cover(const uint8_t *pixels, int width, int height);

/**
 * @brief Permanent ID of a podcast that names none itself.
 *
 * It is the UUIDv5 the Podcasting 2.0 namespace derives from the address of the feed. Scheme and closing slashes do not count.
 * @param address address of the feed
 * @param id      receives 36 characters and a closing zero
 * @return false when the address is missing or has no content
 */
bool book_permanent_id(const char *address, char id[BOOK_ID_BYTES]);

/**
 * @brief Whether a binding has a number. The numbers of bindings that no longer exist are never given to another one.
 * @param binding any number
 * @return true when there is such a binding
 */
bool book_is_binding(int binding);

/**
 * @brief The font behind the number of a title font. Shared shelves carry these numbers, so none is ever given to another font.
 * @param number 1 to #BOOK_TITLE_FONTS
 * @return the font, or #BOOK_ASSET_COUNT when none has this number
 */
book_asset book_title_font(int number);

/**
 * @brief Whether a title font is like handwriting. Who looks for the font of a cover gives such fonts more latitude.
 * @param number 1 to #BOOK_TITLE_FONTS
 * @return false for all other fonts and for a number without one
 */
bool book_title_is_script(int number);

/**
 * @brief Whether a title font is one of the few that together resemble all kinds of lettering. Who looks for the font of a cover
 * tells with them which of its shapes are letters.
 * @param number 1 to #BOOK_TITLE_FONTS
 * @return false for all other fonts and for a number without one
 */
bool book_title_is_guide(int number);

/**
 * @brief The binding that belongs to an identifier.
 * @param id permanent identifier, or NULL
 * @return its number, or 0 for NULL
 */
int book_binding(const char *id);

/**
 * @brief Width of the spine that belongs to an identifier. A host gives the book this width wherever and in whatever state it
 * shows it.
 * @param id permanent identifier, or NULL
 * @return whole points from #BOOK_NARROWEST to #BOOK_WIDEST, and #BOOK_NARROWEST for NULL
 */
int book_width(const char *id);

/**
 * @brief Whether a book is light whatever color its cover has. It follows from the identifier alone and never changes.
 *
 * Who chooses the colors of a book uses it, the library itself does not.
 * @param id permanent identifier, or NULL
 * @return true for a light book, false for NULL
 */
bool book_prefers_light(const char *id);

/**
 * @brief The front that belongs to an identifier. It never changes.
 * @param id permanent identifier, or NULL
 * @return its front, and #BOOK_FRONT_EDGE for NULL
 */
book_front book_front_of(const char *id);

/**
 * @brief Paints a spine.
 * @param book   the book
 * @param width  width in points, 1 to #UI_LONGEST
 * @param height height in points, 1 to #UI_LONGEST
 * @param scale  pixels per point, #UI_COARSEST to #UI_FINEST
 * @param pixels receives premultiplied BGRA without padding, ui_pixels_of() the width by ui_pixels_of() the height
 * @return false when a string or an asset is missing, memory runs out or the size is out of range
 */
bool book_paint_spine(const book_info *book, float width, float height, float scale, uint8_t *pixels);

/**
 * @brief Height at the foot of a spine that title and note leave free, for decoration and controls.
 * @param book the book
 * @return the height in points
 */
float book_spine_foot(const book_info *book);

/**
 * @brief Distance from the upper edge of a spine to the lower end of its title. The note stands below that.
 * @param book   the book
 * @param width  as in book_paint_spine()
 * @param height as in book_paint_spine()
 * @return the distance in points, 0 where the spine has no title
 */
float book_spine_title_end(const book_info *book, float width, float height);

/**
 * @brief Paints a front without its description, which book_paint_text() delivers so that it can scroll.
 * @param book           the book
 * @param width          as in book_paint_spine()
 * @param height         as in book_paint_spine()
 * @param scale          as in book_paint_spine()
 * @param actions_height height of the buttons of the host below the text in points, 0 to `height`. book_fit_buttons() tells it
 * @param layout         receives the places for description and buttons, may be NULL
 * @param pixels         as in book_paint_spine()
 * @return false as in book_paint_spine(), or when `actions_height` is out of range
 */
bool book_paint_front(const book_info *book, float width, float height, float scale, float actions_height, book_layout *layout,
                      uint8_t *pixels);

/**
 * @brief Paints the whole description on a clear ground.
 * @param book   the book
 * @param width  width of the text window from the layout; without room for a description it is 0 and there is nothing to paint
 * @param height full text height from the layout; above a sheet the height of the window, whose last line then ends in an
 * ellipsis
 * @param scale  as in book_paint_spine()
 * @param pixels as in book_paint_spine()
 * @return false as in book_paint_spine()
 */
bool book_paint_text(const book_info *book, float width, float height, float scale, uint8_t *pixels);

/**
 * @brief Places the buttons of a front and tells how much height they need. A host calls it before book_paint_front(), because
 * the number of their rows follows from the binding.
 *
 * They stand in a row, and in further rows below it where the room is too narrow. Both labels of a button count, so that its size
 * stays the same when it is pressed. One with empty labels is round and has room for a sign. Round buttons that follow each other
 * stay together: where they do not all fit behind the others, all of them go into the next row.
 *
 * The places are valid even for #BOOK_ROW_TOO_LARGE: a row starts at the left edge of its room and runs over the right one,
 * further rows run over the lower one. A host then shortens the labels, places fewer buttons or paints a larger front.
 * @param book           the book
 * @param width          width of the front as in book_paint_front()
 * @param height         height of the front as in book_paint_front()
 * @param labels         two labels per button, before and after pressing
 * @param count          number of buttons, 0 for a front without any
 * @param actions_height receives the height for book_paint_front(). It has room for one row even without buttons, and is 0 for
 *                       #BOOK_ROW_FAILED
 * @param buttons        receives the places
 * @return #BOOK_ROW_TOO_LARGE when a button is wider or all rows are higher than their room, or when the front is lower than one
 *         row, so that book_paint_front() refuses it
 */
book_row book_fit_buttons(const book_info *book, float width, float height, const char *const *labels, int count,
                          float *actions_height, book_button *buttons);

/**
 * @brief Whether the lettering of a book reads without effort, as WCAG and the eye judge it.
 *
 * Who chooses the colors of a book uses it. Everything printed on a book in such colors is readable, its buttons included.
 * @param ink    color of the lettering as 0xRRGGBB
 * @param ground color of the book as 0xRRGGBB
 * @return true for a contrast of at least 4.5 and enough of a difference in lightness. Both colors may change places
 */
bool book_reads_well(uint32_t ink, uint32_t ground);

/**
 * @brief Ground of a button on the front. The lettering on it reads well wherever that of the book does.
 * @param book   the book
 * @param filled true for a button in the color of the lettering, false for one with a hint of it
 * @param state  what the pointer does to it
 * @return the color as 0xRRGGBB
 */
uint32_t book_button_color(const book_info *book, bool filled, book_button_state state);

/**
 * @brief Computes the motion from the place in the shelf to the place in front of it.
 * @param from   spine in the shelf
 * @param to     front in its final place
 * @param hover  current vertical scale of the spine
 * @param frames receives #BOOK_FRAMES evenly spaced frames
 * @return false when a value is NaN or infinite or a size is not above 0; the frames stay as they are
 */
bool book_motion(const ui_rect *from, const ui_rect *to, float hover, book_frame *frames);

#endif
