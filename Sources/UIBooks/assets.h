/**
 * @file assets.h
 * @brief The loaded fonts, textures and the current cover.
 */
#ifndef BOOK_ASSETS_H
#define BOOK_ASSETS_H

#include <books/book.h>
#include <kit/picture.h>
#include <kit/text.h>

/**
 * @brief A loaded font.
 * @param asset one of the fonts
 * @return the font, or NULL when it was not loaded
 */
const ui_font *book_asset_font(book_asset asset);

/**
 * @brief A loaded texture.
 * @param asset one of the textures
 * @return the texture, or NULL when it was not loaded
 */
const ui_picture *book_asset_picture(book_asset asset);

/**
 * @brief The cover of the current book.
 * @return the cover, or NULL for a book without one
 */
const ui_picture *book_cover_picture(void);

/**
 * @brief Whether a book can be painted.
 * @param book the book, or NULL
 * @return true when all assets are there that every book may need, and the book has all its strings
 */
bool book_is_ready(const book_info *book);

#endif
