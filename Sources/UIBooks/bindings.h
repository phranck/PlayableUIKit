/**
 * @file bindings.h
 * @brief The bindings: their decoration and the arrangement of their fronts.
 */
#ifndef BOOK_BINDINGS_H
#define BOOK_BINDINGS_H

#include "assets.h"
#include "rules.h"

/** @brief Width of the fold of a front in points. Words and buttons start behind it; the cover may cross it. */
#define BOOK_FOLD 34.0F
/** @brief Fronts up to this height show no description and a smaller cross. */
#define BOOK_SMALL_FRONT 430.0F
/** @brief Most lines of a description; far more than any podcast needs. */
#define BOOK_TEXT_LINES 150
/** @brief Width of the area a drawn binding is laid out on. */
#define BOOK_DRAWING_WIDTH 60.0F
/** @brief Height of that area. */
#define BOOK_DRAWING_HEIGHT 480.0F

/** @brief Where everything on a front stands, in points. book_arrange() fills it. */
typedef struct {
    ui_rect area;    /**< @brief Room for the words. */
    ui_rect picture; /**< @brief Box of the cover with its embossing, empty without one. */
    ui_rect title;   /**< @brief Box of the title. */
    float size;      /**< @brief Size of the title. */
    int title_lines; /**< @brief Most lines the title may take. */
    ui_rect text;    /**< @brief Window onto the description. */
    float text_full; /**< @brief Whole height of the description, 0 where a front is too small for it. */
    ui_rect actions; /**< @brief Room for the buttons. */
    ui_rect sheet;   /**< @brief Sheet for the contents, empty on a front without one. */
} book_arrangement;

/**
 * @brief Lays the structure of a material over the whole target.
 * @param target   the target
 * @param material the material
 * @param pale     true for a light book, which gets thinner shadows
 */
void book_paint_grain(ui_target *target, book_material material, bool pale);

/**
 * @brief Covers the whole target with coarse linen.
 * @param target the target
 * @param pale   true for a light book, which gets thinner shadows
 */
void book_paint_linen(ui_target *target, bool pale);

/**
 * @brief Paints what lies below lettering and picture of a spine.
 * @param target the spine
 * @param design the book
 */
void book_paint_ground(ui_target *target, const book_design *design);

/**
 * @brief Paints the ground of the drawn bindings, those from #BOOK_BINDING_FILM_STRIP on.
 * @param target the spine
 * @param design the book
 */
void book_paint_drawing(ui_target *target, const book_design *design);

/**
 * @brief Color a spine has behind its title, below the thin decoration.
 * @param design the book
 * @return the color of the book, or that of the darker back of #BOOK_BINDING_HALF_LINEN
 */
ui_color book_spine_ground(const book_design *design);

/**
 * @brief The strongest of the broad fields a title can run across.
 * @param design the book
 * @param field  receives its color, and stays as it is for a binding without such fields
 * @return true for #BOOK_BINDING_COLOR_FIELDS, whose fields have the ink of the book in them
 */
bool book_spine_field(const book_design *design, ui_color *field);

/**
 * @brief Height of the decoration at the foot of the spine.
 * @param design the book
 * @return the height in points, 0 where lettering may stand on the decoration
 */
float book_foot_height(const book_design *design);

/**
 * @brief Where the title on a spine can start at the earliest, below the cover.
 * @param width width of the spine in points
 * @return the distance from the upper edge in points
 */
float book_spine_head(float width);

/**
 * @brief Paints the cover at the head of a spine.
 * @param target the spine
 * @param design the book
 */
void book_paint_spine_cover(ui_target *target, const book_design *design);

/**
 * @brief Whether an embossing holds the cover.
 * @param design the book
 * @return true for a recess or a frame, false for a cover that runs out or ends sharply
 */
bool book_is_embossed(const book_design *design);

/**
 * @brief Paints the cover onto its place on a front.
 * @param target the front
 * @param design the book
 * @param rect   the place, with the embossing
 */
void book_paint_front_cover(ui_target *target, const book_design *design, ui_rect rect);

/**
 * @brief Lettering of the description.
 * @param design the book
 * @return the lettering
 */
ui_lettering book_text_lettering(const book_design *design);

/**
 * @brief Line height of the description.
 * @param design the book
 * @return the height in points
 */
float book_text_leading(const book_design *design);

/**
 * @brief Makes a color as strong as it has to be over another one, so that both read well together.
 * @param color    the color
 * @param against  the one below it, or above it
 * @param strength the opacity to begin with, 0 to 1
 * @param contrast a contrast both need beyond that, 1 for none
 * @return the color with an opacity, opaque where less is not enough
 */
ui_color book_strong_enough(ui_color color, ui_color against, float strength, float contrast);

/**
 * @brief Color of the description, a little weaker than the title where it stays legible.
 * @param design the book
 * @return the color of the lettering with an opacity
 */
ui_color book_text_color(const book_design *design);

/**
 * @brief Whether the words of the front stand in the middle.
 * @param design the book
 * @return true for the middle, false for the left edge
 */
bool book_is_centered(const book_design *design);

/**
 * @brief Whether head, text and buttons of a front are smaller than usual.
 * @param design the book
 * @return true for the smaller ones
 */
bool book_is_compact(const book_design *design);

/**
 * @brief Sizes title and cover until every word stays whole and everything fits onto the front.
 * @param design  the book
 * @param width   width of the front in points
 * @param height  height of the front in points
 * @param actions height of the buttons in points
 * @return where everything stands
 */
book_arrangement book_arrange(const book_design *design, float width, float height, float actions);

/**
 * @brief Paints cover and title of a front.
 * @param target      the front
 * @param design      the book
 * @param arrangement where everything stands
 */
void book_paint_words_and_picture(ui_target *target, const book_design *design, const book_arrangement *arrangement);

/**
 * @brief Glues the sheet for the contents onto a front that has one. It lies above the light of the front.
 * @param target      the front
 * @param design      the book
 * @param arrangement where everything stands
 */
void book_paint_sheet(ui_target *target, const book_design *design, const book_arrangement *arrangement);

/**
 * @brief Area of the close button.
 * @param design the book
 * @param width  width of the front in points
 * @param height height of the front in points
 * @return the area
 */
ui_rect book_close_area(const book_design *design, float width, float height);

#endif
