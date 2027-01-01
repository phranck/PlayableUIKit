/**
 * @file picture.h
 * @brief Pictures a host brings, such as the icon of the app, because the kit opens no file.
 */
#ifndef UI_PICTURE_H
#define UI_PICTURE_H

#include <stddef.h>
#include <stdint.h>

/** @brief The longest side of a picture a host may bring, in pixels. */
#define UI_PICTURE_LONGEST 16384

/** @brief A picture together with its reduced copies, which keep painting it small fast. It never changes. */
typedef struct ui_picture ui_picture;

/**
 * @brief Decodes the file of a picture.
 * @param data bytes of a PNG or JPEG file, or NULL
 * @param size number of bytes
 * @return the picture, which ui_picture_close() releases, or NULL when it cannot be read, a side is longer than
 *         #UI_PICTURE_LONGEST or memory runs out
 */
ui_picture *ui_picture_decode(const uint8_t *data, size_t size);

/**
 * @brief Copies a picture that is decoded already.
 * @param pixels premultiplied BGRA without padding, or NULL. A pixel less opaque than its colors becomes as opaque as they are
 * @param width  width in pixels, 1 to #UI_PICTURE_LONGEST
 * @param height height in pixels, 1 to #UI_PICTURE_LONGEST
 * @return the picture, which ui_picture_close() releases, or NULL when there is none or memory runs out
 */
ui_picture *ui_picture_copy(const uint8_t *pixels, int width, int height);

/**
 * @brief Releases a picture.
 * @param picture the picture, or NULL, which does nothing
 */
void ui_picture_close(ui_picture *picture);

#endif
