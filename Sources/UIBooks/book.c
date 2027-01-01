/**
 * @file book.c
 * @brief Puts the parts of a book together: material, decoration, lettering, picture, light and wear.
 */
#include "bindings.h"
#include "buttons.h"
#include <float.h>
#include <math.h>
#include <string.h>

/** @brief Size of the note behind the title. */
#define NOTE_SIZE 14.5F
/** @brief Distance of the note from the title. */
#define NOTE_GAP 16.0F
/** @brief The least that has to be left for a note that may be shortened, as a multiple of its size. */
#define NOTE_LEAST 5.0F
/** @brief The smallest a title in fonts of its own becomes, as a share of its usual size. */
#define TITLE_SHRINK 0.72F
/** @brief The largest it becomes, as a share of its usual size. */
#define TITLE_GROW 1.5F
/** @brief The same on a label, which is only a little wider than a title of the usual size. */
#define LABEL_GROW 1.2F
/** @brief Greatest height of its capitals as a share of the width of the spine. */
#define TITLE_HIGH 0.42F
/** @brief How much of its room it takes. A little less than all, or rounding could cut the last letter. */
#define TITLE_FILL 0.999F
/** @brief How strong the note is where the colors of the book allow it. */
#define NOTE_STRENGTH 0.82F
/** @brief The least contrast of a part of the title to a field below it, as a share of the contrast the ink of the book has. */
#define FIELD_CONTRAST 0.67F
/** @brief Longest note in bytes. */
#define NOTE_BYTES 200
/** @brief Size of the title of a live book. */
#define LIVE_SIZE 27.0F
/** @brief Height the spines were designed for. */
#define DESIGNED_HEIGHT 560.0F
/** @brief Room between a drawing and the title. */
#define TITLE_GAP 4.0F

/**
 * @brief Collects everything about a book, its words included.
 * @param book the book, which book_is_ready() accepts
 * @return its design
 */
static book_design prepare(const book_info *book) {
    book_design design = book_describe(book);
    ui_text_clean(book_asset_font(design.face), book->title, design.title, sizeof design.title);
    size_t used = 0U;
    if (book->creator != NULL) {
        // One byte stays free for the line feed
        ui_text_clean(book_asset_font(BOOK_ASSET_TEXT), book->creator, design.text, sizeof design.text / 2U);
        used = strlen(design.text);
    }
    if (used > 0U) {
        design.text[used++] = '\n';
    }
    ui_text_clean(book_asset_font(BOOK_ASSET_TEXT), book->text, &design.text[used], sizeof design.text - used);
    if (used > 0U && design.text[used] == '\0') {
        design.text[used - 1U] = '\0';
    }
    return design;
}

/**
 * @brief Removes what is broken out of the upper and lower edge.
 * @param target spine or front
 * @param wear   horizontal offset of the breaks in points
 */
static void break_edges(ui_target *target, float wear) {
    ui_picture_strip(target, book_asset_picture(BOOK_ASSET_EDGE_TOP), wear, 360.0F, 8.0F, false, true);
    ui_picture_strip(target, book_asset_picture(BOOK_ASSET_EDGE_BOTTOM), wear * 1.7F, 360.0F, 8.0F, true, true);
}

/**
 * @brief How far down a drawing would hide the title.
 * @param design the book
 * @return the height in points of the area #BOOK_DRAWING_HEIGHT, or 0
 */
static float drawing_end(const book_design *design) {
    switch (design->binding) {
    case BOOK_BINDING_NEWSPAPER:
        return 30.0F;
    case BOOK_BINDING_RACING_STRIPES:
        return 50.0F;
    case BOOK_BINDING_FILE_FOLDER:
        return 35.0F;
    default:
        return 0.0F;
    }
}

/**
 * @brief Upper end of the title. Drawings grow with the height of the spine, so above #DESIGNED_HEIGHT the title
 * moves out of the way of those that would hide it.
 * @param design the book
 * @param width  width of the spine
 * @param height height of the spine
 * @return the distance from the upper edge in points
 */
static float title_top(const book_design *design, float width, float height) {
    const float usual = fmaxf(design->title_top, book_spine_head(width));
    return height > DESIGNED_HEIGHT ? fmaxf(usual, drawing_end(design) * height / BOOK_DRAWING_HEIGHT + TITLE_GAP) : usual;
}

/**
 * @brief What title and note leave free at the foot. The controls of the host may stand on the decoration.
 * @param design the book
 * @return the height in points
 */
static float spine_foot(const book_design *design) { return fmaxf(book_foot_height(design), design->info->controls); }

/** @brief A piece of the title as it stands on the spine. */
typedef struct {
    ui_lettering lettering; /**< @brief Its font and size. */
    ui_color color;         /**< @brief Its color. */
    const char *text;       /**< @brief Its letters in the `letters` of the plan. */
    float room;             /**< @brief Greatest length. What is longer ends in an ellipsis. */
    float length;           /**< @brief Its length. */
} title_run;

/** @brief Where title and note stand on a spine, and what fits of them. */
typedef struct {
    ui_lettering usual;                          /**< @brief Lettering of the title in the font of the binding. */
    char letters[BOOK_TITLE_BYTES + BOOK_PARTS]; /**< @brief The texts of all runs, each with a closing zero. */
    title_run runs[BOOK_PARTS];                  /**< @brief The title in pieces. */
    int run_count;                               /**< @brief Number of runs that are shown. */
    ui_lettering note;                           /**< @brief Lettering of the note. */
    float size;            /**< @brief Size of the title in the font of the binding, which the label goes by. */
    char text[NOTE_BYTES]; /**< @brief The note, empty where it has no room. */
    float top;             /**< @brief Upper end of everything. */
    float around;          /**< @brief Margin of the label, 0 without one. */
    float room;            /**< @brief Greatest length of the title. */
    float title_length;    /**< @brief Length of the title. */
    float note_length;     /**< @brief Length of the note. */
    float length;          /**< @brief Length of both with the gap between them. */
} title_plan;

/**
 * @brief How far the label of the title reaches beyond it.
 * @param design the book
 * @return the margin in points, above 0 for a plate and for thread sewing, 0 where the title has no label
 */
static float label_margin(const book_design *design) {
    switch (design->binding) {
    case BOOK_BINDING_TITLE_PLATE:
        return design->measures[3];
    case BOOK_BINDING_THREAD_SEWN:
        return 9.0F;
    default:
        return 0.0F;
    }
}

/**
 * @brief Whether a binding has the title on a label.
 * @param design the book
 * @return true when it has
 */
static bool has_label(const book_design *design) { return label_margin(design) > 0.0F; }

/**
 * @brief Color of the title on a spine.
 * @param design the book
 * @return the color, on a label that of the label
 */
static ui_color title_ink(const book_design *design) {
    return has_label(design) ? ui_color_rgb(design->label_ink, 1.0F) : design->ink;
}

/**
 * @brief Color behind the title on a spine.
 * @param design the book
 * @return the color, that of the label where there is one
 */
static ui_color title_ground(const book_design *design) {
    return has_label(design) ? ui_color_rgb(design->label, 1.0F) : book_spine_ground(design);
}

/**
 * @brief Lettering of a part of the title, before it is known how much room there is.
 * @param plan   the plan, with the usual lettering
 * @param number number of the font of the part
 * @return its own font, or that of the binding when no loaded one has this number
 */
static ui_lettering part_lettering(const title_plan *plan, int number) {
    const book_asset asset = book_title_font(number);
    const ui_font *font = asset != BOOK_ASSET_COUNT ? book_asset_font(asset) : NULL;
    if (font == NULL || font == plan->usual.face) {
        return plan->usual;
    }
    ui_lettering lettering = ui_lettering_instead(font, &plan->usual);
    // The spacing of a binding suits its own font only
    lettering.spacing = 0.0F;
    return lettering;
}

/**
 * @brief Color of a part of the title.
 * @param design the book
 * @param color  its color on the cover as 0xRRGGBB
 * @return that color, as light or as dark as it has to be, or that of the whole title when nothing would be left of it or when it
 * would get lost on a field below the title
 */
static ui_color part_color(const book_design *design, uint32_t color) {
    const ui_color usual = title_ink(design);
    ui_color own = ui_color_rgb(color, 1.0F);
    ui_color field = usual;
    bool ok = ui_color_make_readable(&own, title_ground(design));
    if (ok && book_spine_field(design, &field)) {
        ok = ui_color_contrast(own, field) >= FIELD_CONTRAST * ui_color_contrast(usual, field);
    }
    return ok ? own : usual;
}

/**
 * @brief Whether a host gave the title in parts.
 * @param info what the host said about the book
 * @return true when there is a possible number of them and each has a text
 */
static bool has_parts(const book_info *info) {
    bool ok = info->parts != NULL && info->part_count > 0 && info->part_count <= BOOK_PARTS;
    for (int index = 0; ok && index < info->part_count; index++) {
        ok = info->parts[index].text != NULL;
    }
    return ok;
}

/**
 * @brief Collects the pieces of the title with their fonts and colors.
 * @param plan   the plan, with the usual lettering. It receives the runs without their room
 * @param design the book
 */
static void collect_runs(title_plan *plan, const book_design *design) {
    plan->run_count = 0;
    if (!has_parts(design->info)) {
        memcpy(plan->letters, design->title, strlen(design->title) + 1U);
        plan->runs[plan->run_count++] = (title_run){
            .lettering = part_lettering(plan, design->info->title_font), .color = title_ink(design), .text = plan->letters};
        return;
    }
    size_t used = 0U;
    bool gap = false;
    for (int index = 0; index < design->info->part_count; index++) {
        const book_part *part = &design->info->parts[index];
        const size_t length = strlen(part->text);
        char *text = &plan->letters[used];
        // The space between two words belongs to the second one, so that an ellipsis can take its place
        gap = plan->run_count > 0 && (gap || part->text[0] == ' ');
        const size_t before = gap ? 1U : 0U;
        if (sizeof plan->letters - used < before + 2U) {
            return;
        }
        text[0] = ' ';
        ui_text_clean(plan->usual.face, part->text, &text[before], sizeof plan->letters - used - before);
        if (text[before] != '\0') {
            plan->runs[plan->run_count++] = (title_run){
                .lettering = part_lettering(plan, part->font), .color = part_color(design, part->color), .text = text};
            used += strlen(text) + 1U;
            gap = false;
        }
        gap = gap || (length > 0U && part->text[length - 1U] == ' ');
    }
}

/**
 * @brief Length of all runs.
 * @param plan  the plan with its runs
 * @param usual true for the length they would have in the font of the binding
 * @return the length in points
 */
static float runs_length(const title_plan *plan, bool usual) {
    float length = 0.0F;
    for (int index = 0; index < plan->run_count; index++) {
        const title_run *run = &plan->runs[index];
        length += ui_text_width(usual ? &plan->usual : &run->lettering, run->text, strlen(run->text));
    }
    return length;
}

/**
 * @brief Sizes the title. In fonts of its own it becomes smaller where it is too long, and larger where they are narrower than
 * that of the binding. It has the font of the binding where more of it can be read that way, and keeps its colors even then.
 * @param plan   the plan with its runs
 * @param design the book
 * @param width  width of the spine
 */
static void size_runs(title_plan *plan, const book_design *design, float width) {
    const float own = runs_length(plan, false);
    const float usual = runs_length(plan, true);
    const float most =
        has_label(design) ? LABEL_GROW : fmaxf(1.0F, fminf(TITLE_GROW, TITLE_HIGH * width / ui_text_capital(&plan->usual)));
    const float factor = fmaxf(TITLE_SHRINK, fminf(most, fminf(TITLE_FILL * plan->room, fmaxf(usual, own)) / own));
    const bool fits = own * factor <= fmaxf(plan->room, usual);
    bool plain = true;
    for (int index = 0; index < plan->run_count; index++) {
        plain = plain && plan->runs[index].lettering.face == plan->usual.face;
    }
    for (int index = 0; !plain && index < plan->run_count; index++) {
        ui_lettering *lettering = &plan->runs[index].lettering;
        if (fits) {
            lettering->size *= factor;
            lettering->spacing *= factor;
        } else {
            *lettering = plan->usual;
        }
    }
}

/**
 * @brief Gives every run its room and leaves out what does not fit any more. The last one shown ends in an ellipsis then.
 * @param plan the plan with its runs. It receives the length of the title
 */
static void cut_runs(title_plan *plan) {
    const bool whole = runs_length(plan, false) <= plan->room;
    float left = plan->room;
    plan->title_length = 0.0F;
    for (int index = 0; index < plan->run_count; index++) {
        title_run *run = &plan->runs[index];
        const float length = ui_text_width(&run->lettering, run->text, strlen(run->text));
        // Without any room the width is that of the ellipsis, which the next run needs at least
        const float dots = index + 1 < plan->run_count ? ui_text_line_width(&plan->runs[index + 1].lettering, "", -1.0F) : 0.0F;
        run->room = FLT_MAX;
        if (!whole && length + dots > left) {
            // Less than its length, or it would be shown without an ellipsis
            run->room = fminf(left, TITLE_FILL * length);
            plan->run_count = index + 1;
        }
        run->length = ui_text_line_width(&run->lettering, run->text, run->room);
        plan->title_length += run->length;
        left -= run->length;
    }
}

/**
 * @brief Measures the lettering of a spine.
 * @param plan   receives where title and note stand
 * @param design the book
 * @param width  width of the spine
 * @param height height of the spine
 * @return false where nothing fits
 */
static bool plan_title(title_plan *plan, const book_design *design, float width, float height) {
    const float size = fminf(design->info->live ? LIVE_SIZE : design->size, 0.66F * width);
    plan->around = label_margin(design);
    plan->top = title_top(design, width, height);
    plan->room = height - 16.0F - plan->top - spine_foot(design) - design->info->reserve - 2.0F * plan->around;
    plan->usual = ui_lettering_of(book_asset_font(design->face), size, design->spacing);
    if (plan->room < size || design->title[0] == '\0') {
        return false;
    }
    plan->size = size;
    collect_runs(plan, design);
    if (plan->run_count == 0) {
        return false;
    }
    size_runs(plan, design, width);
    cut_runs(plan);
    plan->note = ui_lettering_of(book_asset_font(design->binding == BOOK_BINDING_LEATHER ? design->face : BOOK_ASSET_TEXT),
                                 fminf(NOTE_SIZE, size), 0.0F);
    plan->text[0] = '\0';
    plan->length = plan->title_length;
    if (design->info->note != NULL) {
        ui_text_clean(plan->note.face, design->info->note, plan->text, sizeof plan->text);
    }
    if (plan->text[0] != '\0') {
        // Half a note could say something wrong, such as a time without its minutes.
        plan->note_length = ui_text_line_width(&plan->note, plan->text, FLT_MAX);
        const float left = plan->room + design->info->reserve - plan->title_length - NOTE_GAP;
        if (design->info->short_note && plan->note_length > left && left >= NOTE_LEAST * plan->note.size) {
            plan->note_length = ui_text_line_width(&plan->note, plan->text, left);
        }
        if (plan->note_length <= left) {
            plan->length = plan->title_length + NOTE_GAP + plan->note_length;
        } else {
            plan->text[0] = '\0';
        }
    }
    return true;
}

/**
 * @brief Paints title and note along the spine with their label. A title that is too long ends in an ellipsis, a note
 * without room is left out or shortened.
 * @param target the spine
 * @param design the book
 */
static void spine_title(ui_target *target, const book_design *design) {
    title_plan plan;
    if (!plan_title(&plan, design, target->w, target->h)) {
        return;
    }
    const float size = plan.size;
    const float w = plan.length;
    if (plan.around > 0.0F) {
        const float wide = size + 4.0F;
        const ui_rect rect = {(target->w - wide) / 2.0F, plan.top, wide, w + 2.0F * plan.around};
        const float radius = design->binding == BOOK_BINDING_TITLE_PLATE ? fminf(design->measures[5], wide / 2.0F) : 0.0F;
        ui_draw_round_rect(target, ui_rect_grown(rect, 1.0F), radius > 0.0F ? radius + 1.0F : 0.0F, ui_color_dark(51));
        ui_draw_round_rect(target, rect, radius, ui_color_rgb(design->label, 1.0F));
        if (design->binding == BOOK_BINDING_TITLE_PLATE) {
            ui_draw_frame(target, ui_rect_grown(rect, -3.0F), fmaxf(0.0F, radius - 3.0F), 1.0F,
                          (ui_line_style)(int)design->measures[4], ui_color_rgb(design->label_ink, 0.55F));
        }
    }
    plutovg_canvas_save(target->canvas);
    ui_draw_turned(target, target->w / 2.0F, plan.top + plan.around + w / 2.0F, book_reads_up(design->info) ? -90.0F : 90.0F);
    float x = (target->w - w) / 2.0F;
    const float y = plan.top + plan.around + (w - size) / 2.0F;
    for (int index = 0; index < plan.run_count; index++) {
        const title_run *run = &plan.runs[index];
        ui_text_line(target, &run->lettering, size, run->text, run->room, x, y);
        ui_draw_path(target, run->color);
        x += run->length;
    }
    if (plan.text[0] != '\0') {
        ui_text_line(target, &plan.note, size, plan.text, plan.note_length, x + NOTE_GAP, y);
        const float strength = design->info->strong_note ? 1.0F : NOTE_STRENGTH;
        ui_draw_path(target, book_strong_enough(title_ink(design), title_ground(design), strength, 1.0F));
    }
    plutovg_canvas_restore(target->canvas);
}

float book_spine_title_end(const book_info *book, float width, float height) {
    if (!book_is_ready(book)) {
        return 0.0F;
    }
    const book_design design = prepare(book);
    title_plan plan;
    return plan_title(&plan, &design, width, height) ? plan.top + plan.title_length + 2.0F * plan.around : 0.0F;
}

float book_spine_foot(const book_info *book) {
    const book_design design = book_describe(book);
    return spine_foot(&design);
}

/**
 * @brief Paints the light on the slightly curved spine. It lies above lettering and picture, so both look printed.
 * @param target the spine
 * @param design the book
 */
static void spine_light(ui_target *target, const book_design *design) {
    const float w = target->w;
    book_paint_grain(target, design->material, design->pale);
    const ui_stop curve[] = {{0.0F, ui_color_dark(77)},      {0.06F * w, ui_color_dark(27)}, {0.16F * w, ui_color_dark(0)},
                             {0.3F * w, ui_color_light(17)}, {0.5F * w, ui_color_light(28)}, {0.7F * w, ui_color_light(17)},
                             {0.84F * w, ui_color_dark(0)},  {0.94F * w, ui_color_dark(27)}, {w, ui_color_dark(77)}};
    ui_draw_ramp(target, ui_target_area(target), 90.0F, curve, UI_COUNT(curve));
    const ui_stop ends[] = {{0.0F, ui_color_light(56)},
                            {6.0F, ui_color_light(0)},
                            {target->h - 6.0F, ui_color_dark(0)},
                            {target->h, ui_color_dark(46)}};
    ui_draw_ramp(target, ui_target_area(target), 180.0F, ends, UI_COUNT(ends));
}

/**
 * @brief Paints hinge and light of the front, above everything printed on it.
 * @param target the front
 */
static void front_light(ui_target *target) {
    const float slope = target->h;
    const ui_stop sheen[] = {{0.0F, ui_color_light(26)}, {0.4F * slope, ui_color_light(0)}, {slope, ui_color_dark(20)}};
    ui_draw_ramp(target, ui_target_area(target), 180.0F, sheen, UI_COUNT(sheen));
    const ui_stop edges[] = {{0.0F, ui_color_light(56)},
                             {3.0F, ui_color_light(0)},
                             {target->h - 4.0F, ui_color_dark(0)},
                             {target->h, ui_color_dark(64)}};
    ui_draw_ramp(target, ui_target_area(target), 180.0F, edges, UI_COUNT(edges));
    const ui_stop far[] = {{0.0F, ui_color_dark(71)}, {3.0F, ui_color_dark(0)}};
    ui_draw_ramp(target, ui_target_area(target), 270.0F, far, UI_COUNT(far));
    const ui_stop hinge[] = {{0.0F, ui_color_dark(71)},  {3.0F, ui_color_dark(0)},   {14.0F, ui_color_dark(0)},
                             {17.0F, ui_color_dark(22)}, {21.0F, ui_color_dark(82)}, {25.0F, ui_color_dark(22)},
                             {28.0F, ui_color_dark(0)}};
    ui_draw_ramp(target, ui_target_area(target), 90.0F, hinge, UI_COUNT(hinge));
}

bool book_paint_spine(const book_info *book, float width, float height, float scale, uint8_t *pixels) {
    ui_target target;
    if (!book_is_ready(book) || !ui_target_open(&target, width, height, scale, pixels)) {
        return false;
    }
    const book_design design = prepare(book);
    ui_draw_rect(&target, ui_target_area(&target), design.ground);
    book_paint_ground(&target, &design);
    book_paint_spine_cover(&target, &design);
    spine_title(&target, &design);
    spine_light(&target, &design);
    ui_picture_strip(&target, book_asset_picture(BOOK_ASSET_WEAR_BOTTOM), book->wear * 1.7F, 360.0F, 20.0F, true, false);
    ui_picture_strip(&target, book_asset_picture(BOOK_ASSET_WEAR_TOP), book->wear, 360.0F, 20.0F, false, false);
    break_edges(&target, book->wear);
    ui_target_close(&target);
    return true;
}

/**
 * @brief The places on a front as a host gets them.
 * @param design      the book
 * @param arrangement where everything stands
 * @param width       width of the front
 * @param height      height of the front
 * @return the places
 */
static book_layout layout_of(const book_design *design, const book_arrangement *arrangement, float width, float height) {
    return (book_layout){
        .text = arrangement->text,
        .text_height = arrangement->text_full,
        .actions = arrangement->actions,
        .centered = book_is_centered(design) ? 1.0F : 0.0F,
        .close = book_close_area(design, width, height),
        .sheet = arrangement->sheet,
        .small = book_is_compact(design) ? 1.0F : 0.0F,
    };
}

bool book_paint_front(const book_info *book, float width, float height, float scale, float actions_height, book_layout *layout,
                      uint8_t *pixels) {
    ui_target target;
    if (!book_is_ready(book) || !(actions_height >= 0.0F && actions_height <= height) ||
        !ui_target_open(&target, width, height, scale, pixels)) {
        return false;
    }
    const book_design design = prepare(book);
    const book_arrangement arrangement = book_arrange(&design, width, height, actions_height);
    ui_draw_rect(&target, ui_target_area(&target), design.ground);
    // Every front is linen, whatever the spine shows, so that nothing fights with the cover
    book_paint_linen(&target, design.pale);
    book_paint_words_and_picture(&target, &design, &arrangement);
    front_light(&target);
    book_paint_sheet(&target, &design, &arrangement);
    break_edges(&target, book->wear);
    if (layout != NULL) {
        *layout = layout_of(&design, &arrangement, width, height);
    }
    ui_target_close(&target);
    return true;
}

bool book_paint_text(const book_info *book, float width, float height, float scale, uint8_t *pixels) {
    ui_target target;
    if (!book_is_ready(book) || !ui_target_open(&target, width, height, scale, pixels)) {
        return false;
    }
    const book_design design = prepare(book);
    const ui_lettering lettering = book_text_lettering(&design);
    const float leading = book_text_leading(&design);
    const int most = book->contents ? (int)fmaxf(1.0F, roundf(height / leading)) : BOOK_TEXT_LINES;
    (void)ui_text_block(&target, &lettering, leading, design.text, ui_target_area(&target), book_is_centered(&design), most);
    ui_draw_path(&target, book_text_color(&design));
    ui_target_close(&target);
    return true;
}

book_row book_fit_buttons(const book_info *book, float width, float height, const char *const *labels, int count,
                          float *actions_height, book_button *buttons) {
    *actions_height = 0.0F;
    if (!book_is_ready(book) || ui_pixels_of(width, 1.0F) == 0 || ui_pixels_of(height, 1.0F) == 0) {
        return BOOK_ROW_FAILED;
    }
    const book_design design = prepare(book);
    book_row row = BOOK_ROW_FITS;
    float needed = book_button_height(book->low_buttons, book_is_compact(&design));
    // Buttons with more height may leave the words, and with them the buttons, another width
    do {
        *actions_height = needed;
        const book_arrangement arrangement = book_arrange(&design, width, height, needed);
        const book_layout layout = layout_of(&design, &arrangement, width, height);
        if (count > 0) {
            row = book_place_buttons(&layout, book->low_buttons, labels, count, buttons);
            const ui_rect last = buttons[count - 1].box;
            needed = last.y + last.h - roundf(layout.actions.y);
        }
    } while (needed > *actions_height && needed <= height);
    return row == BOOK_ROW_FITS && *actions_height > height ? BOOK_ROW_TOO_LARGE : row;
}
