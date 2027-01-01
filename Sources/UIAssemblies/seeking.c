/**
 * @file seeking.c
 * @brief How the position in an episode reaches the bar on the display and comes back from a press.
 */
#include "readings.h"
#include <assemblies/seeking.h>
#include <kit/members.h>

/** @brief At most one mark per column of the widest possible field. */
#define MOST_COLUMNS ((int)(UI_LONGEST / DISPLAY_DOT_PITCH))
/** @brief Height in points of the sliding area below the time on a sample page. */
#define FIELD_HEIGHT 34.0F

/** @brief The members and the distance between either end of the area and the nearest center of the handle. */
typedef struct {
    ui_members members; /**< @brief The display and the area. */
    float inset;        /**< @brief Points at each end. Zero for a slide from edge to edge. */
    uint64_t revision;  /**< @brief Last chapter revision, zero when the marks need measuring. */
    assembly_span span; /**< @brief Span whose marks the display has. */
    int columns;        /**< @brief Columns of the glass, zero before the first update. */
} remembered;

/**
 * @brief Where a press belongs to the bar.
 * @param state the new state with the places of the large plate
 * @return the area on the glass in points, including the time on a plate that tracks the middle of the handle
 */
static ui_rect field_of(const assembly_seeking *state) {
    const assembly_arrangement *const places = state->places;
    const assembly_display upper = places->upper;
    const float inset = INSET * DISPLAY_DOT_PITCH;
    const float left = upper.dots.x - upper.glass.x + inset;
    const float top = upper.dots.y - upper.glass.y;
    if (state->edge_to_edge) {
        return (ui_rect){left, top + upper.dots.h - FIELD_HEIGHT, upper.dots.w - 2.0F * inset, FIELD_HEIGHT};
    }
    const float above = (float)places->lines.seek * DISPLAY_DOT_PITCH;
    return (ui_rect){left, top + above, (float)(places->columns - 2 * INSET) * DISPLAY_DOT_PITCH,
                     (float)places->lines.count * DISPLAY_DOT_PITCH - above};
}

/**
 * @brief Puts the bar and its sliding area on the display.
 * @param gathering arrangement or trial
 * @param state what the bar should show
 * @param kept what it remembers, or NULL for a trial
 */
static void gather(ui_gathering *gathering, const assembly_seeking *state, const remembered *kept) {
    const assembly_arrangement *const places = state->places;
    const assembly_display upper = places->upper;
    const int columns = places->columns - 2 * INSET;
    const int steps = columns - DISPLAY_SEEK_HANDLE;
    display_seek bar = {.phosphor = state->phosphor, .columns = columns, .known = state->span.length > 0.0};
    float value = 0.0F;
    int marks[MOST_COLUMNS];
    if (kept != NULL && bar.known) {
        const assembly_progress progress = assembly_progress_at(state->span, state->position, steps);
        value = (float)progress.share;
        bar.place = progress.step;
        bar.keeps_marks = state->revision != 0U && state->revision == kept->revision && places->columns == kept->columns &&
                          state->span.start == kept->span.start && state->span.length == kept->span.length;
        if (!bar.keeps_marks) {
            bar.count = assembly_chapter_marks(state->timeline, state->span, steps, marks, MOST_COLUMNS);
            bar.marks = marks;
        }
    }
    const ui_rect field = field_of(state);
    const int row = state->edge_to_edge ? assembly_sample_lines(places->lines.count).seek_bar : places->lines.seek_bar;
    const float top = upper.dots.y - upper.glass.y + (float)row * DISPLAY_DOT_PITCH;
    ui_members_add(gathering, ASSEMBLY_SEEK_BAR, display_seek_kind(), &bar, field.x, top);
    const control_area area = {.metal = state->metal,
                               .use = CONTROL_AREA_SLIDES,
                               .width = field.w,
                               .height = field.h,
                               .corner = CONTROL_RING_AREA_CORNER,
                               .value = value,
                               .locked = !bar.known,
                               .focused = state->focused};
    ui_members_add(gathering, ASSEMBLY_SEEK_AREA, control_area_kind(), &area, field.x - CONTROL_RING_ROOM,
                   field.y - CONTROL_RING_ROOM);
}

/**
 * @brief Whether a state can be shown, as ui_kind::fits says.
 * @param given the state, an ::assembly_seeking
 * @return false without room for a moving handle, for invalid times or when a member refuses its state
 */
static bool fits(const void *given) {
    const assembly_seeking *const state = given;
    const assembly_arrangement *const places = state->places;
    if (places == NULL || !places->large || places->columns <= 2 * INSET + DISPLAY_SEEK_HANDLE ||
        places->columns > MOST_COLUMNS) {
        return false;
    }
    if (places->lines.count < 1 || places->lines.count > DISPLAY_LONGEST || !isfinite(state->position) ||
        state->span.start < 0.0 || state->span.length < 0.0 || !isfinite(state->span.start + state->span.length)) {
        return false;
    }
    ui_gathering trial = ui_members_trial();
    gather(&trial, state, NULL);
    return ui_members_fit(&trial);
}

/**
 * @brief Arranges the bar, as ui_kind::arrange says.
 * @param memory what the bar remembers
 * @param given new state, an ::assembly_seeking
 * @param time now
 * @param letters help of the host with letters
 * @param parts receives the parts of the bar and the area
 * @return the parts, or #UI_ARRANGED_NOT when memory runs out
 */
static ui_arranged arrange(void *memory, const void *given, double time, const ui_letters *letters, ui_part *parts) {
    remembered *const bar = memory;
    const assembly_seeking *const state = given;
    ui_gathering gathering = ui_members_begin(&bar->members, time, letters, parts, SEEK_PARTS);
    gather(&gathering, state, bar);
    const ui_arranged result = ui_members_end(&gathering);
    bar->revision = result.count == UI_ARRANGED_NOT ? 0U : state->revision;
    if (result.count != UI_ARRANGED_NOT) {
        bar->columns = state->places->columns;
        bar->span = state->span;
        bar->inset = state->edge_to_edge ? 0.0F : DISPLAY_SEEK_HANDLE * DISPLAY_DOT_PITCH / 2.0F;
    }
    return result;
}

/**
 * @brief Answers a press, as ui_kind::press says. The middle of the handle stops short of the ends of the bar.
 * @param memory the bar
 * @param part the area, or NULL when the pointer leaves it
 * @param press what happened
 * @return the action of the sliding area, with the fraction along the track for a slide or release
 */
static ui_action press_bar(void *memory, const ui_part *part, const ui_press *press) {
    remembered *const bar = memory;
    ui_action action = ui_members_press(&bar->members, part, press).action;
    if (part != NULL && bar->inset > 0.0F && (action.name == CONTROL_AREA_SLID || action.name == CONTROL_AREA_SET)) {
        const float width = part->place.w - 2.0F * bar->inset;
        action.value = ui_number_share((press->x - part->place.x - bar->inset) / width);
    }
    return action;
}

const ui_kind *assembly_seeking_kind(void) {
    static const ui_kind kind = {.memory = sizeof(remembered),
                                 .most_parts = SEEK_PARTS,
                                 .fits = fits,
                                 .arrange = arrange,
                                 .paint = ui_members_paint,
                                 .press = press_bar,
                                 .close = ui_members_close};
    return &kind;
}
