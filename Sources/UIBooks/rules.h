/**
 * @file rules.h
 * @brief What makes every book unique: its binding, its font and its measures, all taken from its permanent identifier.
 */
#ifndef BOOK_RULES_H
#define BOOK_RULES_H

#include <books/book.h>
#include <kit/draw.h>

/** @brief The bindings. Their numbers stay the same forever, so those of bindings that no longer exist stay free. */
typedef enum {
    BOOK_BINDING_LINEN = 1,             /**< @brief Linen with a printed border. */
    BOOK_BINDING_HALF_LINEN = 2,        /**< @brief A back of linen. */
    BOOK_BINDING_LEATHER = 3,           /**< @brief Leather with raised bands. */
    BOOK_BINDING_TITLE_PLATE = 4,       /**< @brief Linen with the title on a plate. */
    BOOK_BINDING_COLOR_FIELDS = 5,      /**< @brief Broad slanted fields. */
    BOOK_BINDING_PAPER_BAND = 6,        /**< @brief A paper band at the foot. */
    BOOK_BINDING_CIRCLES = 7,           /**< @brief Circles and rings. */
    BOOK_BINDING_STRIPES = 8,           /**< @brief Slanted stripes. */
    BOOK_BINDING_WRAPAROUND = 10,       /**< @brief A part of the cover runs around the spine. */
    BOOK_BINDING_ORNAMENTAL_FRAME = 11, /**< @brief A border of ornaments. */
    BOOK_BINDING_NOTEBOOK = 12,         /**< @brief A notebook held by an elastic band. */
    BOOK_BINDING_INITIAL = 13,          /**< @brief The first letter of the title, large. */
    BOOK_BINDING_VOICE = 15,            /**< @brief The curve of a voice, along the spine. */
    BOOK_BINDING_LEATHER_CORNERS = 16,  /**< @brief Leather at the ends of the spine. */
    BOOK_BINDING_RAYS = 19,             /**< @brief Rays of a sun. */
    BOOK_BINDING_PINSTRIPES = 20,       /**< @brief Stripes along the book. */
    BOOK_BINDING_FILM_STRIP = 21,       /**< @brief book_draw_film_strip(), the first of the drawn ones. */
    BOOK_BINDING_STAVES = 22,           /**< @brief book_draw_staves(). */
    BOOK_BINDING_BLUEPRINT = 23,        /**< @brief book_draw_blueprint(). */
    BOOK_BINDING_CONTOURS = 24,         /**< @brief book_draw_contours(). */
    BOOK_BINDING_STAR_CHART = 25,       /**< @brief book_draw_star_chart(). */
    BOOK_BINDING_NEWSPAPER = 26,        /**< @brief book_draw_newspaper(). */
    BOOK_BINDING_CIRCUIT = 27,          /**< @brief book_draw_circuit(). */
    BOOK_BINDING_ART_DECO = 29,         /**< @brief book_draw_art_deco(). */
    BOOK_BINDING_PLAYING_FIELD = 32,    /**< @brief book_draw_playing_field(). */
    BOOK_BINDING_RACING_STRIPES = 33,   /**< @brief book_draw_racing_stripes(). */
    BOOK_BINDING_VINES = 34,            /**< @brief book_draw_vines(). */
    BOOK_BINDING_THREAD_SEWN = 36,      /**< @brief book_draw_thread_sewn(). */
    BOOK_BINDING_MOUNTAINS = 38,        /**< @brief book_draw_mountains(). */
    BOOK_BINDING_FILE_FOLDER = 39,      /**< @brief book_draw_file_folder(). */
    BOOK_BINDING_SKYLINE = 40,          /**< @brief book_draw_skyline(). */
    BOOK_BINDING_AIRMAIL = 41,          /**< @brief book_draw_airmail(). */
    BOOK_BINDING_CONFETTI = 42          /**< @brief book_draw_confetti(). */
} book_binding_name;

/** @brief Surface structure of the binding material. */
typedef enum {
    BOOK_MATERIAL_PLAIN,     /**< @brief Smooth. */
    BOOK_MATERIAL_PLAIN_TOO, /**< @brief Smooth as well, so that two of five books are. */
    BOOK_MATERIAL_WOVEN,     /**< @brief Fine threads in both directions. */
    BOOK_MATERIAL_RIBBED,    /**< @brief Threads across the book. */
    BOOK_MATERIAL_GRAINED,   /**< @brief Small dents and bumps. */
    BOOK_MATERIALS           /**< @brief Number of materials. */
} book_material;

/** @brief Longest title in bytes. More would never fit onto a book. */
#define BOOK_TITLE_BYTES 800
/** @brief Longest description in bytes, together with the creator. */
#define BOOK_TEXT_BYTES 12000
/** @brief The most measures a binding has. */
#define BOOK_MEASURES 5

/** @brief Everything one book needs while it is painted. book_describe() fills it. */
typedef struct {
    const book_info *info;        /**< @brief What the host said about it. */
    char title[BOOK_TITLE_BYTES]; /**< @brief Title without characters nobody can draw. */
    char text[BOOK_TEXT_BYTES];   /**< @brief Description, cleaned alike, below the creator, whose line ends with a line feed. */
    int binding;                  /**< @brief One of #book_binding_name. */
    book_front front;             /**< @brief How front and spine carry the cover. */
    book_asset face;              /**< @brief Font of the title. */
    float size;                   /**< @brief Size of the title in points. */
    float spacing;                /**< @brief Additional room between its characters in points. */
    float title_top;              /**< @brief Upper end of the title on a spine without a cover, in points. */
    book_material material;       /**< @brief Structure of its surface. */
    float measures[BOOK_MEASURES + 1]; /**< @brief Measures of the binding, counted from 1 as in the table of rules.c. */
    ui_color ground;                   /**< @brief Color of the book. */
    ui_color ink;                      /**< @brief Color of the lettering. */
    uint32_t label;                    /**< @brief Color of the paper the title stands on, else that of the book, as 0xRRGGBB. */
    uint32_t label_ink;                /**< @brief Color of the title on it, else that of the lettering, as 0xRRGGBB. */
    ui_color faint; /**< @brief Weakest color of the patterns. A light book has them in a deep tone of its own color. */
    ui_color soft;  /**< @brief The same color, stronger. */
    ui_color foil;  /**< @brief The same color, almost opaque. */
    bool pale;      /**< @brief True for a light book. */
} book_design;

/**
 * @brief Fixed number for a property of a book. It is the same on every device and forever.
 * @param id   permanent identifier of the book
 * @param name name of the property
 * @return any 32 bits
 */
uint32_t book_number(const char *id, const char *name);

/**
 * @brief Number of the binding of a book.
 * @param book the book
 * @return the assigned one, otherwise the one its identifier leads to
 */
int book_binding_of(const book_info *book);

/**
 * @brief Collects everything that follows from the identifier.
 * @param book the book
 * @return its design. Title and description are empty
 */
book_design book_describe(const book_info *book);

/**
 * @brief Direction of the lettering on the spine.
 * @param book the book
 * @return true when it reads from bottom to top
 */
bool book_reads_up(const book_info *book);

#endif
