/**
 * @file chapters.c
 * @brief Puts the times of the chapters beside their names and advances the ground of the present one.
 */
#include <assemblies/chapters.h>
#include <kit/members.h>
#include <stdlib.h>

/** @brief Parts of the pane, the advancing line and one place per line for aids. */
#define MOST_PARTS (DISPLAY_PANE_SHADE + 1 + DISPLAY_LIST_SIGHT)

/** @brief The list and the room for its lines and clocks. */
typedef struct {
    ui_members members;       /**< @brief The list, first for painting and presses. */
    display_list_line *lines; /**< @brief One allocation for lines followed by clocks. NULL before the first chapter. */
    int room;                 /**< @brief Chapters it has room for. */
    int count;                /**< @brief Number of clocks ready. */
    uint64_t revision;        /**< @brief Last revision of the chapters, or zero. */
} remembered;

/**
 * @brief Reuses the clocks when the chapters have not changed. The host can bring the same titles at different addresses.
 * @param kept chapter list so far
 * @param state new state
 * @return false when memory runs out
 */
static bool prepare(remembered *kept, const assembly_chapters *state) {
    if (state->timeline == NULL || state->timeline->count == 0) {
        kept->count = 0;
        return true;
    }
    const int count = state->timeline->count;
    if (count > kept->room) {
        display_list_line *const lines = malloc((size_t)count * (sizeof *lines + sizeof(assembly_clock)));
        if (lines == NULL) {
            return false;
        }
        free(kept->lines);
        kept->lines = lines;
        kept->room = count;
    }
    assembly_clock *const times = (void *)&kept->lines[kept->room];
    const bool renew = state->revision == 0U || state->revision != kept->revision || count != kept->count;
    for (int index = 0; index < count; index++) {
        const assembly_chapter chapter = state->timeline->chapters[index];
        if (renew) {
            times[index] = assembly_clock_text(chapter.start);
            kept->lines[index] = (display_list_line){.behind = times[index].text};
        }
        kept->lines[index].title = chapter.title != NULL ? chapter.title : "";
    }
    kept->count = count;
    kept->revision = state->revision;
    return true;
}

/**
 * @brief Places the list on its glass. Trials do not need the lines or their times.
 * @param gathering arrangement or trial
 * @param state new state
 * @param kept prepared lines, or NULL for a trial
 */
static void gather(ui_gathering *gathering, const assembly_chapters *state, const remembered *kept) {
    const ui_rect glass = state->places->list.glass;
    display_chapters chapters = {.list = {.pane = {state->phosphor, glass.w, glass.h},
                                          .touched = state->touched,
                                          .strong = state->strong,
                                          .empty = state->empty},
                                 .revision = state->revision,
                                 .centered = state->touched};
    display_list *const list = &chapters.list;
    if (kept != NULL && state->timeline != NULL && kept->count > 0) {
        list->lines = kept->lines;
        list->count = kept->count;
        list->present = state->sliding > 0 ? state->sliding : assembly_chapter_at(state->timeline, state->position);
        list->chosen = state->chosen;
        const assembly_span span = assembly_chapter_span(state->timeline, list->present);
        const int steps = display_chapter_steps(display_pane_columns(&list->pane));
        const assembly_progress progress = assembly_progress_at(span, state->position, steps);
        if (state->sample) {
            list->heard = (float)progress.share;
        } else {
            chapters.step = progress.step;
            chapters.draggable = state->timeline->length > 0.0 && span.length > 0.0;
        }
    }
    if (state->sample) {
        ui_members_add(gathering, ASSEMBLY_CHAPTER_LIST, display_list_kind(), list, 0.0F, 0.0F);
    } else {
        ui_members_add(gathering, ASSEMBLY_CHAPTER_LIST, display_chapters_kind(), &chapters, 0.0F, 0.0F);
    }
}

/**
 * @brief Whether a chapter list can be shown.
 * @param given an ::assembly_chapters
 * @return false for a missing arrangement, invalid chapter numbers, time or list
 */
static bool fits(const void *given) {
    const assembly_chapters *const state = given;
    const assembly_timeline *const timeline = state->timeline;
    const int count = timeline == NULL ? 0 : timeline->count;
    if (state->places == NULL || !state->places->large || !isfinite(state->position) || count < 0 || count > DISPLAY_LIST_LINES ||
        (count > 0 && timeline->chapters == NULL) || state->chosen < 0 || state->chosen > count || state->sliding < 0 ||
        state->sliding > count) {
        return false;
    }
    ui_gathering trial = ui_members_trial();
    gather(&trial, state, NULL);
    return ui_members_fit(&trial);
}

/**
 * @brief Arranges the list of chapters, as ui_kind::arrange says.
 * @param memory what the chapter list remembers
 * @param given an ::assembly_chapters
 * @param time now
 * @param letters help of the host with letters
 * @param parts receives the list
 * @return the parts, or #UI_ARRANGED_NOT when memory runs out
 */
static ui_arranged arrange(void *memory, const void *given, double time, const ui_letters *letters, ui_part *parts) {
    remembered *const kept = memory;
    const assembly_chapters *const state = given;
    if (!prepare(kept, state)) {
        return (ui_arranged){UI_ARRANGED_NOT, INFINITY};
    }
    ui_gathering gathering = ui_members_begin(&kept->members, time, letters, parts, MOST_PARTS);
    gather(&gathering, state, kept);
    return ui_members_end(&gathering);
}

/**
 * @brief Passes a press to the list.
 * @param memory the list
 * @param part what was pressed or NULL
 * @param press what happened
 * @return the action of the list or none
 */
static ui_action press_chapters(void *memory, const ui_part *part, const ui_press *press) {
    return ui_members_press(memory, part, press).action;
}

/**
 * @brief Releases the list and its clocks.
 * @param memory the list
 */
static void close(void *memory) {
    remembered *const kept = memory;
    ui_members_close(&kept->members);
    free(kept->lines);
}

const ui_kind *assembly_chapters_kind(void) {
    static const ui_kind kind = {.memory = sizeof(remembered),
                                 .most_parts = MOST_PARTS,
                                 .fits = fits,
                                 .arrange = arrange,
                                 .paint = ui_members_paint,
                                 .press = press_chapters,
                                 .close = close};
    return &kind;
}
