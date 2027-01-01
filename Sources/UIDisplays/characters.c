/**
 * @file characters.c
 * @brief Reads the characters of a text and knows their kinds. The ranges come from Unicode, whose codes never change their kind.
 */
#include "characters.h"
#include <displays/display.h>
#include <kit/number.h>
#include <kit/text.h>
#include <string.h>

/** @brief Characters that follow each other in Unicode, both ends included. */
typedef struct {
    uint32_t first; /**< @brief The first one. */
    uint32_t last;  /**< @brief The last one. */
} range;

/** @brief The usual blank. */
#define BLANK 0x20U
/** @brief A carriage return, which makes one character with a line feed behind it. */
#define RETURN 0x0DU
/** @brief A line feed. */
#define LINE_FEED 0x0AU
/** @brief The sign that makes one picture of two. */
#define JOINER 0x200DU
/** @brief Where the pictures begin a ::JOINER puts together. Letters below it stay on their own. */
#define FIRST_PICTURE 0x2000U

/** @brief What parts words. */
static const range BLANKS[] = {{0x09U, 0x0DU},     {0x20U, 0x20U},     {0x85U, 0x85U},     {0xA0U, 0xA0U},
                               {0x1680U, 0x1680U}, {0x2000U, 0x200AU}, {0x2028U, 0x2029U}, {0x202FU, 0x202FU},
                               {0x205FU, 0x205FU}, {0x3000U, 0x3000U}};

/** @brief What only steers a text: soft hyphens, joiners, marks of direction, and the choice between two looks of a sign. */
static const range UNSEEN[] = {{0xADU, 0xADU},     {0x34FU, 0x34FU},   {0x61CU, 0x61CU},   {0x200BU, 0x200FU}, {0x202AU, 0x202EU},
                               {0x2060U, 0x2064U}, {0x2066U, 0x2069U}, {0xFE0EU, 0xFE0FU}, {0xFEFFU, 0xFEFFU}};

/** @brief What belongs to the sign before it: marks, joiners, the choice of a look, tones of skin, and the letters of a flag. */
static const range FOLLOWERS[] = {{0x300U, 0x36FU},     {0x483U, 0x489U},    {0x1AB0U, 0x1AFFU}, {0x1DC0U, 0x1DFFU},
                                  {0x200CU, 0x200DU},   {0x20D0U, 0x20FFU},  {0xFE00U, 0xFE0FU}, {0xFE20U, 0xFE2FU},
                                  {0x1F3FBU, 0x1F3FFU}, {0xE0020U, 0xE007FU}};

/** @brief Punctuation, of which only what has a pattern matters. */
static const range PUNCTUATION[] = {{0x21U, 0x23U},     {0x25U, 0x2AU},     {0x2CU, 0x2FU},     {0x3AU, 0x3BU},    {0x3FU, 0x40U},
                                    {0x5BU, 0x5DU},     {0x5FU, 0x5FU},     {0x7BU, 0x7BU},     {0x7DU, 0x7DU},    {0xA1U, 0xA1U},
                                    {0xA7U, 0xA7U},     {0xABU, 0xABU},     {0xB6U, 0xB7U},     {0xBBU, 0xBBU},    {0xBFU, 0xBFU},
                                    {0x2010U, 0x2027U}, {0x2030U, 0x2043U}, {0x2045U, 0x2051U}, {0x2053U, 0x205EU}};

/** @brief Latin letters, onto which a mark may be put that has no code of its own with the letter. */
static const range LATIN[] = {{0x41U, 0x5AU}, {0x61U, 0x7AU},  {0xAAU, 0xAAU},     {0xBAU, 0xBAU},     {0xC0U, 0xD6U},
                              {0xD8U, 0xF6U}, {0xF8U, 0x2B8U}, {0x1D00U, 0x1DBFU}, {0x1E00U, 0x1EFFU}, {0x2C60U, 0x2C7FU}};

/** @brief Latin letters that are another one with a mark. */
static const range MARKED_LATIN[] = {
    {0xC0U, 0xC5U},   {0xC7U, 0xCFU},   {0xD1U, 0xD6U},     {0xD9U, 0xDDU},     {0xE0U, 0xE5U},    {0xE7U, 0xEFU},
    {0xF1U, 0xF6U},   {0xF9U, 0xFDU},   {0xFFU, 0x10FU},    {0x112U, 0x125U},   {0x128U, 0x130U},  {0x134U, 0x137U},
    {0x139U, 0x13EU}, {0x143U, 0x148U}, {0x14CU, 0x151U},   {0x154U, 0x165U},   {0x168U, 0x17EU},  {0x1A0U, 0x1A1U},
    {0x1AFU, 0x1B0U}, {0x1CDU, 0x1DCU}, {0x1DEU, 0x1E3U},   {0x1E6U, 0x1F0U},   {0x1F4U, 0x1F5U},  {0x1F8U, 0x21BU},
    {0x21EU, 0x21FU}, {0x226U, 0x233U}, {0x1E00U, 0x1E99U}, {0x1E9BU, 0x1E9BU}, {0x1EA0U, 0x1EF9U}};

/** @brief Hebrew, Arabic, Syriac, Thaana and N'Ko. Signs in their midst that other scripts use as well are left out. */
static const range FROM_THE_RIGHT[] = {
    {0x591U, 0x604U},   {0x606U, 0x60BU},   {0x60DU, 0x61AU},   {0x61DU, 0x61EU},     {0x620U, 0x63FU},     {0x641U, 0x64AU},
    {0x656U, 0x66FU},   {0x671U, 0x6DCU},   {0x6DEU, 0x7FFU},   {0x860U, 0x86AU},     {0x870U, 0x8E1U},     {0x8E3U, 0x8FFU},
    {0xFB1DU, 0xFDCFU}, {0xFDF0U, 0xFDFFU}, {0xFE70U, 0xFEFCU}, {0x10E60U, 0x10E7EU}, {0x10EC2U, 0x10EFFU}, {0x1EE00U, 0x1EEF1U}};

/** @brief Signs and digits, which may stand before the first letter of a text. Everything else is a letter. */
static const range NO_LETTERS[] = {
    {0x00U, 0x40U},     {0x5BU, 0x60U},     {0x7BU, 0xA9U},     {0xABU, 0xB4U},     {0xB6U, 0xB9U},       {0xBBU, 0xBFU},
    {0xD7U, 0xD7U},     {0xF7U, 0xF7U},     {0x300U, 0x36FU},   {0x60CU, 0x60CU},   {0x61BU, 0x61CU},     {0x61FU, 0x61FU},
    {0x64BU, 0x655U},   {0x2000U, 0x2070U}, {0x2072U, 0x207EU}, {0x2080U, 0x208FU}, {0x20A0U, 0x2101U},   {0x2116U, 0x2118U},
    {0x211EU, 0x2123U}, {0x2150U, 0x2182U}, {0x2185U, 0x2BFFU}, {0x2E00U, 0x2E2EU}, {0x3000U, 0x3004U},   {0x3007U, 0x3030U},
    {0xFD3EU, 0xFD3FU}, {0xFE00U, 0xFE6FU}, {0xFEFFU, 0xFF20U}, {0xFFFCU, 0xFFFDU}, {0x1F000U, 0x1FAFFU}, {0xE0000U, 0xE01EFU}};

/**
 * @brief Whether a code lies in one of several ranges.
 * @param ranges the ranges
 * @param count  their number
 * @param code   the code
 * @return true when one of them has it
 */
static bool lies_in(const range *ranges, int count, uint32_t code) {
    for (int index = 0; index < count; index++) {
        if (code >= ranges[index].first && code <= ranges[index].last) {
            return true;
        }
    }
    return false;
}

/** @brief Whether the ranges of a table have a code. */
#define IS(table, code) lies_in(table, UI_COUNT(table), code)

/**
 * @brief Reads the code at a byte and moves on.
 * @param text   the text
 * @param length its bytes
 * @param at     the byte, which moves on behind the code
 * @return the code
 */
static uint32_t code_at(const char *text, size_t length, size_t *at) { return (uint32_t)ui_text_next(text, length, at); }

display_character display_character_at(const char *text, size_t length, size_t at) {
    size_t end = at;
    const uint32_t code = code_at(text, length, &end);
    display_character sign = {IS(BLANKS, code) ? BLANK : code, end, !IS(UNSEEN, code), false};
    uint32_t before = code;
    while (end < length) {
        const uint32_t next = code_at(text, length, &end);
        const bool line_ends = before == RETURN && next == LINE_FEED;
        const bool joined = before == JOINER && next >= FIRST_PICTURE;
        if (!line_ends && !joined && !IS(FOLLOWERS, next)) {
            break;
        }
        sign.marked = sign.marked || joined || (!line_ends && !IS(UNSEEN, next));
        sign.end = end;
        before = next;
    }
    return sign;
}

bool display_character_is_neutral(const display_character *sign) {
    return !sign->marked && (!sign->seen || sign->code == BLANK || IS(PUNCTUATION, sign->code));
}

bool display_character_is_marked_latin(const display_character *sign) {
    return IS(MARKED_LATIN, sign->code) || (sign->marked && IS(LATIN, sign->code));
}

bool display_characters_run_both_ways(const char *text, size_t length) {
    for (size_t at = 0U; at < length;) {
        if (IS(FROM_THE_RIGHT, code_at(text, length, &at))) {
            return true;
        }
    }
    return false;
}

bool display_text_from_the_right(const char *text) {
    const size_t length = strlen(text);
    for (size_t at = 0U; at < length;) {
        const uint32_t code = code_at(text, length, &at);
        if (IS(FROM_THE_RIGHT, code)) {
            return true;
        }
        if (!IS(NO_LETTERS, code)) {
            return false;
        }
    }
    return false;
}
