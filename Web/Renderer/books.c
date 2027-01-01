/**
 * @file books.c
 * @brief Makes the books callable from JavaScript, which only passes numbers and places in memory.
 *
 * The browser describes one book with page_describe() and then paints it. The memory of all strings belongs to the browser and
 * has to stay as it is until the next description. A page has one thread, and only that one calls the renderer.
 */
#include <books/book.h>
#include <emscripten/emscripten.h>

/** @brief Most buttons on a front. */
#define MOST_BUTTONS 8

/** @brief The book all calls are about. */
static book_info book;
/** @brief Places on the front painted last. */
static book_layout layout;
/** @brief Height the buttons placed last need, in points. */
static float actions_height;
/** @brief Buttons placed last. */
static book_button buttons[MOST_BUTTONS];
/** @brief Motion computed last. */
static book_frame frames[BOOK_FRAMES];

/**
 * @brief Says which book the following calls are about.
 * @param id      permanent identifier
 * @param title   title of the podcast
 * @param text    description
 * @param note    small addition behind the title, or NULL
 * @param ground  color of the book as 0xRRGGBB
 * @param ink     color of the lettering as 0xRRGGBB
 * @param binding number of the binding, or 0 when the identifier decides
 * @param title_font number of the font of the whole title on the spine, or 0 when the binding decides
 * @param parts   the title on the spine in pieces, or NULL. They belong to the browser like the strings
 * @param part_count number of those pieces
 * @param wear    horizontal offset of the worn edges in points
 * @param english true when the spine always reads from top to bottom
 * @param live    true for larger lettering
 */
EMSCRIPTEN_KEEPALIVE void page_describe(const char *id, const char *title, const char *text, const char *note, uint32_t ground,
                                        uint32_t ink, int binding, int title_font, const book_part *parts, int part_count,
                                        float wear, bool english, bool live) {
    book = (book_info){
        .id = id,
        .title = title,
        .text = text,
        .note = note,
        .color = ground,
        .ink = ink,
        .binding = binding,
        .title_font = title_font,
        .parts = parts,
        .part_count = part_count,
        .wear = wear,
        .english = english,
        .live = live,
    };
}

/**
 * @brief How the front carries the cover.
 * @return a ::book_front
 */
EMSCRIPTEN_KEEPALIVE int page_front(void) { return (int)book_front_of(book.id); }

/**
 * @brief Paints the spine.
 * @param width  width in points
 * @param height height in points
 * @param scale  pixels per point
 * @param pixels receives premultiplied BGRA
 * @return as book_paint_spine()
 */
EMSCRIPTEN_KEEPALIVE bool page_paint_spine(float width, float height, float scale, uint8_t *pixels) {
    return book_paint_spine(&book, width, height, scale, pixels);
}

/**
 * @brief Paints the front with room for the buttons placed last. page_layout() tells afterwards what lies where.
 * @param width  width in points
 * @param height height in points
 * @param scale  pixels per point
 * @param pixels receives premultiplied BGRA
 * @return as book_paint_front()
 */
EMSCRIPTEN_KEEPALIVE bool page_paint_front(float width, float height, float scale, uint8_t *pixels) {
    return book_paint_front(&book, width, height, scale, actions_height, &layout, pixels);
}

/**
 * @brief Paints the description at the size the layout asks for.
 * @param scale  pixels per point
 * @param pixels receives premultiplied BGRA
 * @return as book_paint_text()
 */
EMSCRIPTEN_KEEPALIVE bool page_paint_text(float scale, uint8_t *pixels) {
    return book_paint_text(&book, layout.text.w, layout.text_height, scale, pixels);
}

/**
 * @brief Places on the front painted last.
 * @return the numbers of a ::book_layout, whose places `values.c` tells the page
 */
EMSCRIPTEN_KEEPALIVE const float *page_layout(void) { return &layout.text.x; }

/**
 * @brief Places the buttons of the front that is painted next.
 * @param width  width of the front in points
 * @param height height of the front in points
 * @param labels two labels per button, before and after pressing
 * @param count  number of buttons, 0 to #MOST_BUTTONS
 * @return one ::book_button after the other, or NULL when there is none or they cannot be placed
 */
EMSCRIPTEN_KEEPALIVE const float *page_place_buttons(float width, float height, const char *const *labels, int count) {
    const int placed = count <= MOST_BUTTONS ? count : 0;
    const book_row row = book_fit_buttons(&book, width, height, labels, placed, &actions_height, buttons);
    return placed > 0 && row != BOOK_ROW_FAILED ? &buttons[0].box.x : NULL;
}

/**
 * @brief Ground of a button on the front.
 * @param filled true for the button in the color of the lettering
 * @param state  a ::book_button_state
 * @return the color as 0xRRGGBB
 */
EMSCRIPTEN_KEEPALIVE uint32_t page_button_color(bool filled, int state) {
    return book_button_color(&book, filled, (book_button_state)state);
}

/**
 * @brief Computes the motion of a book from the shelf to its place in front of it.
 * @param from  the spine
 * @param to    the front
 * @param hover current vertical scale of the spine
 * @return #BOOK_FRAMES frames as ::book_frame, one after the other, or NULL as book_motion() refuses
 */
EMSCRIPTEN_KEEPALIVE const float *page_motion(const ui_rect *from, const ui_rect *to, float hover) {
    return book_motion(from, to, hover, frames) ? &frames[0].x : NULL;
}
