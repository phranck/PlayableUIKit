/**
 * @file test-analyzer.c
 * @brief The four styles of an analyzer: for a known sound they give the pictures of the design, in every size, and in silence
 * they come to rest.
 */
#include "../Sample/checksum.h"
#include "check.h"
#include <displays/levels.h>
#include <inttypes.h>
#include <kit/number.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

/** @brief Pictures of the known sound in a second. */
#define PICTURES_A_SECOND 64.0
/** @brief When the known sound begins, in seconds. */
#define BEGINNING 10.0
/** @brief Dots that stay free at every edge in the design. */
#define INSET 3
/** @brief The fewest rows of a display with an analyzer. */
#define FEWEST_ROWS 13
/** @brief The most. */
#define MOST_ROWS 79
/** @brief Columns of the widest display in these tests, more than a wave has samples. */
#define MOST_COLUMNS 1100
/** @brief Samples a host hands over that are older than the kit reads. */
#define EARLIER 1500
/** @brief The longest time until a silent analyzer rests, in seconds. */
#define REST 3.5
/** @brief The styles. */
static const display_style STYLES[] = {DISPLAY_FROM_FLOOR, DISPLAY_FROM_MIDDLE, DISPLAY_OSCILLOSCOPE, DISPLAY_WATERFALL};

/** @brief The size of a display. */
typedef struct {
    int columns; /**< @brief Its width in dots. */
    int rows;    /**< @brief Its height in dots. */
} size;

/** @brief The sizes of the recorded pictures. */
static const size SIZES[] = {{167, 13}, {61, 20}, {196, 27}, {240, 46}, {131, 64}, {306, 79}};

/** @brief Checksums of a style at a moment of the known sound. */
typedef struct {
    display_style style;            /**< @brief The style. */
    int picture;                    /**< @brief The number of the picture, from 0. */
    uint64_t sums[UI_COUNT(SIZES)]; /**< @brief Checksum of the dots for each entry in `SIZES`. */
} recorded_picture;

/** @brief The pictures of the design. Its own code drew them from the same known sound, so they do not come from the kit. */
static const recorded_picture RECORDED[] = {
    {DISPLAY_FROM_FLOOR,
     0,
     {0xCE643061F0864E23, 0xEA24E8140D4720A7, 0x89C7F688FE0AAF47, 0x9E050D341B763A71, 0x6C2586EF36A75140, 0x267D9C547E5CD567}},
    {DISPLAY_FROM_MIDDLE,
     0,
     {0xCD87E4EE6F497EE1, 0x02940D6A30312D21, 0xC3B8F7C0FCFBF2F5, 0xA52CB5D8181CC731, 0xAA47491931FA2BE9, 0x3FE35A57FE12DD51}},
    {DISPLAY_OSCILLOSCOPE,
     0,
     {0x80F6234DC7EA0B13, 0x0243A74FE30B2EDE, 0x8DEC61EE2D3E8A2E, 0x7829E81F982579F2, 0xB68C1947401C118A, 0xFE1A4BD77DA73723}},
    {DISPLAY_WATERFALL,
     0,
     {0x7DB6296A7DAD7F3E, 0xB7FA877768AB7664, 0xF032003403078AA5, 0x4826AB7CBAA95B0E, 0x7F39B5CC8FA5074A, 0xF0F120C776129D17}},
    {DISPLAY_FROM_FLOOR,
     21,
     {0x29ECA2882CAD6B82, 0x8E0ABCC72AC8A634, 0xB690BAB0DE4153FF, 0xB4277038CBD03ABA, 0xDC7894F12D21E930, 0xE9C5DCA612CF5C9D}},
    {DISPLAY_FROM_MIDDLE,
     21,
     {0x600D55EEA88A5E01, 0xBEF6513BDB205701, 0xF72BFA7525D3766D, 0x72143E7CAD9EC6A9, 0x796FC2D14CA317F9, 0x5D72ABD744583601}},
    {DISPLAY_OSCILLOSCOPE,
     21,
     {0xEE650B41D5CCBCDE, 0x0A190B9A8CA54A89, 0x10455EFA2F3AF9AD, 0xFBBC5CD1F5A51115, 0x9F5E582654C6155E, 0xF326384D023FE16A}},
    {DISPLAY_WATERFALL,
     21,
     {0x1BDF4819A26211CF, 0x6E2B5C614D67B092, 0x7A33C5370E3376F8, 0x48A931EBB59E009A, 0x3225508017D48A3A, 0x15201D3A2A77687F}},
    {DISPLAY_FROM_FLOOR,
     200,
     {0xD213BAE0FACDC632, 0x001237B9BDE90A1E, 0xE5A04ED016EFA7EF, 0xD5D4797CDCB53AAF, 0xA3DD8F650BE8000D, 0x3A8EBFEA092C5517}},
    {DISPLAY_FROM_MIDDLE,
     200,
     {0x59E86E63EB9FB31D, 0x3337A9246571160D, 0x1CDE8CA7E1C63689, 0x204158B051C42BA5, 0x1AF674A070328F31, 0x26F8E7C56D902AB1}},
    {DISPLAY_OSCILLOSCOPE,
     200,
     {0xB771AF2299E15B8B, 0x021EF60354DCDF09, 0x93FF34E8BA12179A, 0x44599383E907E335, 0xD2D913F63438D5C8, 0x628A057352F655A7}},
    {DISPLAY_WATERFALL,
     200,
     {0x25E6F76EE06B1E17, 0xDF4C88CAEF779A5D, 0x425160CD3F944948, 0xDC9313857F9D7F13, 0xF39867A7739F30E7, 0xC7309596B1496FBC}},
};

/** @brief A sound with everything that is shown of it. */
typedef struct {
    display_history history; /**< @brief Its waves and spectra. */
    display_levels levels;   /**< @brief Its levels. */
} analyzed;

/**
 * @brief Stops the tests before a failed allocation can be used as a display or sound.
 * @param memory the result of the allocation, or `NULL` on failure
 * @return the allocated object, which the caller releases
 */
static void *require_allocation(void *memory) {
    if (memory == NULL) {
        (void)fputs("error: There is no memory left for the tests.\n", stderr);
        exit(EXIT_FAILURE);
    }
    return memory;
}

/**
 * @brief Begins without any sound.
 * @return the sound, which free() releases
 */
static analyzed *open_analyzed(void) {
    analyzed *const sound = require_allocation(calloc(1U, sizeof *sound));
    sound->levels.count = DISPLAY_MOST_BANDS;
    return sound;
}

/**
 * @brief Advances the sound and its history together.
 * @param sound the measured sound
 * @param time seconds on the host clock
 * @param sounding `false` for a pause
 * @return `true` while a reading or its history remains active
 */
static bool advance(analyzed *sound, double time, bool sounding) {
    return display_levels_advance_with_history(&sound->levels, &sound->history, time, sounding);
}

/**
 * @brief A wave with straight sides. Its values are exact in every number format.
 * @param place  the place in it
 * @param length after how many places it repeats, an even number
 * @return 0 to 1
 */
static float swing(int place, int length) {
    const int at = place % length;
    const int half = length / 2;
    return (float)(at < half ? at : length - at) / (float)half;
}

/**
 * @brief Lets the known sound go on by a picture. No band falls faster than a bar, so the bars are the readings themselves.
 * @param sound   the sound
 * @param picture the number of the picture, from 0
 */
static void play(analyzed *sound, int picture) {
    float reading[DISPLAY_MOST_BANDS];
    for (int band = 0; band < DISPLAY_MOST_BANDS; band++) {
        reading[band] = swing(band * 11 + picture, 128);
    }
    float samples[DISPLAY_HEARD_SAMPLES];
    for (int index = 0; index < DISPLAY_HEARD_SAMPLES; index++) {
        samples[index] =
            0.75F * (swing(index + picture * 137, 256) - 0.5F) + 0.5F * (swing(index * 5 + picture * 31, 512) - 0.5F);
    }
    display_levels_take(&sound->levels, reading, DISPLAY_MOST_BANDS);
    display_history_hear(&sound->history, samples, DISPLAY_HEARD_SAMPLES);
    CHECK(advance(sound, BEGINNING + (double)picture / PICTURES_A_SECOND, true), "nothing shows");
}

/**
 * @brief The checksum of a picture.
 * @param levels the sound
 * @param history its history, or `NULL` for a host with bars only
 * @param style  the style
 * @param of     the size of the display
 * @return the checksum of its dots
 */
static uint64_t sum_of(const display_levels *levels, const display_history *history, display_style style, size of) {
    display *const shown = require_allocation(display_open(of.columns, of.rows, DISPLAY_BLUE));
    display_draw_analyzer_style(shown, INSET, levels, NULL, style, history);
    const uint64_t sum = checksum(CHECKSUM_START, display_dots(shown), (size_t)of.columns * (size_t)of.rows * UI_PIXEL_BYTES);
    display_close(shown);
    return sum;
}

/** @brief The same sound gives the pictures of the design in every style, from the first one on. */
static void a_known_sound_looks_as_designed(void) {
    analyzed *const sound = open_analyzed();
    int played = 0;
    for (int index = 0; index < UI_COUNT(RECORDED); index++) {
        const recorded_picture *const row = &RECORDED[index];
        while (played <= row->picture) {
            play(sound, played);
            played++;
        }
        for (int each = 0; each < UI_COUNT(SIZES); each++) {
            const uint64_t sum = sum_of(&sound->levels, &sound->history, row->style, SIZES[each]);
            CHECK(sum == row->sums[each], "0x%016" PRIX64 " for style %d, picture %d, %d by %d dots", sum, (int)row->style,
                  row->picture, SIZES[each].columns, SIZES[each].rows);
        }
    }
    free(sound);
}

/**
 * @brief Whether a dot is lit.
 * @param shown  the display
 * @param column its column
 * @param row    its row
 * @return true when a command has lit it
 */
static bool is_lit(const display *shown, int column, int row) {
    const size_t at = (size_t)(row * display_columns(shown) + column) * UI_PIXEL_BYTES;
    return display_dots(shown)[at + UI_PIXEL_BYTES - 1U] != 0U;
}

/**
 * @brief Counts the lit dots outside of an area.
 * @param shown the display
 * @param area  the area
 * @return their number
 */
static int lit_outside(const display *shown, display_area area) {
    int lit = 0;
    for (int row = 0; row < display_rows(shown); row++) {
        for (int column = 0; column < display_columns(shown); column++) {
            const bool inside =
                column >= area.column && column < area.column + area.columns && row >= area.row && row < area.row + area.rows;
            lit += !inside && is_lit(shown, column, row) ? 1 : 0;
        }
    }
    return lit;
}

/** @brief Pictures of sound before checking the edges or letting the analyzer fall silent. */
#define PLAYED_PICTURES 90

/**
 * @brief Fills the history with waves and spectra of the known sound.
 * @return the sound at the start of picture `PLAYED_PICTURES`, which the caller releases with `free()`
 */
static analyzed *playing_sound(void) {
    analyzed *const sound = open_analyzed();
    for (int picture = 0; picture < PLAYED_PICTURES; picture++) {
        play(sound, picture);
    }
    return sound;
}

/**
 * @brief Only the waterfall may reach the edges of the display.
 * @param sound   the known sound with its history
 * @param columns width in dots
 * @param rows    height in dots
 * @param style   the analyzer style to check
 */
static void check_edges(const analyzed *sound, int columns, int rows, display_style style) {
    const bool falls = style == DISPLAY_WATERFALL;
    const display_area within =
        falls ? (display_area){0, 0, columns, rows} : (display_area){INSET, INSET, columns - 2 * INSET, rows - 2 * INSET};
    display *const shown = require_allocation(display_open(columns, rows, DISPLAY_BLUE));
    display_draw_analyzer_style(shown, INSET, &sound->levels, NULL, style, &sound->history);
    const int lit = lit_outside(shown, within);
    CHECK(lit == 0, "%d dots of style %d lie outside in %d by %d", lit, (int)style, columns, rows);
    CHECK(!falls || columns < 4 || lit_outside(shown, (display_area){0}) > 0, "no waterfall in %d by %d", columns, rows);
    display_close(shown);
}

/** @brief Every style stays within its edges, at every height and at every width, also at one without room for it. */
static void every_size_keeps_its_edges(void) {
    analyzed *const sound = playing_sound();
    for (int columns = 1; columns <= MOST_COLUMNS; columns += columns < 2 * MOST_ROWS ? 1 : 97) {
        for (int rows = 1; rows <= MOST_ROWS + 2; rows++) {
            for (int index = 0; index < UI_COUNT(STYLES); index++) {
                check_edges(sound, columns, rows, STYLES[index]);
            }
        }
    }
    free(sound);
}

/**
 * @brief The row of the only lit dot of a column.
 * @param shown  the display
 * @param column the column
 * @return the row, or -1 for none or several
 */
static int only_row_of(const display *shown, int column) {
    int found = -1;
    for (int row = 0; row < display_rows(shown); row++) {
        if (is_lit(shown, column, row)) {
            if (found >= 0) {
                return -1;
            }
            found = row;
        }
    }
    return found;
}

/** @brief The wave begins where it rises to its highest peak. Loud samples are pressed together, and few ones follow silence. */
static void the_wave_has_its_place(void) {
    analyzed *const sound = open_analyzed();
    display *const shown = require_allocation(display_open(DISPLAY_SHOWN_SAMPLES / 8, 41, DISPLAY_BLUE));
    float samples[EARLIER + DISPLAY_HEARD_SAMPLES];
    // A rise to a swing of 256 samples, after which the wave stays below the middle. What is louder before is too old to count
    for (int index = 0; index < UI_COUNT(samples); index++) {
        const int heard = index - EARLIER;
        samples[index] = heard >= 600 && heard < 856 ? 0.5F : -0.5F;
        samples[index] = heard < 0 ? 1.0F : samples[index];
    }
    display_levels_take(&sound->levels, (const float[DISPLAY_MOST_BANDS]){1.0F}, DISPLAY_MOST_BANDS);
    display_history_hear(&sound->history, samples, UI_COUNT(samples));
    (void)advance(sound, BEGINNING, true);
    display_draw_analyzer_style(shown, 0, &sound->levels, NULL, DISPLAY_OSCILLOSCOPE, &sound->history);
    // tanh(2.2 * 0.5) is 0.80, which is 16 of the 20 rows to either side of row 20
    CHECK(only_row_of(shown, 1) == 4 && only_row_of(shown, 31) == 4, "rows %d and %d", only_row_of(shown, 1),
          only_row_of(shown, 31));
    CHECK(only_row_of(shown, 33) == 36 && only_row_of(shown, 127) == 36, "rows %d and %d", only_row_of(shown, 33),
          only_row_of(shown, 127));
    // Two samples are the last ones, and all before them is silence
    display_clear(shown);
    display_history_hear(&sound->history, (const float[]){0.5F, 0.5F}, 2);
    (void)advance(sound, BEGINNING, true);
    display_draw_analyzer_style(shown, 0, &sound->levels, NULL, DISPLAY_OSCILLOSCOPE, &sound->history);
    CHECK(only_row_of(shown, 1) == 20 && is_lit(shown, 127, 4), "row %d", only_row_of(shown, 1));
    display_close(shown);
    free(sound);
}

/** @brief A sample that is no finite number counts as silence. */
static void a_broken_sample_is_silent(void) {
    analyzed *const sound = open_analyzed();
    const float broken[] = {NAN, INFINITY, -INFINITY};
    float samples[DISPLAY_HEARD_SAMPLES];
    for (int index = 0; index < DISPLAY_HEARD_SAMPLES; index++) {
        samples[index] = broken[index % UI_COUNT(broken)];
    }
    const uint64_t silent = sum_of(&sound->levels, &sound->history, DISPLAY_OSCILLOSCOPE, SIZES[2]);
    display_levels_take(&sound->levels, (const float[DISPLAY_MOST_BANDS]){1.0F}, DISPLAY_MOST_BANDS);
    display_history_hear(&sound->history, samples, DISPLAY_HEARD_SAMPLES);
    (void)advance(sound, BEGINNING, true);
    CHECK(sum_of(&sound->levels, &sound->history, DISPLAY_OSCILLOSCOPE, SIZES[2]) == silent, "broken samples show");
    free(sound);
}

/**
 * @brief In silence everything runs out. Then no picture changes any more, whether the host goes on or not.
 * @param sounding false for a pause, true for a silent passage
 * @param heard    whether the host hands over its silent samples. Otherwise the last wave is a loud one
 */
static void silence_comes_to_rest(bool sounding, bool heard) {
    analyzed *const sound = playing_sound();
    int picture = PLAYED_PICTURES;
    const float silence[DISPLAY_HEARD_SAMPLES] = {0.0F};
    const int last = picture + (int)(REST * PICTURES_A_SECOND);
    bool shows = true;
    for (; shows && picture < last; picture++) {
        if (heard) {
            display_history_hear(&sound->history, silence, DISPLAY_HEARD_SAMPLES);
        }
        shows = advance(sound, BEGINNING + (double)picture / PICTURES_A_SECOND, sounding);
    }
    CHECK(!shows, "something shows after %g seconds", REST);
    uint64_t sums[UI_COUNT(STYLES)];
    for (int index = 0; index < UI_COUNT(STYLES); index++) {
        sums[index] = sum_of(&sound->levels, &sound->history, STYLES[index], SIZES[2]);
    }
    for (int later = picture; later < picture + 20; later++) {
        CHECK(!advance(sound, BEGINNING + (double)later / PICTURES_A_SECOND, sounding), "something shows again");
    }
    // The waterfall has stopped on its way, and all of its curves have sunk to their floors
    analyzed *const never = open_analyzed();
    never->history.time = sound->history.time;
    for (int index = 0; index < UI_COUNT(STYLES); index++) {
        const uint64_t sum = sum_of(&sound->levels, &sound->history, STYLES[index], SIZES[2]);
        CHECK(sum == sums[index], "style %d moves in silence", (int)STYLES[index]);
        CHECK(sum == sum_of(&never->levels, &never->history, STYLES[index], SIZES[2]), "something is left in style %d",
              (int)STYLES[index]);
    }
    free(never);
    free(sound);
}

/** @brief Nothing moves before the first sound, and clearing forgets all of it. */
static void nothing_shows_without_a_sound(void) {
    analyzed *const sound = open_analyzed();
    CHECK(!advance(sound, BEGINNING, true), "something shows at the beginning");
    play(sound, 1);
    display_levels_clear_with_history(&sound->levels, &sound->history);
    CHECK(!advance(sound, BEGINNING + 1.0, true), "something shows after clearing");
    const display_levels bare = {.count = DISPLAY_MOST_BANDS};
    for (int index = 0; index < UI_COUNT(STYLES); index++) {
        CHECK(sum_of(&bare, NULL, STYLES[index], SIZES[2]) == sum_of(&sound->levels, &sound->history, STYLES[index], SIZES[2]),
              "style %d differs without a history", (int)STYLES[index]);
    }
    free(sound);
}

/** @brief A pause drops pending readings. The last audible wave keeps falling until fresh samples arrive. */
static void only_fresh_samples_restore_the_wave(void) {
    analyzed *const sound = open_analyzed();
    display_levels *const levels = &sound->levels;
    const int last = DISPLAY_SHOWN_SAMPLES - 1;
    display_levels_take(levels, (const float[]){1.0F}, 1);
    display_history_hear(&sound->history, (const float[]){1.0F}, 1);
    (void)advance(sound, BEGINNING, true);

    display_levels_take(levels, (const float[]){1.0F}, 1);
    display_history_hear(&sound->history, (const float[]){-1.0F}, 1);
    (void)advance(sound, BEGINNING + 0.1, false);
    CHECK(sound->history.heard[last] > 0.0F, "muted samples replaced the audible wave");
    CHECK(fabs(sound->history.strength - 0.74) < 1.0e-5, "the wave did not fall during the pause");

    (void)advance(sound, BEGINNING + 0.2, true);
    CHECK(sound->history.heard[last] > 0.0F, "muted samples returned after the pause");
    CHECK(fabs(sound->history.strength - 0.48) < 1.0e-5, "the wave rose without new samples");

    display_history_hear(&sound->history, (const float[]){-1.0F}, 1);
    (void)advance(sound, BEGINNING + 0.3, true);
    CHECK(sound->history.heard[last] < 0.0F && sound->history.strength == 1.0, "fresh samples did not restore the wave");
    free(sound);
}

/** @brief Samples can sustain a wave even when no band is strong enough to keep the waterfall running. */
static void a_quiet_wave_survives_quiet_bands(void) {
    analyzed *const sound = open_analyzed();
    const float quiet = 0.01F;
    const int last = DISPLAY_SHOWN_SAMPLES - 1;
    const int pictures = (int)(REST * PICTURES_A_SECOND);
    for (int picture = 0; picture <= pictures; picture++) {
        const float sample = picture == 1 ? 1.0F : quiet;
        display_levels_take(&sound->levels, &sample, 1);
        display_history_hear(&sound->history, &sample, 1);
        const bool active = advance(sound, BEGINNING + (double)picture / PICTURES_A_SECOND, true);
        if (picture == 0 || picture == pictures) {
            CHECK(active && sound->history.heard[last] == quiet && sound->history.strength == 1.0,
                  "quiet wave lost at picture %d", picture);
        }
    }
    free(sound);
}

void test_analyzer(void) {
    a_quiet_wave_survives_quiet_bands();
    only_fresh_samples_restore_the_wave();
    a_known_sound_looks_as_designed();
    every_size_keeps_its_edges();
    the_wave_has_its_place();
    a_broken_sample_is_silent();
    silence_comes_to_rest(false, false);
    silence_comes_to_rest(true, true);
    silence_comes_to_rest(true, false);
    nothing_shows_without_a_sound();
}
