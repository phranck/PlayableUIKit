/**
 * @file lines.c
 * @brief Draws the lines of a list.
 */
#include "lines.h"
#include "shortened.h"
#include "surface.h"
#include <kit/number.h>
#include <math.h>

/** @brief From one line to the next in dots, for a line of one text and for one of two. */
enum { SINGLE_PITCH = 18, DOUBLE_PITCH = 22 };
/** @brief Columns beside the texts at both edges, and how far the ground of a line reaches beyond its texts. */
enum { INSET = 5, GROUND = 3 };
/** @brief How far below the upper row of a ground its texts begin: the only one, the upper one, the lower one, and what stands in
 * the middle beside two. */
enum { SINGLE_FALL = 5, UPPER_FALL = 2, LOWER_FALL = 11, MIDDLE_FALL = 7 };
/** @brief Empty columns beside the number and before what stands at the right edge. */
#define TEXT_GAP 5
/** @brief Width of a grip, its bars, and the rows from one bar to the next. */
enum { GRIP_COLUMNS = 9, GRIP_BARS = 3, GRIP_STEP = 3 };
/** @brief Empty columns between the text at the right edge and the grip behind it. */
#define GRIP_GAP 7
/** @brief Width and height of a cross. */
#define CROSS_SIDE 7
/** @brief Columns before a tool that belong to it as well. */
#define TOOL_REACH 8
/** @brief How bright the ground of a line is, and that of the piece of the present line that was heard. */
#define GROUND_STRENGTH 0.16
/** @brief See #GROUND_STRENGTH. */
#define HEARD_STRENGTH 0.4
/** @brief The narrowest number the texts keep room for, so they stay in place when a tenth line comes. */
#define NARROWEST_NUMBER "10"

/** @brief The light of the texts of a line. */
typedef struct {
    display_tone plain; /**< @brief Of what stands out. */
    display_tone quiet; /**< @brief Of the rest. */
} tones;

int display_line_pitch(display_list_form form) { return form == DISPLAY_LIST_DOUBLE ? DOUBLE_PITCH : SINGLE_PITCH; }

int display_chapter_steps(int columns) {
    const int sides = 2 * (INSET - GROUND);
    return columns > sides && columns <= DISPLAY_LONGEST ? (columns - sides) * DISPLAY_CHAPTER_QUARTERS : 0;
}

float display_line_share(int columns, float x) {
    const float left = DISPLAY_PAD + DISPLAY_DOT_PITCH * (INSET - GROUND);
    const int width = columns - 2 * (INSET - GROUND);
    return ui_number_share((x - left) / (DISPLAY_DOT_PITCH * (float)width));
}

/**
 * @brief Width of a text that may be missing.
 * @param text    the text, or NULL
 * @param letters help of the host, or NULL
 * @return the columns, 0 for a missing one
 */
static int columns_of(const char *text, const ui_letters *letters) {
    return text != NULL ? display_text_columns(text, (display_lettering){0}, letters) : 0;
}

int display_line_numbers(const display_list *list, const ui_letters *letters) {
    int widest = 0;
    for (int index = 0; index < list->count; index++) {
        const int columns = columns_of(list->lines[index].number, letters);
        widest = columns > widest ? columns : widest;
    }
    const int narrowest = widest > 0 ? columns_of(NARROWEST_NUMBER, letters) : 0;
    return widest > narrowest ? widest : narrowest;
}

/**
 * @brief Lights the first columns of the ground of a line. One dot is missing at each of its corners.
 * @param shown    the dots
 * @param row      its upper row
 * @param rows     its height
 * @param columns  how much of its width
 * @param tone     its light
 * @param strength how much of that
 */
static void light_ground(display *shown, int row, int rows, int columns, display_tone tone, double strength) {
    const int left = INSET - GROUND;
    const int whole = display_columns(shown) - 2 * left;
    const int inner = (columns < whole ? columns : whole - 1) - 1;
    display_light(shown, (display_area){left + 1, row, inner, 1}, tone, strength);
    display_light(shown, (display_area){left, row + 1, columns, rows - 2}, tone, strength);
    display_light(shown, (display_area){left + 1, row + rows - 1, inner, 1}, tone, strength);
}

/**
 * @brief Frames the ground of a line.
 * @param shown the dots
 * @param row   its upper row
 * @param rows  its height
 */
static void draw_frame(display *shown, int row, int rows) {
    const int left = INSET - GROUND;
    const int right = display_columns(shown) - 1 - left;
    const int last = row + rows - 1;
    display_draw_line(shown, left, row, right, row, DISPLAY_NORMAL);
    display_draw_line(shown, left, last, right, last, DISPLAY_NORMAL);
    display_draw_line(shown, left, row, left, last, DISPLAY_NORMAL);
    display_draw_line(shown, right, row, right, last, DISPLAY_NORMAL);
}

/**
 * @brief Writes a text, shortened where it has no room.
 * @param shown   the dots
 * @param text    the text, or NULL for none
 * @param place   its first dot and its room. The rows are not read
 * @param tone    its light
 * @param letters help of the host, or NULL
 * @return false when memory runs out
 */
static bool write_cut(display *shown, const char *text, display_area place, display_tone tone, const ui_letters *letters) {
    if (text == NULL || place.columns < 1) {
        return true;
    }
    return display_write_shortened(shown, text, place, tone, false, letters);
}

/**
 * @brief Writes what stands at the end of a line.
 * @param shown   the dots
 * @param text    the text, or NULL for none
 * @param right   the column behind it
 * @param row     its upper row
 * @param tone    its light
 * @param letters help of the host, or NULL
 * @return its first column
 */
static int write_end(display *shown, const char *text, int right, int row, display_tone tone, const ui_letters *letters) {
    const int column = right - columns_of(text, letters);
    if (text != NULL) {
        display_write(shown, text, column, row, (display_lettering){.tone = tone}, letters);
    }
    return column;
}

/**
 * @brief Lights the present chapter. Only the advancing column can have a strength between those of the two grounds.
 * @param shown the dots
 * @param row first row
 * @param heard fraction of the chapter on a plain list, zero on a separate line
 * @param quarters step of the advancing edge on a separate line, zero on a plain list
 */
static void chapter_ground(display *shown, int row, float heard, int quarters) {
    const int columns = display_columns(shown) - 2 * (INSET - GROUND);
    const int full = quarters > 0 ? quarters / DISPLAY_CHAPTER_QUARTERS : (int)lroundf(heard * (float)columns);
    const int begun = quarters % DISPLAY_CHAPTER_QUARTERS;
    light_ground(shown, row, SINGLE_PITCH - 1, columns, DISPLAY_DIM, GROUND_STRENGTH);
    light_ground(shown, row, SINGLE_PITCH - 1, full, DISPLAY_DIM, HEARD_STRENGTH);
    if (begun > 0) {
        const int corner = full == 0 || full == columns - 1 ? 1 : 0;
        const display_area edge = {INSET - GROUND + full, row + corner, 1, SINGLE_PITCH - 1 - 2 * corner};
        const double strength = GROUND_STRENGTH + (HEARD_STRENGTH - GROUND_STRENGTH) * begun / DISPLAY_CHAPTER_QUARTERS;
        display_light(shown, edge, DISPLAY_DIM, strength);
    }
}

/**
 * @brief Draws a line with one text. Those before the present one are dim, and the present one is the brightest.
 * @param shown   the dots
 * @param list    the list
 * @param look    how it is shown
 * @param letters help of the host, or NULL
 * @return false when memory runs out
 */
static bool draw_single(display *shown, const display_list *list, const line_look *look, const ui_letters *letters) {
    const display_list_line *const line = &list->lines[look->index];
    const int number = look->index + 1;
    display_tone tone = DISPLAY_BRIGHT;
    if (number == list->present) {
        tone = DISPLAY_PEAK;
        chapter_ground(shown, look->row, list->heard, look->quarters);
    } else if (number < list->present) {
        tone = list->strong ? DISPLAY_NORMAL : DISPLAY_DIM;
    }
    const int row = look->row + SINGLE_FALL;
    const int end = write_end(shown, line->behind, display_columns(shown) - INSET, row, tone, letters);
    return write_cut(shown, line->title, (display_area){INSET, row, end - 2 * INSET, 1}, tone, letters);
}

/**
 * @brief Draws a grip.
 * @param shown  the dots
 * @param column its first column
 * @param row    its upper row
 * @param tone   its light
 */
static void draw_grip(display *shown, int column, int row, display_tone tone) {
    for (int bar = 0; bar < GRIP_BARS; bar++) {
        display_light(shown, (display_area){column, row + bar * GRIP_STEP, GRIP_COLUMNS, 1}, tone, 1.0);
    }
}

/**
 * @brief Whether a line has tools at all.
 * @param list the list
 * @param line the line
 * @return true for one that can be moved and removed
 */
static bool has_tools(const display_list *list, const display_list_line *line) { return list->changes && !line->removed; }

/**
 * @brief Draws what stands beside the two texts of a line.
 * @param shown   the dots
 * @param list    the list
 * @param look    how the line is shown
 * @param light   the light of its texts
 * @param letters help of the host, or NULL
 * @return the first column of what stands at the right edge
 */
static int draw_beside(display *shown, const display_list *list, const line_look *look, tones light, const ui_letters *letters) {
    const display_list_line *const line = &list->lines[look->index];
    const int row = look->row + MIDDLE_FALL;
    const int right = display_columns(shown) - INSET;
    if (has_tools(list, line) && !list->touched && (look->pointed || look->carried)) {
        const int cross = right - CROSS_SIDE;
        draw_grip(shown, INSET, row, light.plain);
        display_draw_line(shown, cross, row, right - 1, row + CROSS_SIDE - 1, light.plain);
        display_draw_line(shown, right - 1, row, cross, row + CROSS_SIDE - 1, light.plain);
        return cross;
    }
    if (line->number != NULL && !line->removed && !list->touched) {
        display_write(shown, line->number, INSET, row, (display_lettering){.tone = light.quiet}, letters);
    }
    int end = right;
    if (has_tools(list, line) && list->touched) {
        draw_grip(shown, right - GRIP_COLUMNS, row + 1, light.quiet);
        end -= GRIP_COLUMNS + GRIP_GAP;
    }
    return write_end(shown, line->behind, end, row, line->removed ? DISPLAY_BRIGHT : light.plain, letters);
}

/**
 * @brief Draws a line with two texts.
 * @param shown   the dots
 * @param list    the list
 * @param look    how it is shown
 * @param letters help of the host, or NULL
 * @return false when memory runs out
 */
static bool draw_double(display *shown, const display_list *list, const line_look *look, const ui_letters *letters) {
    const display_list_line *const line = &list->lines[look->index];
    const int whole = display_columns(shown) - 2 * (INSET - GROUND);
    tones light = {DISPLAY_NORMAL, DISPLAY_DIM};
    if (list->strong) {
        light = (tones){DISPLAY_BRIGHT, DISPLAY_NORMAL};
    }
    if (look->carried) {
        light = (tones){DISPLAY_GHOST, DISPLAY_GHOST};
        light_ground(shown, look->row, DOUBLE_PITCH - 1, whole, DISPLAY_BRIGHT, 1.0);
    } else if (look->pointed) {
        light_ground(shown, look->row, DOUBLE_PITCH - 1, whole, DISPLAY_DIM, GROUND_STRENGTH);
    }
    const int end = draw_beside(shown, list, look, light, letters);
    const int left = INSET + (list->touched || look->number == 0 ? 0 : look->number + TEXT_GAP);
    const display_area upper = {left, look->row + UPPER_FALL, end - TEXT_GAP - left, 1};
    const display_area lower = {left, look->row + LOWER_FALL, upper.columns, 1};
    return write_cut(shown, line->above, upper, light.quiet, letters) &&
           write_cut(shown, line->title, lower, line->removed ? light.quiet : light.plain, letters);
}

bool display_line_draw(display *shown, const display_list *list, const line_look *look, const ui_letters *letters) {
    bool drawn = false;
    if (list->form == DISPLAY_LIST_DOUBLE) {
        drawn = draw_double(shown, list, look, letters);
    } else {
        drawn = draw_single(shown, list, look, letters);
    }
    if (look->index + 1 == list->chosen) {
        draw_frame(shown, look->row, display_line_pitch(list->form) - 1);
    }
    return drawn;
}

int display_line_word(const display_list_line *line, const ui_letters *letters) {
    if (!line->removed) {
        return 0;
    }
    // Without a word such a line still has the place for it, so that it can come back
    const int columns = columns_of(line->behind, letters);
    return columns > 0 ? columns : 1;
}

line_tool display_line_tool(const display_list *list, int columns, int word, int column) {
    const int right = columns - INSET;
    if (!list->changes || list->form != DISPLAY_LIST_DOUBLE) {
        return LINE_ITSELF;
    }
    if (word == 0 && list->touched) {
        return column < right - GRIP_COLUMNS - TOOL_REACH ? LINE_ITSELF : LINE_GRIP;
    }
    return column < right - (word > 0 ? word : CROSS_SIDE) - TOOL_REACH ? LINE_ITSELF : LINE_END;
}
