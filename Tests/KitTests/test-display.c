/**
 * @file test-display.c
 * @brief A display as a host uses it: its dots, its texts in every script, and lines that run.
 */
#include "check.h"
#include <displays/display.h>
#include <stdlib.h>
#include <string.h>

/** @brief Most columns and rows of a drawing in these tests. */
#define DRAWN 64

/** @brief Columns the invented host gives each byte of its letters. */
#define HOST_COLUMNS 4
/** @brief Letters of two bytes whose line is wider than any grid of the kit. */
#define ENDLESS 2500

/** @brief A question to the invented host. */
typedef struct {
    char text[DRAWN]; /**< @brief The text, with a closing zero. */
    float size;       /**< @brief The size of its letters. */
    int rows;         /**< @brief The rows of its grid. */
    int baseline;     /**< @brief The rows above its line. */
    int calls;        /**< @brief How often it was asked. */
} question;

/** @brief What the host was asked last. Only one thread runs these tests. */
static question asked;

/**
 * @brief Remembers what the host is asked.
 * @param line the text
 */
static void remember(const ui_letters_line *line) {
    const size_t length = line->length < sizeof asked.text ? line->length : sizeof asked.text - 1U;
    memcpy(asked.text, line->text, length);
    asked.text[length] = '\0';
    asked.size = line->size;
    asked.rows = line->rows;
    asked.baseline = line->baseline;
    asked.calls++;
}

/**
 * @brief A host whose letters are blocks, #HOST_COLUMNS wide for each byte.
 * @param host     not read
 * @param line     the text
 * @param columns  width in dots
 * @param coverage receives the dots, or NULL to only measure
 * @return the width in dots
 */
static int draw_blocks(void *host, const ui_letters_line *line, int columns, uint8_t *coverage) {
    (void)host;
    remember(line);
    if (coverage != NULL) {
        memset(coverage, UINT8_MAX, (size_t)line->rows * (size_t)columns);
    }
    return HOST_COLUMNS * (int)line->length;
}

/**
 * @brief The same host shortens a text of characters with two bytes each. Its ellipsis is as wide as one byte.
 * @param host    not read
 * @param line    the text
 * @param columns the room
 * @return the bytes that fit
 */
static size_t fit_blocks(void *host, const ui_letters_line *line, int columns) {
    (void)host;
    const int bytes = columns / HOST_COLUMNS - 1;
    const size_t fits = bytes > 0 ? (size_t)(bytes / 2 * 2) : 0U;
    return fits < line->length ? fits : line->length - 2U;
}

/** @brief The invented host. */
static const ui_letters BLOCKS = {draw_blocks, NULL, fit_blocks};
/** @brief The small lettering in its usual light. */
static const display_lettering SMALL = {DISPLAY_SMALL, DISPLAY_NORMAL, 1};
/** @brief The tiny lettering. */
static const display_lettering TINY = {DISPLAY_TINY, DISPLAY_NORMAL, 1};
/** @brief The large lettering of a name. */
static const display_lettering NAME = {DISPLAY_NAME, DISPLAY_NORMAL, 1};
/** @brief The digits. */
static const display_lettering NUMBER = {DISPLAY_NUMBER, DISPLAY_NORMAL, 1};

/**
 * @brief The dot of a display.
 * @param shown  the display
 * @param column its column
 * @param row    its row
 * @return its pixel as 0xAARRGGBB
 */
static uint32_t dot_at(const display *shown, int column, int row) {
    uint32_t pixel = 0U;
    memcpy(&pixel, display_dots(shown) + (size_t)(row * display_columns(shown) + column) * sizeof pixel, sizeof pixel);
    return pixel;
}

/**
 * @brief Compares all dots of a display with a drawing.
 * @param shown the display
 * @param name  what is compared, for a failure
 * @param rows  a string for each row, with `#` for a lit dot
 * @param count number of rows
 */
static void shows(const display *shown, const char *name, const char *const rows[], int count) {
    CHECK(display_rows(shown) == count && display_columns(shown) == (int)strlen(rows[0]), "%s has %d by %d dots", name,
          display_columns(shown), display_rows(shown));
    for (int row = 0; row < count && row < display_rows(shown); row++) {
        char seen[DRAWN + 1] = "";
        for (int column = 0; column < display_columns(shown) && column < DRAWN; column++) {
            seen[column] = dot_at(shown, column, row) != 0U ? '#' : '.';
        }
        CHECK(strcmp(seen, rows[row]) == 0, "%s shows %s in row %d instead of %s", name, seen, row, rows[row]);
    }
}

/**
 * @brief Compares a written text with a drawing as large as the text.
 * @param text      the text
 * @param lettering how it looks
 * @param rows      a string for each row
 * @param count     number of rows
 */
static void writes(const char *text, display_lettering lettering, const char *const rows[], int count) {
    display *shown = display_open(display_text_columns(text, lettering, &BLOCKS), count, DISPLAY_BLUE);
    CHECK(shown != NULL, "no room for %s", text);
    if (shown != NULL) {
        display_write(shown, text, 0, 0, lettering, &BLOCKS);
        shows(shown, text, rows, count);
    }
    display_close(shown);
}

/** @brief Number of rows of a drawing. */
#define ROWS_OF(drawing) ((int)(sizeof(drawing) / sizeof *(drawing)))

/** @brief A display has a size, and one without is refused. */
static void a_display_has_a_size(void) {
    CHECK(display_open(0, 1, DISPLAY_BLUE) == NULL && display_open(1, -1, DISPLAY_BLUE) == NULL, "a display without a dot");
    CHECK(display_open(DISPLAY_LONGEST + 1, 1, DISPLAY_BLUE) == NULL, "a display that is too long");
    CHECK(display_open(DISPLAY_LONGEST, DISPLAY_LONGEST, DISPLAY_BLUE) == NULL, "a display with too many dots");
    display_close(NULL);
}

/** @brief Commands light what they say, and nothing beside the display. */
static void commands_light_their_dots(void) {
    display *shown = display_open(5, 4, DISPLAY_BLUE);
    static const char *const box[] = {"##...", "##...", ".....", "....."};
    display_light(shown, (display_area){-1, -1, 3, 3}, DISPLAY_NORMAL, 1.0);
    shows(shown, "a box", box, ROWS_OF(box));
    static const char *const nothing[] = {".....", ".....", ".....", "....."};
    display_clear(shown);
    display_light(shown, (display_area){INT32_MAX, INT32_MAX, INT32_MAX, INT32_MAX}, DISPLAY_NORMAL, 1.0);
    display_light(shown, (display_area){1, 1, -1, 2}, DISPLAY_NORMAL, 1.0);
    shows(shown, "nothing", nothing, ROWS_OF(nothing));
    static const char *const line[] = {"#....", ".#...", "..##.", "....#"};
    display_draw_line(shown, 0, 0, 4, 3, DISPLAY_NORMAL);
    shows(shown, "a line", line, ROWS_OF(line));
    display_clear(shown);
    display_draw_line(shown, 4, 3, 0, 0, DISPLAY_NORMAL);
    shows(shown, "a line backwards", line, ROWS_OF(line));
    display_close(shown);
}

/** @brief Every tone has its color, and a strength lies between it and an unlit dot. */
static void tones_have_their_colors(void) {
    static const uint32_t blue[] = {0x213338U, 0x4B747FU, 0x6095A2U, 0x75B5C5U, 0x96E8FDU, 0xD5F6FEU};
    for (int tone = DISPLAY_GHOST; tone <= DISPLAY_PEAK; tone++) {
        CHECK(display_color(DISPLAY_BLUE, (display_tone)tone) == blue[tone], "tone %d is %06X", tone,
              (unsigned)display_color(DISPLAY_BLUE, (display_tone)tone));
    }
    CHECK(display_color(DISPLAY_WHITE, DISPLAY_BRIGHT) == 0xF4F8FFU && display_color(DISPLAY_AMBER, DISPLAY_NORMAL) == 0xD7A84CU,
          "white or amber differ");
    display *shown = display_open(3, 1, DISPLAY_BLUE);
    static const uint8_t half[] = {0U, UINT8_MAX, 51U};
    display_draw_picture(shown, (display_area){0, 0, 3, 1}, half, DISPLAY_NORMAL);
    CHECK(dot_at(shown, 0, 0) == 0U && dot_at(shown, 1, 0) == 0xFF75B5C5U, "a covered dot is %08X",
          (unsigned)dot_at(shown, 1, 0));
    // A fifth of the way from 213338 to 75B5C5
    CHECK(dot_at(shown, 2, 0) == 0xFF324D54U, "a dot covered by a fifth is %08X", (unsigned)dot_at(shown, 2, 0));
    display_close(shown);
}

/** @brief The letterings look as they were drawn. */
static void letterings_look_as_they_were_drawn(void) {
    static const char *const small[] = {".###.......", "#...#......", "#...#..####", "#####.#...#", "#...#.#...#",
                                        "#...#.#...#", "#...#..####", "..........#", ".......###."};
    static const char *const tiny[] = {"......", ".##..#", "#..#..", "#..#.#", "####.#", "#..#.#", "#..#.#", "......", "......"};
    writes("Ag", SMALL, small, ROWS_OF(small));
    writes("Ai", TINY, tiny, ROWS_OF(tiny));
    CHECK(display_text_columns("A c", SMALL, NULL) == 17, "%d columns", display_text_columns("A c", SMALL, NULL));
    CHECK(display_text_columns("AB", (display_lettering){DISPLAY_SMALL, DISPLAY_NORMAL, 3}, NULL) == 33, "a larger text");
    CHECK(display_text_columns("AB", (display_lettering){DISPLAY_TINY, DISPLAY_NORMAL, 3}, NULL) == 9, "a tiny text grew");
    CHECK(display_text_columns("", TINY, NULL) == 0 && display_text_columns("", NAME, NULL) == 0, "nothing takes room");
    CHECK(display_face_rows(DISPLAY_SMALL) == 9 && display_face_rows(DISPLAY_NAME) == 20, "another height");
}

/** @brief The digits have cut corners and a dark dot between their segments. A sign without segments stays dark. */
static void digits_have_seven_segments(void) {
    static const char *const eight[] = {".######.", "#.####.#", "##....##", "##....##", "##....##", "#......#", "..####..",
                                        "..####..", "#......#", "##....##", "##....##", "##....##", "#.####.#", ".######."};
    static const char *const colon[] = {"..", "..", "..", "##", "##", "..", "..", "..", "..", "##", "##", "..", "..", ".."};
    static const char *const minus[] = {"........", "........", "........", "........", "........", "........", "..####..",
                                        "..####..", "........", "........", "........", "........", "........", "........"};
    writes("8", NUMBER, eight, ROWS_OF(eight));
    writes(":", NUMBER, colon, ROWS_OF(colon));
    writes("-", NUMBER, minus, ROWS_OF(minus));
    CHECK(display_text_columns("12:34", NUMBER, NULL) == 46, "%d columns", display_text_columns("12:34", NUMBER, NULL));
    CHECK(display_text_columns("1 2", NUMBER, NULL) == 30, "a blank has another width than a digit");
    // U+2212 is one sign of three bytes
    CHECK(display_text_columns("−5", NUMBER, NULL) == 19, "%d columns", display_text_columns("−5", NUMBER, NULL));
    CHECK(display_text_columns("", NUMBER, NULL) == 0 && display_face_rows(DISPLAY_NUMBER) == 14, "nothing takes room");
}

/** @brief Letters without a pattern come from the host, with the signs between them, and stand one column apart. */
static void other_letters_come_from_the_host(void) {
    asked.calls = 0;
    CHECK(display_text_columns("AB", SMALL, &BLOCKS) == 11 && asked.calls == 0, "the host was asked for known letters");
    // "東, 京" is one stretch of 8 bytes, " A" are two cells
    CHECK(display_text_columns("東, 京 A", SMALL, &BLOCKS) == 8 * HOST_COLUMNS + 1 + 11, "%d columns",
          display_text_columns("東, 京 A", SMALL, &BLOCKS));
    CHECK(strcmp(asked.text, "東, 京") == 0, "asked for %s", asked.text);
    CHECK(asked.size == 10.0F && asked.rows == 9 && asked.baseline == 7, "size %g in %d rows on %d", (double)asked.size,
          asked.rows, asked.baseline);
    (void)display_text_columns("東", NAME, &BLOCKS);
    CHECK(asked.size == 18.0F && asked.rows == 20 && asked.baseline == 15, "size %g in %d rows on %d", (double)asked.size,
          asked.rows, asked.baseline);
    // At the end of a text the signs belong to the letters of the host
    (void)display_text_columns("A 東!", TINY, &BLOCKS);
    CHECK(strcmp(asked.text, "東!") == 0 && asked.size == 8.5F, "asked for %s", asked.text);
}

/** @brief Without a host such letters take no room, and neither does the gap in front of them. */
static void without_a_host_other_letters_are_missing(void) {
    CHECK(display_text_columns("東A", SMALL, NULL) == 5, "%d columns without a host", display_text_columns("東A", SMALL, NULL));
    CHECK(display_text_columns("A東", SMALL, NULL) == 5, "%d columns without a host", display_text_columns("A東", SMALL, NULL));
}

/** @brief What a whole text from the host needs: both directions, or a Latin letter whose mark no pattern has. */
static void some_texts_come_in_one_piece(void) {
    static const char *const whole[] = {"Kan 11 חדשות", "Tiếng Việt", "abc x\xCC\x81"};
    for (size_t index = 0U; index < sizeof whole / sizeof *whole; index++) {
        (void)display_text_columns(whole[index], SMALL, &BLOCKS);
        CHECK(strcmp(asked.text, whole[index]) == 0, "asked for %s", asked.text);
    }
    asked.calls = 0;
    (void)display_text_columns("Tiếng Việt", NAME, &BLOCKS);
    CHECK(asked.calls == 0, "the large letters have Vietnamese");
}

/** @brief Signs nobody sees take no room, and every blank is one. */
static void unseen_signs_take_no_room(void) {
    CHECK(display_text_columns("A\xC2\xAD\xE2\x80\x8B"
                               "B",
                               SMALL, &BLOCKS) == 11,
          "an unseen sign takes room");
    CHECK(display_text_columns("A\xE2\x80\x83"
                               "B",
                               SMALL, &BLOCKS) == 17,
          "a wide blank is no blank");
    CHECK(display_text_columns("€\xEF\xB8\x8E", SMALL, &BLOCKS) == 5, "the choice of a look takes room");
    // The key 1 of a phone is a digit with two signs, of which one is seen
    (void)display_text_columns("1\xEF\xB8\x8F\xE2\x83\xA3", SMALL, &BLOCKS);
    CHECK(strcmp(asked.text, "1\xEF\xB8\x8F\xE2\x83\xA3") == 0, "asked for %s", asked.text);
}

/**
 * @brief Shortens a text.
 * @param text      the text
 * @param columns   the room
 * @param lettering its lettering
 * @param expected  what has to be left
 */
static void cuts(const char *text, int columns, display_lettering lettering, const char *expected) {
    char cut[DRAWN] = "";
    CHECK(display_text_cut(text, columns, lettering, &BLOCKS, cut, sizeof cut), "%s was refused", text);
    CHECK(strcmp(cut, expected) == 0, "%s in %d columns became %s", text, columns, cut);
}

/** @brief A long text ends in an ellipsis, behind a whole letter. */
static void long_texts_are_shortened(void) {
    cuts("ABC", 17, SMALL, "ABC");
    cuts("ABCD", 17, SMALL, "AB…");
    cuts("ABCD", 1, SMALL, "…");
    cuts("", 1, SMALL, "");
    cuts("ÄÖÜä", 17, SMALL, "ÄÖ…");
    cuts("123456", 1, NUMBER, "123456");
    // Behind letters of the host the ellipsis is one of them, with three bytes. Four letters are then too many
    cuts("абвгд", 39, SMALL, "абв…");
    char small[4] = "abc";
    CHECK(!display_text_cut("AB", 1, SMALL, NULL, small, sizeof small) && strcmp(small, "abc") == 0, "%s", small);
}

/** @brief A text of the host that is too wide to be drawn is still measured and shortened. */
static void an_endless_text_is_shortened(void) {
    static const char letter[] = "я";
    static char text[2 * ENDLESS + 1];
    static char cut[sizeof text + 4U];
    for (size_t at = 0U; at < sizeof text - 1U; at++) {
        text[at] = letter[at % 2U];
    }
    CHECK(display_text_cut(text, 39, SMALL, &BLOCKS, cut, sizeof cut) && strcmp(cut, "яяя…") == 0, "it became %.20s", cut);
}

/** @brief The first letter decides from where a text is read. */
static void the_first_letter_decides_the_direction(void) {
    CHECK(display_text_from_the_right("חדשות") && display_text_from_the_right("1. „حلقة“"), "read from the left");
    CHECK(display_text_from_the_right("🎧 (3) שלום abc"), "a picture decided");
    CHECK(!display_text_from_the_right("Kan חדשות") && !display_text_from_the_right("Ж שלום") &&
              !display_text_from_the_right("123"),
          "read from the right");
}

/** @brief A short text rests where the line wants it, and a long one runs. */
static void a_long_line_runs(void) {
    display_run run = {0};
    display_line line = {20, DISPLAY_LEFT, false, false};
    display *picture = display_open_line("AB", &line, SMALL, DISPLAY_AMBER, NULL, &run);
    CHECK(display_columns(picture) == 11 && display_rows(picture) == 9 && run.start == 0 && run.steps == 0, "start %d",
          run.start);
    display_close(picture);
    line.alignment = DISPLAY_CENTER;
    display_close(display_open_line("AB", &line, SMALL, DISPLAY_AMBER, NULL, &run));
    CHECK(run.start == 4, "start %d", run.start);
    line.alignment = DISPLAY_RIGHT;
    display_close(display_open_line("AB", &line, SMALL, DISPLAY_AMBER, NULL, &run));
    CHECK(run.start == 9, "start %d", run.start);
    // 29 columns, a gap of 30, and the text again
    picture = display_open_line("ABCDE", &line, SMALL, DISPLAY_AMBER, NULL, &run);
    CHECK(display_columns(picture) == 88 && run.start == 0 && run.steps == 59 && run.forward == -1, "%d columns, %d steps",
          display_columns(picture), run.steps);
    CHECK(dot_at(picture, 0, 1) == dot_at(picture, 59, 1) && dot_at(picture, 59, 1) != 0U && dot_at(picture, 40, 1) == 0U,
          "the text does not come again");
    display_close(picture);
    line.still = true;
    picture = display_open_line("ABCDE", &line, SMALL, DISPLAY_AMBER, NULL, &run);
    CHECK(display_columns(picture) == 17 && run.steps == 0 && run.start == 3, "%d columns from %d", display_columns(picture),
          run.start);
    display_close(picture);
}

/** @brief Texts read from the right run the other way and rest at their beginning. */
static void a_line_from_the_right_runs_back(void) {
    display_run run = {0};
    const display_line line = {20, DISPLAY_LEFT, false, true};
    // Four letters of two bytes
    display *picture = display_open_line("שלום", &line, SMALL, DISPLAY_BLUE, &BLOCKS, &run);
    const int columns = 8 * HOST_COLUMNS;
    CHECK(display_rows(picture) == 2 * columns + 30 && display_columns(picture) == 9, "%d by %d", display_columns(picture),
          display_rows(picture));
    CHECK(run.steps == columns + 30 && run.forward == 1 && run.start == 20 - columns - run.steps, "start %d", run.start);
    CHECK(display_run_place(run, 0.0) == run.start && display_run_place(run, 2.49) == run.start, "it does not rest");
    CHECK(display_run_place(run, 2.51) == run.start + 1 && display_run_place(run, 2.51 + 1.0) == run.start + 23, "place %d",
          display_run_place(run, 3.51));
    CHECK(display_run_place(run, display_run_time(run.steps + 1) + 1.0) == run.start, "it does not begin again");
    CHECK(display_run_time(0) == 0.0 && display_run_time(1) == 2.5, "the first step at %g", display_run_time(1));
    display_close(picture);
}

/** @brief A line that runs down has its lettering turned by a quarter to the right. */
static void a_line_may_run_down(void) {
    display_run run = {0};
    const display_line line = {9, DISPLAY_LEFT, true, true};
    display *picture = display_open_line("g", &line, SMALL, DISPLAY_BLUE, NULL, &run);
    CHECK(display_columns(picture) == 9 && display_rows(picture) == 5, "%d by %d", display_columns(picture),
          display_rows(picture));
    // The tail of the letter, its lowest row, lies on the left
    static const char *const letter[] = {"...###...", "#.#...#..", "#.#...#..", "#.#...#..", ".######.."};
    shows(picture, "g turned", letter, ROWS_OF(letter));
    display_close(picture);
}

/** @brief A picture appears only within its area. */
static void a_picture_stays_in_its_area(void) {
    static const char *const seen[] = {"......", ".##...", ".##...", "......"};
    display *shown = display_open(6, 4, DISPLAY_BLUE);
    display *source = display_open(4, 4, DISPLAY_AMBER);
    display_light(source, (display_area){0, 0, 4, 4}, DISPLAY_NORMAL, 1.0);
    display_show(shown, (display_area){1, 1, 2, 2}, source, -1, -2);
    shows(shown, "a part", seen, ROWS_OF(seen));
    CHECK(dot_at(shown, 1, 1) == 0xFFD7A84CU, "another color %08X", (unsigned)dot_at(shown, 1, 1));
    display_show(shown, (display_area){1, 1, 2, 2}, source, INT32_MIN, INT32_MAX);
    display_show(shown, (display_area){5, 0, INT32_MAX, 1}, source, 0, 0);
    CHECK(dot_at(shown, 5, 0) != 0U && dot_at(shown, 4, 0) == 0U, "an area at the edge");
    display_close(source);
    display_close(shown);
}

void test_display(void) {
    a_display_has_a_size();
    commands_light_their_dots();
    tones_have_their_colors();
    letterings_look_as_they_were_drawn();
    digits_have_seven_segments();
    other_letters_come_from_the_host();
    without_a_host_other_letters_are_missing();
    some_texts_come_in_one_piece();
    unseen_signs_take_no_room();
    long_texts_are_shortened();
    an_endless_text_is_shortened();
    the_first_letter_decides_the_direction();
    a_long_line_runs();
    a_line_from_the_right_runs_back();
    a_line_may_run_down();
    a_picture_stays_in_its_area();
}
