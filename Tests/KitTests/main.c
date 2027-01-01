/**
 * @file main.c
 * @brief Runs all tests of the kit. The only argument is the folder with the fonts and textures of the books.
 */
#include "check.h"
#include <stdlib.h>
#include <ui/member.h>

int failures = 0;

/**
 * @brief Ends the tests, because without a file they would say nothing.
 * @param folder the folder
 * @param name   name of the file that is missing
 */
static _Noreturn void stop(const char *folder, const char *name) {
    (void)fprintf(stderr, "error: The file %s/%s cannot be read.\n", folder, name);
    exit(EXIT_FAILURE);
}

unsigned char *read_file(const char *folder, const char *name, size_t *size) {
    char path[4096];
    const int length = snprintf(path, sizeof path, "%s/%s", folder, name);
    FILE *file = length > 0 && (size_t)length < sizeof path ? fopen(path, "rb") : NULL;
    if (file == NULL || fseek(file, 0, SEEK_END) != 0) {
        stop(folder, name);
    }
    const long end = ftell(file);
    if (end <= 0 || fseek(file, 0, SEEK_SET) != 0) {
        stop(folder, name);
    }
    unsigned char *bytes = malloc((size_t)end);
    if (bytes == NULL || fread(bytes, 1U, (size_t)end, file) != (size_t)end || fclose(file) != 0) {
        stop(folder, name);
    }
    *size = (size_t)end;
    return bytes;
}

ui_font *open_font(const char *assets, const char *name) {
    size_t size = 0U;
    unsigned char *const bytes = read_file(assets, name, &size);
    ui_font *const font = ui_font_open(bytes, size);
    free(bytes);
    CHECK(font != NULL, "%s is no font", name);
    return font;
}

ui_part part_named(const ui_view *view, uint32_t name) {
    int count = 0;
    const ui_part *const parts = ui_view_parts(view, &count);
    for (int index = 0; index < count; index++) {
        if (parts[index].name == name) {
            return parts[index];
        }
    }
    return (ui_part){0};
}

ui_part member_part(const ui_view *view, uint32_t member, uint32_t name) {
    return part_named(view, ui_member_name(member, name));
}

ui_part first_part(const ui_view *view, uint32_t member) {
    int count = 0;
    const ui_part *const parts = ui_view_parts(view, &count);
    for (int index = 0; index < count; index++) {
        if (ui_member_number(parts[index].name) == member) {
            return parts[index];
        }
    }
    return (ui_part){0};
}

/**
 * @brief Runs the tests.
 * @param count     number of arguments
 * @param arguments the name of the program and the folder with the assets
 * @return EXIT_SUCCESS when every claim holds
 */
int main(int count, char *arguments[]) {
    if (count != 2) {
        (void)fputs("usage: kit-tests <folder with the assets of the books>\n", stderr);
        return EXIT_FAILURE;
    }
    test_draw();
    test_text(arguments[1]);
    test_view();
    test_members();
    test_pixels(arguments[1]);
    test_books();
    test_titles();
    test_search(arguments[1]);
    test_letters();
    test_display();
    test_glass();
    test_screen();
    test_list();
    test_lamp();
    test_key();
    test_tile();
    test_picture();
    test_fader();
    test_scroll_bar();
    test_area();
    test_plate();
    test_caption(arguments[1]);
    test_label(arguments[1]);
    test_compound_key(arguments[1]);
    test_block(arguments[1]);
    test_way(arguments[1]);
    test_writing(arguments[1]);
    test_prose(arguments[1]);
    test_form(arguments[1]);
    test_field(arguments[1]);
    test_alert(arguments[1]);
    test_page_head();
    test_module(arguments[1]);
    test_cover();
    test_arrangement();
    test_progress();
    test_examples(arguments[1]);
    (void)printf("PlayableUIKit: the tests ended with %d failures.\n", failures);
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
