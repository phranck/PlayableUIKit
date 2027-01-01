/**
 * @file analyzer.c
 * @brief The analyzer of a screen: its bars as a picture with a pixel for each dot, between the unlit dots and the lattice.
 */
#include "analyzer.h"
#include "surface.h"
#include <kit/color.h>

/** @brief How much light is left of dimmed bars. */
#define DIMMED_SHARE 0.38F
/** @brief The fewest rows of an analyzer. Bars from the middle need one on either side of it. */
#define FEWEST_ROWS 2

/**
 * @brief Whether levels have bands.
 * @param levels the levels
 * @return false when their number is out of range
 */
static bool has_bands(const display_levels *levels) { return levels->count >= 1 && levels->count <= DISPLAY_MOST_BANDS; }

/**
 * @brief Whether an analyzer has everything its bars show.
 * @param analyzer the analyzer
 * @return false when levels are missing or have no bands
 */
static bool is_heard(const display_analyzer *analyzer) {
    const display_levels *const channels = analyzer->channels;
    if (channels != NULL) {
        return has_bands(&channels[0]) && has_bands(&channels[1]);
    }
    return analyzer->levels != NULL && has_bands(analyzer->levels);
}

/**
 * @brief Whether a stretch of dots lies behind a glass.
 * @param first its first column or row
 * @param count its columns or rows
 * @param most  those of the glass
 * @return true when all of it does
 */
static bool lies_within(int first, int count, int most) { return first >= 0 && count <= most && first <= most - count; }

bool display_analyzer_fits(const display_analyzer *analyzer, const display_pane *pane) {
    const display_area area = analyzer->area;
    return is_heard(analyzer) && area.columns >= display_analyzer_columns(analyzer->channels != NULL) &&
           area.rows >= FEWEST_ROWS && lies_within(area.column, area.columns, display_pane_columns(pane)) &&
           lies_within(area.row, area.rows, display_pane_rows(pane));
}

/**
 * @brief Draws bars on a clear display.
 * @param light the dots, or NULL if allocation failed
 * @param analyzer the state of the bars
 * @return the same display
 */
static display *draw(display *light, const display_analyzer *analyzer) {
    if (light != NULL) {
        display_draw_analyzer(light, 0, analyzer->levels, analyzer->channels, analyzer->from_middle);
    }
    return light;
}

display *display_analyzer_draw(const display_analyzer *analyzer, display_phosphor phosphor) {
    return draw(display_open(analyzer->area.columns, analyzer->area.rows, phosphor), analyzer);
}

/**
 * @brief Whether an earlier picture fits the new bars.
 * @param light the picture or NULL
 * @param analyzer the new state
 * @return true for the same number of columns and rows
 */
static bool fits_bars(const display *light, const display_analyzer *analyzer) {
    return light != NULL && light->columns == analyzer->area.columns && light->rows == analyzer->area.rows;
}

display *display_analyzer_next(display_analyzer_memory *memory, const display_analyzer *analyzer, display_phosphor phosphor) {
    display *const spare = memory->spare;
    memory->spare = NULL;
    if (!fits_bars(spare, analyzer)) {
        display_close(spare);
        return display_analyzer_draw(analyzer, phosphor);
    }
    display_clear(spare);
    spare->phosphor = phosphor;
    return draw(spare, analyzer);
}

/**
 * @brief Lets the light of an analyzer pass into another strength.
 * @param memory   what the screen remembers of it
 * @param analyzer its new state
 * @param time     now
 */
static void change_light(display_analyzer_memory *memory, const display_analyzer *analyzer, double time) {
    const bool first = memory->light == NULL;
    if (first && !analyzer->dimmed) {
        memory->course.count = 0;
    } else if (first || (analyzer->dimmed ? 1 : 0) != (memory->dimmed ? 1 : 0)) {
        const float end = analyzer->dimmed ? DIMMED_SHARE : 1.0F;
        const float before = memory->course.count > 0 ? ui_course_at(&memory->course, time).opacity : 1.0F;
        const float begin = first || analyzer->still ? end : before;
        memory->passage[0] = (ui_moment){.at = 0.0, .scale_x = 1.0F, .scale_y = 1.0F, .opacity = begin};
        memory->passage[1] = (ui_moment){.at = DISPLAY_GLOW_SECONDS, .scale_x = 1.0F, .scale_y = 1.0F, .opacity = end};
        memory->course = (ui_course){memory->passage, UI_COUNT(memory->passage), time, false};
    }
    memory->dimmed = analyzer->dimmed;
}

void display_analyzer_take(display_analyzer_memory *memory, const display_analyzer *analyzer, display *light, double time) {
    display_close(memory->spare);
    memory->spare = NULL;
    if (analyzer != NULL) {
        display *const before = memory->light;
        const bool fits = fits_bars(before, analyzer);
        const bool alike = fits && before->phosphor == light->phosphor;
        change_light(memory, analyzer, time);
        memory->field = ui_picture_number(memory->field, !alike);
        memory->bars = ui_picture_number(memory->bars, !alike || !display_same_dots(before, light));
        memory->area = analyzer->area;
        if (fits) {
            memory->spare = before;
        }
    }
    if (memory->spare == NULL) {
        display_close(memory->light);
    }
    memory->light = light;
}

int display_analyzer_parts(const display_analyzer_memory *memory, const display_pane *pane, ui_part *parts) {
    if (memory->light == NULL) {
        return 0;
    }
    // Every dot has the gap behind it as well, so that all pixels of the bars are equally large
    ui_rect place = display_pane_place(pane, memory->area);
    place.w = (float)memory->area.columns * DISPLAY_DOT_PITCH;
    place.h = (float)memory->area.rows * DISPLAY_DOT_PITCH;
    parts[0] = (ui_part){.name = DISPLAY_SCREEN_ANALYZER_FIELD, .picture = memory->field, .place = place};
    parts[1] = (ui_part){.name = DISPLAY_SCREEN_ANALYZER_BARS,
                         .picture = memory->bars,
                         .place = place,
                         .course = memory->course.count > 0 ? &memory->course : NULL};
    parts[2] = (ui_part){.name = DISPLAY_SCREEN_ANALYZER_LATTICE, .picture = memory->field, .place = place};
    return DISPLAY_ANALYZER_PARTS;
}

void display_analyzer_paint(const display_analyzer_memory *memory, const ui_part *part, ui_target *target) {
    const display *const light = memory->light;
    if (part->name == DISPLAY_SCREEN_ANALYZER_FIELD) {
        ui_draw_rect(target, ui_target_area(target), ui_color_rgb(display_color(light->phosphor, DISPLAY_GHOST), 1.0F));
    } else if (part->name == DISPLAY_SCREEN_ANALYZER_BARS) {
        display_pane_draw_light(target, light, (display_area){0, 0, light->columns, light->rows}, 0U);
    } else {
        // One more each way, for the gap behind the last dot
        display_draw_lattice(target, light->columns + 1, light->rows + 1);
    }
}
