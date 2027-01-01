/**
 * @file place.c
 * @brief Finds words in a title although some of their letters were misread.
 */
#include "word.h"
#include <kit/number.h>
#include <math.h>

/** @brief What it costs to take a letter for a similar one. */
#define SIMILAR_COST 0.25F
/** @brief What it costs when a place begins or ends within a word of the title. It only decides between equal places. */
#define CUT_COST 0.05F
/** @brief Words shorter than this have to be there without a mistake, and as words of their own. */
#define SHORT_WORD 4
/** @brief The most a word of exactly that length may cost. */
#define SHORT_COST 0.5F
/** @brief The most a letter of a longer word may cost on average. */
#define LONG_COST 0.26F

/** @brief The best way to a letter of the title so far. */
typedef struct {
    float cost; /**< @brief What the letters up to there cost. */
    int start;  /**< @brief The letter of the title it began with. */
} way_to;

/**
 * @brief Brings characters together that look alike, such as the letter O and a zero.
 * @param character a letter or a digit
 * @return the same character for all that are similar
 */
static uint32_t similar(uint32_t character) {
    switch (character) {
    case '0':
        return 'o';
    case '1':
    case 'i':
    case 'j':
    case '|':
        return 'l';
    case '5':
        return 's';
    case '8':
        return 'b';
    case 'v':
        return 'u';
    default:
        return character;
    }
}

/**
 * @brief What it costs to take one character for another one.
 * @param read    the character on the cover
 * @param written the one in the title
 * @return 0 for the same, 1 for a different one
 */
static float mistake(uint32_t read, uint32_t written) {
    if (read == written) {
        return 0.0F;
    }
    return similar(read) == similar(written) ? SIMILAR_COST : 1.0F;
}

/**
 * @brief The cheaper one of two ways after one more step.
 * @param known a way
 * @param other another one, before its step
 * @param step  what that step costs
 * @return the way that costs less, `known` for equal ones
 */
static way_to cheaper(way_to known, way_to other, float step) {
    return other.cost + step < known.cost ? (way_to){other.cost + step, other.start} : known;
}

bool title_is_letter(const title_text *text, int place) {
    for (int index = 0; index < text->plain_length && text->places[index] <= place; index++) {
        if (text->places[index] == place) {
            return true;
        }
    }
    return false;
}

bool title_cuts_word(const title_text *text, int from, int behind) {
    return (from > 0 && title_is_letter(text, from - 1) && title_is_letter(text, from)) ||
           (behind < text->length && title_is_letter(text, behind) && title_is_letter(text, behind - 1));
}

float title_place(const title_text *text, const title_word *word, int *from, int *behind) {
    if (word->plain_length < 2 || word->plain_length > TITLE_WORD || text->plain_length < 2) {
        return -1.0F;
    }
    way_to row[TITLE_PLAIN + 1];
    for (int column = 0; column <= text->plain_length; column++) {
        row[column] = (way_to){0.0F, column};
    }
    for (int letter = 0; letter < word->plain_length; letter++) {
        way_to diagonal = row[0];
        row[0] = (way_to){(float)(letter + 1), 0};
        for (int column = 1; column <= text->plain_length; column++) {
            const way_to above = row[column];
            const float step = mistake(word->plain[letter], text->plain[column - 1]);
            way_to best = {diagonal.cost + step, diagonal.start};
            best = cheaper(best, above, 1.0F);
            best = cheaper(best, row[column - 1], 1.0F);
            row[column] = best;
            diagonal = above;
        }
    }
    float least = (float)TITLE_WORD;
    float cost = least;
    for (int column = 2; column <= text->plain_length; column++) {
        const int start = row[column].start;
        if (column - start < 2) {
            continue;
        }
        const int first = text->places[start];
        const int last = text->places[column - 1] + 1;
        const float whole = row[column].cost + (title_cuts_word(text, first, last) ? CUT_COST : 0.0F);
        if (whole < least) {
            least = whole;
            cost = row[column].cost;
            *from = first;
            *behind = last;
        }
    }
    float most = word->plain_length == SHORT_WORD ? SHORT_COST : 0.0F;
    if (word->plain_length > SHORT_WORD) {
        most = LONG_COST * (float)word->plain_length;
    }
    if (least >= (float)TITLE_WORD || cost > most || (word->plain_length < SHORT_WORD && title_cuts_word(text, *from, *behind))) {
        return -1.0F;
    }
    return cost;
}
