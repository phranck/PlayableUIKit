/**
 * @file values.c
 * @brief Writes the values of the kit that a page needs, so that nobody types them a second time.
 *
 * It is a program of the build and no part of the module. `Scripts/build-web.sh` runs it with the name of each file it writes
 * to `Web/Kit`.
 */
#include "output.h"
#include <books/book.h>
#include <displays/glass.h>
#include <displays/levels.h>
#include <kit/number.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <ui/version.h>

/** @brief Place of a field of `type`, whose fields are all numbers of the same size, counted in numbers. */
#define PLACE(type, field) ((int)(offsetof(type, field) / sizeof(float)))
/** @brief Number of numbers in `type`. */
#define NUMBERS(type) ((int)(sizeof(type) / sizeof(float)))

/** @brief Fields of ::book_layout. A rectangle takes four numbers. */
static const named LAYOUT[] = {
    {"text", PLACE(book_layout, text)},       {"textHeight", PLACE(book_layout, text_height)},
    {"actions", PLACE(book_layout, actions)}, {"centered", PLACE(book_layout, centered)},
    {"close", PLACE(book_layout, close)},     {"sheet", PLACE(book_layout, sheet)},
    {"small", PLACE(book_layout, small)},
};
/** @brief Fields of ::book_frame. */
static const named FRAME[] = {
    {"x", PLACE(book_frame, x)},
    {"y", PLACE(book_frame, y)},
    {"z", PLACE(book_frame, z)},
    {"scaleY", PLACE(book_frame, scale_y)},
    {"angle", PLACE(book_frame, angle)},
    {"shadeFront", PLACE(book_frame, shade_front)},
    {"shadeSpine", PLACE(book_frame, shade_spine)},
    {"castOpacity", PLACE(book_frame, cast_opacity)},
    {"castX", PLACE(book_frame, cast_x)},
    {"castScale", PLACE(book_frame, cast_scale)},
};
/** @brief Fields of ::book_part. An address is as large as a number in WebAssembly. */
static const named PART[] = {
    {"text", PLACE(book_part, text)}, {"font", PLACE(book_part, font)}, {"color", PLACE(book_part, color)}};
/** @brief The states of a button. */
static const named BUTTON[] = {{"idle", BOOK_BUTTON_IDLE}, {"over", BOOK_BUTTON_OVER}, {"down", BOOK_BUTTON_DOWN}};
/** @brief The colors of the light. */
static const named PHOSPHOR[] = {{"blue", DISPLAY_BLUE}, {"white", DISPLAY_WHITE}, {"amber", DISPLAY_AMBER}};
/** @brief The tones. */
static const named TONE[] = {{"ghost", DISPLAY_GHOST},   {"faint", DISPLAY_FAINT},   {"dim", DISPLAY_DIM},
                             {"normal", DISPLAY_NORMAL}, {"bright", DISPLAY_BRIGHT}, {"peak", DISPLAY_PEAK}};
/** @brief The letterings. */
static const named FACE[] = {
    {"small", DISPLAY_SMALL}, {"name", DISPLAY_NAME}, {"number", DISPLAY_NUMBER}, {"tiny", DISPLAY_TINY}};
/** @brief Where a short text stands. */
static const named ALIGNMENT[] = {{"left", DISPLAY_LEFT}, {"center", DISPLAY_CENTER}, {"right", DISPLAY_RIGHT}};
/** @brief The styles of an analyzer. */
static const named STYLE[] = {{"fromFloor", DISPLAY_FROM_FLOOR},
                              {"fromMiddle", DISPLAY_FROM_MIDDLE},
                              {"oscilloscope", DISPLAY_OSCILLOSCOPE},
                              {"waterfall", DISPLAY_WATERFALL}};
/** @brief Fields of ::display_run. */
static const named RUN[] = {
    {"start", PLACE(display_run, start)}, {"steps", PLACE(display_run, steps)}, {"forward", PLACE(display_run, forward)}};

/** @brief Writes the values of the books and the displays for JavaScript. */
static void write_js(void) {
    puts("/** @file Values of PlayableUIKit. Scripts/build-web.sh writes this file from the headers of the kit. */");
    puts("/** The version of the kit. */\nexport const VERSION = '" UI_VERSION "';");
    puts("/** Bundled files in the order of `book_asset`. */\nexport const ASSETS = Object.freeze([");
    for (int asset = 0; asset < (int)BOOK_ASSET_COUNT; asset++) {
        printf("  '%s',\n", book_asset_file((book_asset)asset));
    }
    puts("]);");
    write_number("RARE_FROM", BOOK_ASSET_HAN, "Place in `ASSETS` of the first font that most books do not need.");
    write_number("RARE_TO", BOOK_ASSET_EDGE_TOP, "Place in `ASSETS` behind the last one of them.");
    write_number("COARSEST", (double)UI_COARSEST, "Least pixels per point.");
    write_number("FINEST", (double)UI_FINEST, "Most pixels per point.");
    write_number("PIXEL_BYTES", UI_PIXEL_BYTES, "Bytes of a pixel.");
    write_number("BINDINGS", BOOK_BINDINGS, "Highest number of a binding. The kit itself knows which of them are free.");
    write_number("TITLE_FONTS", BOOK_TITLE_FONTS, "Highest number of a title font.");
    write_number("TITLE_PARTS", BOOK_PARTS, "The most pieces of a title.");
    write_names("PART", PART, UI_COUNT(PART), "Where the fields of a `book_part` begin, in numbers.");
    write_number("PART_NUMBERS", NUMBERS(book_part), "How many numbers it has.");
    write_number("ID_BYTES", BOOK_ID_BYTES, "Length of a permanent ID with its closing zero.");
    write_number("FRAMES", BOOK_FRAMES, "Number of frames of the motion of a book.");
    write_number("MOTION_MS", BOOK_DURATION_MS, "Duration of that motion in milliseconds.");
    write_number("PERSPECTIVE", (double)BOOK_PERSPECTIVE, "Distance of the eye from it in points.");
    write_number("FADE", (double)BOOK_FADE, "Over how many points a description that goes on fades at its edge.");
    write_names("BUTTON", BUTTON, UI_COUNT(BUTTON), "Values of `book_button_state`.");
    write_names("LAYOUT", LAYOUT, UI_COUNT(LAYOUT), "Where the fields of a `book_layout` begin, in numbers.");
    write_number("LAYOUT_NUMBERS", NUMBERS(book_layout), "How many numbers it has.");
    write_names("FRAME", FRAME, UI_COUNT(FRAME), "Where the fields of a `book_frame` begin, in numbers.");
    write_number("FRAME_NUMBERS", NUMBERS(book_frame), "How many numbers it has.");
    write_number("BUTTON_NUMBERS", NUMBERS(book_button), "How many numbers a `book_button` has. It begins with its rectangle.");
    write_names("PHOSPHOR", PHOSPHOR, UI_COUNT(PHOSPHOR), "Values of `display_phosphor`, the colors of a display.");
    write_names("TONE", TONE, UI_COUNT(TONE), "Values of `display_tone`, from an unlit dot to the brightest.");
    write_names("FACE", FACE, UI_COUNT(FACE), "Values of `display_face`, the letterings of a display.");
    write_names("ALIGNMENT", ALIGNMENT, UI_COUNT(ALIGNMENT), "Values of `display_alignment`.");
    write_names("RUN", RUN, UI_COUNT(RUN), "Where the fields of a `display_run` begin, in numbers.");
    write_number("RUN_NUMBERS", NUMBERS(display_run), "How many numbers it has.");
    write_number("DOT_PITCH", (double)DISPLAY_DOT_PITCH, "Points from one dot of a display to the next.");
    write_number("DISPLAY_PAD", (double)DISPLAY_PAD, "Points of glass between the edge of a display and its first dot.");
    write_number("DISPLAY_CORNER", (double)DISPLAY_CORNER, "Radius of the corners of a display in points.");
    write_number("MOST_BANDS", DISPLAY_MOST_BANDS, "The most bands of an analyzer.");
    write_names("STYLE", STYLE, UI_COUNT(STYLE), "Values of `display_style`, how an analyzer shows the sound.");
    write_number("HEARD_SAMPLES", DISPLAY_HEARD_SAMPLES, "The samples an analyzer reads at once.");
}

/** @brief Writes the values for style sheets. */
static void write_css(void) {
    puts("/* Values of PlayableUIKit. Scripts/build-web.sh writes this file from the headers of the kit. */");
    printf("@font-face { font-family: \"Book Buttons\"; src: url(\"../fonts/%s\"); }\n", book_asset_file(BOOK_BUTTON_FONT));
    puts(":root {");
    printf("  --book-hover: %g; --book-hover-time: %dms; --book-fade: %gpx;\n", (double)BOOK_HOVER_SCALE, BOOK_HOVER_MS,
           (double)BOOK_FADE);
    printf("  --book-button-height: %gpx; --book-button-text: %gpx;\n", (double)BOOK_BUTTON_HEIGHT, (double)BOOK_BUTTON_TEXT);
    puts("}");
}

/** @brief A file with values. */
typedef struct {
    const char *name;    /**< @brief Its name in `Web/Kit`. */
    void (*write)(void); /**< @brief Writes it to the standard output. */
} value_file;

/** @brief All files this program writes. */
static const value_file FILES[] = {{"values.js", write_js}, {"values.css", write_css}, {"control-values.js", write_controls}};

/**
 * @brief Writes one of the files to the standard output.
 * @param count     number of arguments with the name of the program
 * @param arguments the name of the file behind that name
 * @return 0, or 1 for another name or when the output cannot be written
 */
int main(int count, char **arguments) {
    for (int index = 0; count == 2 && index < UI_COUNT(FILES); index++) {
        if (strcmp(arguments[1], FILES[index].name) == 0) {
            FILES[index].write();
            return fflush(stdout) == 0 && ferror(stdout) == 0 ? 0 : 1;
        }
    }
    fputs("values: say which file to write\n", stderr);
    return 1;
}
