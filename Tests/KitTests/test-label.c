/**
 * @file test-label.c
 * @brief Words in one line and in several, words of the host, and signs from an outline.
 */
#include "check.h"
#include <controls/label.h>
#include <controls/sign.h>
#include <math.h>
#include <string.h>

/** @brief Pixels per point in these tests. */
#define SCALE 2.0F
/** @brief Width of the labels in points. */
#define WIDTH 100.0F
/** @brief Pixels in a row of a picture. */
#define COLUMNS 200
/** @brief Most rows of a picture. */
#define ROWS 400
/** @brief Height of a line in points. */
#define LINE 20.0F
/** @brief Any time, because nothing here moves. */
#define NOW 100.0
/** @brief A word whose characters the font of these tests lacks. */
#define FOREIGN "\xE3\x81\x82\xE3\x81\x84"
/** @brief How wide the invented host makes each byte, in dots. */
#define HOST_COLUMNS 10

/** @brief Memory of a picture. Only one thread runs these tests. */
static uint32_t pixels[COLUMNS * ROWS];
/** @brief How often the invented host drew something. */
static int host_calls = 0;
/** @brief Bytes of the last line it drew. */
static size_t host_length = 0U;

/**
 * @brief Host that draws a solid block for each byte.
 * @param host     not read
 * @param line     what to draw
 * @param columns  width of the grid
 * @param coverage receives the block
 * @return the columns of all bytes
 */
static int draw_block(void *host, const ui_letters_line *line, int columns, uint8_t *coverage) {
    (void)host;
    host_calls++;
    host_length = line->length;
    if (coverage != NULL) {
        memset(coverage, UINT8_MAX, (size_t)line->rows * (size_t)columns);
    }
    return HOST_COLUMNS * (int)line->length;
}

/**
 * @brief The same host keeps three bytes of every text that is too long.
 * @param host    not read
 * @param line    not read
 * @param columns not read
 * @return three
 */
static size_t fit_three(void *host, const ui_letters_line *line, int columns) {
    (void)host;
    (void)line;
    (void)columns;
    return 3U;
}

/** @brief The invented host. */
static const ui_letters BLOCKS = {draw_block, NULL, fit_three};

/**
 * @brief A label of these tests.
 * @param font its font
 * @param text its words
 * @return the state
 */
static control_label label_of(const ui_font *font, const char *text) {
    return (control_label){.type = {.font = font, .size = 15.0F, .line = LINE}, .text = text, .width = WIDTH};
}

/**
 * @brief Shows a label and paints it.
 * @param view  its view
 * @param state its state
 * @return its part
 */
static ui_part painted(ui_view *view, const control_label *state) {
    CHECK(ui_view_update(view, state, NOW), "a label was refused");
    int count = 0;
    const ui_part *const parts = ui_view_parts(view, &count);
    CHECK(count == 1 && parts[0].name == CONTROL_LABEL_WORDS, "%d parts", count);
    CHECK(ui_view_paint(view, CONTROL_LABEL_WORDS, SCALE, (uint8_t *)pixels), "it was not painted");
    return parts[0];
}

/** @brief The columns of a picture that are printed. */
typedef struct {
    int first; /**< @brief The first one, #COLUMNS when nothing is printed. */
    int last;  /**< @brief The last one, -1 when nothing is printed. */
} extent;

/**
 * @brief Finds the printed columns of the last picture.
 * @param from first row
 * @param to   row behind the last one
 * @return the columns
 */
static extent printed(int from, int to) {
    extent found = {COLUMNS, -1};
    for (int row = from; row < to; row++) {
        for (int column = 0; column < COLUMNS; column++) {
            if (pixels[row * COLUMNS + column] >> 24U > 64U) {
                found.first = column < found.first ? column : found.first;
                found.last = column > found.last ? column : found.last;
            }
        }
    }
    return found;
}

/**
 * @brief A line stands at the left, in the middle or at the right.
 * @param font any font
 */
static void a_line_stands_where_asked(const ui_font *font) {
    ui_view *const view = ui_view_open(control_label_kind(), NULL);
    control_label state = label_of(font, "Audio");
    (void)painted(view, &state);
    const extent left = printed(0, (int)(LINE * SCALE));
    CHECK(left.first < 6 && left.last < COLUMNS / 2, "it reaches from %d to %d", left.first, left.last);
    state.side = CONTROL_RIGHT;
    (void)painted(view, &state);
    const extent right = printed(0, (int)(LINE * SCALE));
    CHECK(right.last > COLUMNS - 6 && right.first > COLUMNS / 2, "it reaches from %d to %d", right.first, right.last);
    state.side = CONTROL_CENTER;
    (void)painted(view, &state);
    const extent middle = printed(0, (int)(LINE * SCALE));
    const int beside = middle.first - (COLUMNS - 1 - middle.last);
    CHECK(beside > -5 && beside < 5, "%d more on one side", beside);
    CHECK(fabsf(control_label_width(&state) * SCALE - (float)(left.last - left.first)) < 9.0F, "it says it is %g wide",
          (double)control_label_width(&state));
    ui_view_close(view);
}

/**
 * @brief A line that is too long ends within its room, and with more lines the label gets as high as they need.
 * @param font any font
 */
static void a_long_text_is_cut_or_wraps(const ui_font *font) {
    ui_view *const view = ui_view_open(control_label_kind(), NULL);
    control_label state = label_of(font, "Neue Folgen im Hintergrund laden");
    ui_part part = painted(view, &state);
    CHECK(fabsf(part.place.h - LINE) < 1e-6F, "one line is %g high", (double)part.place.h);
    CHECK(printed(0, (int)(LINE * SCALE)).last > COLUMNS - 40, "it ends at %d", printed(0, (int)(LINE * SCALE)).last);
    state.wraps = true;
    part = painted(view, &state);
    CHECK(part.place.h > 2.0F * LINE - 1.0F && fabsf(part.place.h - control_label_height(&state)) < 1e-6F, "it is %g high",
          (double)part.place.h);
    const int last = (int)((part.place.h - LINE) * SCALE);
    CHECK(printed(last, last + (int)(LINE * SCALE)).last >= 0, "its last line is empty");
    state.text = "A\n\nB " FOREIGN;
    part = painted(view, &state);
    CHECK(fabsf(part.place.h - 3.0F * LINE) < 1e-6F, "two breaks make it %g high", (double)part.place.h);
    ui_view_close(view);
}

/**
 * @brief The words belong to the host again after an update, and only another state gives another picture.
 * @param font any font
 */
static void words_are_kept(const ui_font *font) {
    char text[] = "Folgen";
    ui_view *const view = ui_view_open(control_label_kind(), NULL);
    control_label state = label_of(font, text);
    const uint32_t first = painted(view, &state).picture;
    CHECK(painted(view, &state).picture == first, "the same label was painted again");
    text[0] = 'W';
    const uint32_t second = painted(view, &state).picture;
    CHECK(second != first, "another word is the same picture");
    state.dimmed = true;
    CHECK(painted(view, &state).picture != second, "a dimmed one is the same picture");
    CHECK(painted(view, &state).aid.role == UI_AID_NONE, "aids read it");
    state.spoken = true;
    CHECK(painted(view, &state).aid.role == UI_AID_TEXT, "aids pass over it");
    ui_view_close(view);
}

/**
 * @brief Characters the font lacks come from the host, once for each state, and a line that is too long is cut where it says.
 * @param font any font without them
 */
static void missing_characters_come_from_the_host(const ui_font *font) {
    ui_view *const view = ui_view_open(control_label_kind(), &BLOCKS);
    control_label state = label_of(font, FOREIGN);
    state.side = CONTROL_RIGHT;
    host_calls = 0;
    (void)painted(view, &state);
    const extent block = printed(0, (int)(LINE * SCALE));
    CHECK(block.first == COLUMNS - 40 && block.last == COLUMNS - 1, "it reaches from %d to %d", block.first, block.last);
    const int calls = host_calls;
    (void)painted(view, &state);
    CHECK(calls > 0 && host_calls == calls, "the host drew %d times and then %d", calls, host_calls);
    state.text = FOREIGN FOREIGN FOREIGN FOREIGN FOREIGN FOREIGN;
    (void)painted(view, &state);
    CHECK(host_length == 6U, "%zu bytes are left of a long text", host_length);
    state.text = "Audio";
    host_calls = 0;
    (void)painted(view, &state);
    CHECK(host_calls == 0, "the host was asked for letters of the font");
    ui_view_close(view);
    ui_view *const alone = ui_view_open(control_label_kind(), NULL);
    state.text = "A" FOREIGN;
    (void)painted(alone, &state);
    CHECK(printed(0, (int)(LINE * SCALE)).last >= 0, "without help even the A is gone");
    ui_view_close(alone);
}

/**
 * @brief Labels nobody can show are refused.
 * @param font any font
 */
static void an_impossible_label_is_refused(const ui_font *font) {
    const control_label good = label_of(font, "OK");
    control_label wrong[] = {good, good, good, good, good, good};
    wrong[0].text = "";
    wrong[1].type.font = NULL;
    wrong[2].type.line = NAN;
    wrong[3].width = 0.0F;
    wrong[4].side = CONTROL_RIGHT;
    wrong[4].wraps = true;
    memset(&wrong[5].ink, 0x11, sizeof wrong[5].ink);
    ui_view *const view = ui_view_open(control_label_kind(), NULL);
    for (int index = 0; index < 6; index++) {
        CHECK(!ui_view_update(view, &wrong[index], NOW), "label %d was shown", index);
    }
    ui_view_close(view);
}

/** @brief A sign lies in the middle, as large as it fits, and a path nobody can read shows nothing. */
static void a_sign_fits_its_surface(void) {
    control_drawing state = {.ink = CONTROL_CAP_INK,
                             .cap = CONTROL_ALARM_CAP,
                             .outline = {"M0 0H10V10H0Z", 10.0F, 10.0F},
                             .width = WIDTH,
                             .height = LINE};
    ui_view *const view = ui_view_open(control_sign_kind(), NULL);
    CHECK(ui_view_update(view, &state, NOW) && ui_view_paint(view, CONTROL_SIGN_SHAPE, SCALE, (uint8_t *)pixels),
          "it was refused");
    const extent square = printed(0, (int)(LINE * SCALE));
    CHECK(square.first == 80 && square.last == 119, "it reaches from %d to %d", square.first, square.last);
    CHECK(pixels[20 * COLUMNS + 100] == 0xFFFFFFFFU, "its middle is 0x%08X", (unsigned)pixels[20 * COLUMNS + 100]);
    state.outline.path = "nonsense";
    CHECK(ui_view_update(view, &state, NOW) && ui_view_paint(view, CONTROL_SIGN_SHAPE, SCALE, (uint8_t *)pixels),
          "it was refused");
    CHECK(printed(0, (int)(LINE * SCALE)).last < 0, "nonsense was drawn");
    state.outline.path = NULL;
    CHECK(!ui_view_update(view, &state, NOW), "a sign without an outline was shown");
    state.outline = (control_outline){"M0 0", 0.0F, 10.0F};
    CHECK(!ui_view_update(view, &state, NOW), "a sign without an area was shown");
    ui_view_close(view);
}

void test_label(const char *assets) {
    ui_font *const font = open_font(assets, "inter.ttf");
    a_line_stands_where_asked(font);
    a_long_text_is_cut_or_wraps(font);
    words_are_kept(font);
    missing_characters_come_from_the_host(font);
    an_impossible_label_is_refused(font);
    a_sign_fits_its_surface();
    ui_font_close(font);
}
