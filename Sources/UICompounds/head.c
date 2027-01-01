/**
 * @file head.c
 * @brief Where the name and the words in a head stand, and where the head itself lies while its row scrolls.
 */
#include "head.h"
#include "tiles.h"
#include "words.h"
#include <controls/tile.h>
#include <kit/number.h>

/** @brief Points between the name and the words below it. */
#define BETWEEN 4.0F
/** @brief How far a name stands above its line, in points, because capital letters have nothing below that line. */
#define NAME_RISE 1.0F
/** @brief Points beside a name at both ends of its head. */
#define BESIDE_NAME 12.0F

bool compound_is_worded(const compound_block_key *keys, int count) {
    for (int index = 0; index < count; index++) {
        if (compound_has_words(keys[index].word)) {
            return true;
        }
    }
    return false;
}

float compound_head_height(const char *name, bool worded) {
    const bool named = compound_has_words(name);
    if (named && worded) {
        return COMPOUND_WORDED_HEAD_HEIGHT;
    }
    return named || worded ? COMPOUND_HEAD_HEIGHT : 0.0F;
}

float compound_below_head(float height) { return height > 0.0F ? height + CONTROL_SEAM : 0.0F; }

/**
 * @brief Adds the words.
 * @param gathering the arrangement
 * @param head      the head, which has words
 * @param first     number of the first word
 * @param y         where they stand
 */
static void add_words(ui_gathering *gathering, const compound_head *head, uint32_t first, float y) {
    for (int index = 0; index < head->count; index++) {
        if (compound_has_words(head->words[index])) {
            const control_label word = {.metal = head->metal,
                                        .ink = CONTROL_HEAD_INK,
                                        .type = head->word_type,
                                        .text = head->words[index],
                                        .width = head->raster->unit,
                                        .side = CONTROL_CENTER};
            ui_members_add(gathering, first + (uint32_t)index, control_label_kind(), &word,
                           compound_column_start(head->raster, head->from + index), y);
        }
    }
}

void compound_add_head(ui_gathering *gathering, const compound_head *head, compound_head_numbers numbers, float top, float bottom,
                       float covered) {
    const float width = compound_raster_span(head->raster, head->raster->columns);
    const float height = compound_head_height(head->name, head->words != NULL);
    const bool named = compound_has_words(head->name);
    const float y = ui_number_most(top, ui_number_least(covered, bottom - height));
    const control_tile tile = {.metal = head->metal,
                               .form = CONTROL_HEAD_TILE,
                               .width = width,
                               .height = height,
                               .left_corner = CONTROL_INNER_CORNER,
                               .right_corner = CONTROL_INNER_CORNER,
                               .floats = y > top};
    ui_members_add(gathering, numbers.tile, control_tile_kind(), &tile, 0.0F, y);
    const float name_line = named ? head->name_type.line : 0.0F;
    const float word_line = head->words != NULL ? head->word_type.line : 0.0F;
    const float between = named && head->words != NULL ? BETWEEN : 0.0F;
    const float start = y + (height - name_line - between - word_line) / 2.0F;
    if (named) {
        const control_label name = {.metal = head->metal,
                                    .ink = CONTROL_HEAD_NAME_INK,
                                    .type = head->name_type,
                                    .text = head->name,
                                    .width = width - 2.0F * BESIDE_NAME,
                                    .side = CONTROL_CENTER,
                                    .spoken = true};
        ui_members_add(gathering, numbers.name, control_label_kind(), &name, BESIDE_NAME, start - NAME_RISE);
    }
    if (head->words != NULL) {
        add_words(gathering, head, numbers.words, start + name_line + between);
    }
}
