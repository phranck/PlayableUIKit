/**
 * @file test-progress.c
 * @brief The time and chapter of an episode, including jumps to a chapter boundary.
 */
#include "check.h"
#include <assemblies/progress.h>
#include <kit/number.h>
#include <math.h>
#include <string.h>

/** @brief Whole seconds pass from minutes to hours without rounding a fraction into the next second. */
static void the_clock_shows_whole_seconds(void) {
    CHECK(strcmp(assembly_clock_text(-1.0).text, "0:00") == 0, "negative time");
    CHECK(strcmp(assembly_clock_text(5.75).text, "0:05") == 0, "first minute");
    CHECK(strcmp(assembly_clock_text(3599.99).text, "59:59") == 0, "short of an hour");
    CHECK(strcmp(assembly_clock_text(3600.0).text, "1:00:00") == 0, "one hour");
    CHECK(strcmp(assembly_clock_text(3600123.0).text, "1000:02:03") == 0, "long duration");
    CHECK(strcmp(assembly_clock_text(INFINITY).text, "0:00") == 0, "unknown duration");
    CHECK(strcmp(assembly_clock_text(0x1p64).text, "0:00") == 0, "duration beyond the range of seconds");
}

/** @brief A jump can land half a second early. The last chapter at that start wins. */
static void a_jump_finds_its_chapter(void) {
    const assembly_chapter chapters[] = {{10.0, "Opening"}, {20.0, "Break"}, {20.0, "After the break"}, {80.0, "End"}};
    const assembly_timeline timeline = {.chapters = chapters, .count = UI_COUNT(chapters), .length = 100.0};
    CHECK(assembly_chapter_at(&timeline, 9.49) == 0, "before the first chapter");
    CHECK(assembly_chapter_at(&timeline, 9.5) == 1, "jump to the opening");
    CHECK(assembly_chapter_at(&timeline, 19.49) == 1, "still in the opening");
    CHECK(assembly_chapter_at(&timeline, 19.5) == 3, "the last of two chapters at the same time");
    CHECK(assembly_chapter_at(&timeline, timeline.length) == timeline.count, "at the end");
    CHECK(assembly_chapter_at(&(assembly_timeline){0}, 0.0) == 0, "no chapters");
    CHECK(assembly_chapter_at(NULL, 10.0) == 0, "no episode");
    CHECK(assembly_chapter_at(&timeline, INFINITY) == 0, "invalid position");
}

/** @brief A place in a chapter stays inside that chapter and counts from the beginning of the episode. */
static void a_place_in_a_chapter_is_a_time_in_the_episode(void) {
    const assembly_chapter chapters[] = {{.start = 0.0}, {.start = 100.0}, {.start = 300.0}};
    assembly_timeline timeline = {.chapters = chapters, .count = UI_COUNT(chapters), .length = 1000.0};
    const assembly_span middle = assembly_chapter_span(&timeline, 2);
    CHECK(assembly_position_in_span(middle, 0.25) == 150.0, "a quarter into the middle chapter");
    CHECK(assembly_position_in_span(middle, -1.0) == 100.0, "before the beginning");
    CHECK(assembly_position_in_span(middle, 2.0) == 300.0, "past the end");
    CHECK(assembly_position_in_span(middle, NAN) == 100.0, "no position");
    CHECK(assembly_position_in_span(assembly_chapter_span(&timeline, 3), 0.5) == 650.0, "middle of the last chapter");
    timeline.length = 0.0;
    CHECK(assembly_chapter_span(&timeline, 2).length == 200.0, "the next chapter gives an end");
    CHECK(assembly_position_in_span(assembly_chapter_span(&timeline, 3), 1.0) == 300.0, "unknown end");
    CHECK(assembly_chapter_span(&timeline, 0).length == 0.0 && assembly_chapter_span(&timeline, 4).length == 0.0, "no chapter");
}

/** @brief The nearest step changes at its midpoint, whether the span is a whole episode or a sample. */
static void progress_has_whole_steps(void) {
    const assembly_span sample = {120.0, 100.0};
    const assembly_progress quarter = assembly_progress_at(sample, 145.0, 200);
    CHECK(quarter.share == 0.25 && quarter.step == 50 && quarter.wait == 0.25, "a quarter into a sample");
    const assembly_progress half = assembly_progress_at(sample, 145.25, 200);
    CHECK(half.step == 51 && half.wait == 0.5, "a half step rounds up and waits a whole step");
    CHECK(assembly_progress_at(sample, 119.5, 200).step == 0, "before the sample");
    CHECK(assembly_progress_at(sample, 230.0, 200).step == 200, "beyond the sample");
    const assembly_progress still = assembly_progress_at(sample, 170.0, 0);
    CHECK(still.share == 0.5 && still.step == 0 && still.wait == INFINITY, "a fraction without steps");
    const assembly_progress unknown = assembly_progress_at((assembly_span){0}, 150.0, 200);
    CHECK(unknown.share == 0.0 && unknown.step == 0 && unknown.wait == INFINITY, "unknown duration");
    CHECK(assembly_progress_at(sample, NAN, 200).wait == INFINITY, "no time");
}

/** @brief At any speed the first of the clock, the chapter and the whole episode decides when to wake. */
static void the_first_change_sets_the_beat(void) {
    const assembly_progress hidden = {0};
    const assembly_span episode = {.length = 100.0};
    const assembly_progress seek = assembly_progress_at(episode, 10.0, 200);
    const assembly_progress chapter = assembly_progress_at((assembly_span){10.0, 10.0}, 10.0, 50);
    CHECK(fabs(assembly_next_beat(10.0, 2.0, chapter, seek) - 0.07) < 1e-6, "chapter first at double speed");
    CHECK(fabs(assembly_next_beat(10.0, 0.5, hidden, seek) - 0.52) < 1e-6, "seek first at half speed");
    CHECK(fabs(assembly_next_beat(10.9, 1.0, hidden, hidden) - 0.12) < 1e-6, "only the second hand");
    CHECK(assembly_next_beat(10.99, 1.0, hidden, hidden) == 0.05, "even a short step rests");
    CHECK(assembly_next_beat(10.0, 0.0, chapter, seek) == INFINITY, "no clock while paused");
    CHECK(assembly_next_beat(NAN, 1.0, chapter, seek) == INFINITY, "no playback time");
}

/** @brief Chapter starts in a sample retain their episode times. A step shared by several chapters counts once. */
static void a_sample_has_only_its_own_marks(void) {
    const assembly_chapter chapters[] = {{.start = 0.0},  {.start = 20.0}, {.start = 20.1}, {.start = 22.5},
                                         {.start = 22.6}, {.start = 39.9}, {.start = 40.0}, {.start = 50.0}};
    const assembly_timeline timeline = {.chapters = chapters, .count = UI_COUNT(chapters), .length = 60.0};
    const assembly_span sample = {20.0, 20.0};
    int marks[] = {-1, -1, -1};
    CHECK(assembly_chapter_marks(&timeline, sample, 4, NULL, 0) == 3, "three distinct starts in the sample");
    CHECK(assembly_chapter_marks(&timeline, sample, 4, marks, 2) == 3 && marks[2] == -1, "limited space");
    CHECK(assembly_chapter_marks(&timeline, sample, 4, marks, 3) == 3 && marks[0] == 0 && marks[1] == 1 && marks[2] == 4,
          "inside starts can round to either end");
    CHECK(assembly_chapter_marks(&timeline, (assembly_span){40.0, 10.0}, 4, NULL, 0) == 0, "starts on the ends are outside");
    CHECK(assembly_chapter_marks(&timeline, (assembly_span){0}, 4, marks, 3) == 0, "unknown duration");
    CHECK(assembly_chapter_marks(NULL, sample, 4, marks, 3) == 0, "no episode");
}

void test_progress(void) {
    the_clock_shows_whole_seconds();
    a_jump_finds_its_chapter();
    a_place_in_a_chapter_is_a_time_in_the_episode();
    progress_has_whole_steps();
    the_first_change_sets_the_beat();
    a_sample_has_only_its_own_marks();
}
