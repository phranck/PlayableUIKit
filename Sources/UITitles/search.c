/**
 * @file search.c
 * @brief Decides which word on the cover shows which part of the title, and which fonts and colors the title gets from them.
 */
#include "word.h"
#include <kit/exact.h>
#include <kit/number.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

/** @brief The most words of a cover that are remembered. */
#define SIGHTS 256
/** @brief The most places on the cover that are looked at for the same part of a title. */
#define SAME_PART 3
/** @brief How near the corners of two words are, in shares of the cover, when both are the same one. */
#define SAME_CORNERS 0.012F
/** @brief The most signs before a word that are passed over. */
#define MOST_SIGNS 3
/** @brief The most words that are compared with all fonts. */
#define RECORDS 48
/** @brief How many more letters a longer word may have misread and still take the place of a shorter one within it. */
#define LONGER_COST 0.6F
/** @brief The part of a word that lies within a longer one then. */
#define WITHIN 0.6F
/** @brief What a misread letter costs in the choice between two places. */
#define MISREAD_COST 0.1F
/** @brief How many fonts of each word get a closer look. */
#define CLOSER_LOOK 14
/** @brief Greatest difference of a font that still shows a word as the cover does. */
#define LIMIT 0.43F
/** @brief The same where one font serves several words. */
#define SHARED_LIMIT 0.45F
/** @brief How much further away than the closest font another one may be for a single word. */
#define NEAR 0.06F
/** @brief The same where one font serves several words. */
#define TOGETHER 0.08F
/** @brief How much further it may be for a word that stands on one line with another one, which rarely changes the font. */
#define LINE_GAIN 0.05F
/** @brief How much further it may be for a short word, which tells little about a font. */
#define SHORT_GAIN 0.05F
/** @brief The most letters of a short word. */
#define SHORT_LETTERS 3
/** @brief Such a word alone has a font of its own only in a title of at most this many times its letters. */
#define LEAST_SHARE 4
/** @brief How far apart the upper edges of two words on one line are, and how different their heights, as a share of the height.
 */
#define SAME_LINE 0.15F
/** @brief Greatest difference of a script font, see #TITLE_KIND_SCRIPT. */
#define SCRIPT_LIMIT 0.75F
/** @brief How much closer it has to be than all usual fonts. */
#define SCRIPT_LEAD 0.04F
/** @brief What it counts as then. */
#define SCRIPT_SCORE 0.40F
/** @brief Greatest difference of a part of a word whose rest was not found. */
#define PART_LIMIT 0.30F
/** @brief Greatest difference with which a word still says where it stands. */
#define PLACE_LIMIT 0.62F
/** @brief Greatest difference with which a word no letter belongs to still tells the case of letters nobody else shows. */
#define HINT_LIMIT 0.6F
/** @brief The most mistakes such a word was read with. */
#define HINT_COST 1.0F
/** @brief Greatest difference with which it still tells its color. */
#define COLOR_LIMIT 0.5F
/** @brief The same for a word with more than one color. */
#define COLORS_LIMIT 0.47F
/** @brief The fewest letters of a piece of a word that are believed although no font comes close to them. */
#define CERTAIN_LETTERS 6
/** @brief The part of the letters of a word that nobody else may have taken. */
#define FREE_LETTERS 0.6F
/** @brief What a letter counts in favor of a longer word. */
#define LENGTH_GAIN 0.02F
/** @brief The most letters that count. */
#define LENGTH_MOST 9
/** @brief What it costs to begin or end within a word. */
#define CUT_COST 0.06F
/** @brief Words with fewer letters do not tell whether a font gives all of them the same width. */
#define EVEN_LETTERS 5
/** @brief What a typewriter font costs them. */
#define EVEN_COST 0.05F
/** @brief Unevenness of longer words with which they are neither a typewriter's nor clearly not. */
#define EVEN_MIDDLE 0.5F
/** @brief How much more or less makes it certain. */
#define EVEN_SPAN 0.2F
/** @brief What a typewriter font costs or gains when it is certain. */
#define EVEN_WEIGHT 0.08F
/** @brief How different two letters of a word are when they have two colors. */
#define COLOR_STEP 0.13F
/** @brief How different they are without their lightness. */
#define HUE_STEP 0.05F
/** @brief The most colors of a word. */
#define WORD_COLORS 3
/** @brief How different two colors of a title are that count as two. */
#define SAME_COLOR 0.12F
/** @brief The part of a title that has to be found before its case applies to the rest. */
#define KNOWN_LETTERS 0.6F
/** @brief The fewest letters that tell a case. */
#define CASE_LETTERS 3
/** @brief How much the number of letters counts beside the height, when the main word of a title is looked for. */
#define LENGTH_POWER 0.35

struct title_search {
    title_text text;            /**< @brief The title. */
    title_picture picture;      /**< @brief The cover. */
    title_sight sights[SIGHTS]; /**< @brief The words that were read, in the order in which they came. */
    int count;                  /**< @brief Number of words. */
    bool found[TITLE_LETTERS];  /**< @brief For each character of the title whether a word shows it. */
};

/** @brief What is known about a character of the title. */
typedef struct {
    title_letter look; /**< @brief What the host gets. */
    ui_lab color;      /**< @brief Its color, where `look.colored` is true. */
    int record;        /**< @brief The word that shows it, or -1. */
} known_letter;

/** @brief Everything one decision needs. */
typedef struct {
    const title_text *text;              /**< @brief The title. */
    title_fonts *fonts;                  /**< @brief The fonts. */
    title_record *records;               /**< @brief The words that were compared. */
    int count;                           /**< @brief Number of words. */
    int font_of[RECORDS];                /**< @brief The font chosen for each word, or 0. */
    known_letter letters[TITLE_LETTERS]; /**< @brief The characters of the title. */
} decision;

title_search *title_search_open(const title_text *text, const title_picture *picture) {
    if (text->length < 1 || text->length > TITLE_LETTERS || text->plain_length > TITLE_PLAIN || picture->pixels == NULL ||
        picture->width < 1 || picture->height < 1) {
        return NULL;
    }
    title_search *search = calloc(1U, sizeof *search);
    if (search != NULL) {
        search->text = *text;
        search->picture = *picture;
    }
    return search;
}

void title_search_close(title_search *search) { free(search); }

/**
 * @brief Number of letters of the title that were found.
 * @param search the search
 * @return the number, counted as in `plain`
 */
static int count_found(const title_search *search) {
    int count = 0;
    for (int index = 0; index < search->text.plain_length; index++) {
        count += search->found[search->text.places[index]] ? 1 : 0;
    }
    return count;
}

/**
 * @brief Takes over the characters a word was read with. Signs before and behind it that are not in the title stay away.
 * @param sight the word with its place in the title. It receives the characters
 * @param text  the title
 * @param word  what was read
 */
static void keep_read(title_sight *sight, const title_text *text, const title_word *word) {
    const int length = sight->behind - sight->from;
    int most = 0;
    for (int first = 0; first + length <= word->length && first <= MOST_SIGNS; first++) {
        int same = 0;
        for (int index = 0; index < length; index++) {
            const uint32_t read = word->text[first + index];
            same += read == text->upper[sight->from + index] || read == text->lower[sight->from + index] ? 1 : 0;
        }
        if (same > most) {
            most = same;
            sight->has_read = true;
            memcpy(sight->read, &word->text[first], (size_t)length * sizeof sight->read[0]);
        }
    }
}

int title_search_add(title_search *search, const title_word *word) {
    title_sight sight = {.confidence = word->confidence};
    sight.cost = title_place(&search->text, word, &sight.from, &sight.behind);
    const int length = sight.behind - sight.from;
    if (sight.cost < 0.0F || length > TITLE_WORD || search->count == SIGHTS) {
        return count_found(search);
    }
    memcpy(sight.corners, word->corners, sizeof sight.corners);
    sight.height = title_word_height(&search->picture, sight.corners);
    keep_read(&sight, &search->text, word);
    search->sights[search->count++] = sight;
    for (int place = sight.from; place < sight.behind; place++) {
        search->found[place] = true;
    }
    return count_found(search);
}

/**
 * @brief Tells which of two words was read better.
 * @param first  a word
 * @param second another one
 * @return true when the first one has fewer mistakes, or as many and the reader is surer
 */
static bool is_better(const title_sight *first, const title_sight *second) {
    return first->cost < second->cost || (first->cost <= second->cost && first->confidence > second->confidence);
}

/**
 * @brief Whether two words are the same one at the same place, read twice.
 * @param first  a word
 * @param second another one
 * @return true for the same part of the title and nearly the same corners
 */
static bool is_same_sight(const title_sight *first, const title_sight *second) {
    if (first->from != second->from || first->behind != second->behind) {
        return false;
    }
    float far = 0.0F;
    for (int index = 0; index < TITLE_CORNERS; index++) {
        far = fmaxf(far, fabsf(first->corners[index] - second->corners[index]));
    }
    return far < SAME_CORNERS;
}

/**
 * @brief The box around a word on the cover.
 * @param sight the word
 * @param box   receives left, upper, right and lower edge in shares of the cover
 */
static void bounds(const title_sight *sight, float box[4]) {
    box[0] = box[2] = sight->corners[0];
    box[1] = box[3] = sight->corners[1];
    for (int index = 2; index < TITLE_CORNERS; index += 2) {
        box[0] = fminf(box[0], sight->corners[index]);
        box[1] = fminf(box[1], sight->corners[index + 1]);
        box[2] = fmaxf(box[2], sight->corners[index]);
        box[3] = fmaxf(box[3], sight->corners[index + 1]);
    }
}

/**
 * @brief Whether a word is only a piece of a longer one at the same place.
 * @param text   the title
 * @param sight  the word
 * @param longer the longer one
 * @return true when the longer one can replace it
 */
static bool is_piece_of(const title_text *text, const title_sight *sight, const title_sight *longer) {
    if (longer->from > sight->from || longer->behind < sight->behind ||
        longer->behind - longer->from <= sight->behind - sight->from || longer->cost > sight->cost + LONGER_COST) {
        return false;
    }
    for (int place = longer->from; place < longer->behind; place++) {
        if (text->written[place] == ' ') {
            return false;
        }
    }
    float own[4];
    float other[4];
    bounds(sight, own);
    bounds(longer, other);
    const float across = fmaxf(0.0F, fminf(own[2], other[2]) - fmaxf(own[0], other[0]));
    const float down = fmaxf(0.0F, fminf(own[3], other[3]) - fmaxf(own[1], other[1]));
    return across * down > WITHIN * (own[2] - own[0]) * (own[3] - own[1]);
}

/**
 * @brief Chooses the words worth a comparison: the best read ones of every part of the title.
 * @param search the search. Its words are in the order of their quality afterwards
 * @param chosen receives for each word whether it is one of them
 */
static void choose_sights(title_search *search, bool chosen[SIGHTS]) {
    for (int index = 1; index < search->count; index++) {
        const title_sight sight = search->sights[index];
        int place = index;
        for (; place > 0 && is_better(&sight, &search->sights[place - 1]); place--) {
            search->sights[place] = search->sights[place - 1];
        }
        search->sights[place] = sight;
    }
    for (int index = 0; index < search->count; index++) {
        const title_sight *sight = &search->sights[index];
        int same = 0;
        chosen[index] = true;
        for (int other = 0; other < search->count && chosen[index]; other++) {
            const title_sight *known = &search->sights[other];
            if (other < index && chosen[other] && known->from == sight->from && known->behind == sight->behind) {
                same++;
                chosen[index] = same < SAME_PART && !is_same_sight(known, sight);
            }
            chosen[index] = chosen[index] && (other == index || !is_piece_of(&search->text, sight, known));
        }
    }
}

/**
 * @brief How well the ink of a word was found, which decides between several places of the same part of a title.
 * @param record the word
 * @return less for a better one
 */
static float place_cost(const title_record *record) { return record->clear + MISREAD_COST * record->sight.cost; }

/**
 * @brief Adds a word to those that are compared, unless the same part of the title already has a better one.
 * @param made  the decision
 * @param fresh the word, which belongs to the decision afterwards
 */
static void keep_record(decision *made, title_record *fresh) {
    for (int index = 0; index < made->count; index++) {
        title_record *known = &made->records[index];
        if (known->sight.from == fresh->sight.from && known->sight.behind == fresh->sight.behind) {
            title_record *worse = place_cost(fresh) < place_cost(known) ? known : fresh;
            title_record_close(worse);
            if (worse == known) {
                *known = *fresh;
            }
            return;
        }
    }
    made->records[made->count++] = *fresh;
}

/**
 * @brief Cuts the words out of the cover.
 * @param made   the decision, which receives the words
 * @param search the search
 * @return false when memory runs out
 */
static bool open_records(decision *made, title_search *search) {
    bool chosen[SIGHTS] = {false};
    choose_sights(search, chosen);
    title_record *fresh = calloc(1U, sizeof *fresh);
    if (fresh == NULL) {
        return false;
    }
    for (int index = 0; index < search->count && made->count < RECORDS; index++) {
        if (!chosen[index]) {
            continue;
        }
        if (title_record_open(fresh, &search->text, &search->picture, &search->sights[index], made->fonts)) {
            keep_record(made, fresh);
        } else {
            title_record_close(fresh);
        }
    }
    free(fresh);
    return true;
}

/**
 * @brief What it costs to believe that a word was written by a typewriter, whose letters all stand equally far apart.
 * @param record the word with its scores
 * @param fonts  the fonts
 * @return the cost, below 0 where the letters do stand that way
 */
static float even_cost(const title_record *record, title_fonts *fonts) {
    const float unevenness = record->spellings.length < EVEN_LETTERS ? TITLE_FAR : title_record_unevenness(record, fonts);
    return unevenness >= TITLE_FAR ? EVEN_COST : EVEN_WEIGHT * fmaxf(-1.0F, fminf(1.0F, (unevenness - EVEN_MIDDLE) / EVEN_SPAN));
}

/**
 * @brief Corrects what the comparison cannot know: whether it was a typewriter, and that script differs more than print.
 * @param record the word with its scores
 * @param fonts  the fonts
 */
static void weigh_kinds(title_record *record, title_fonts *fonts) {
    float usual = TITLE_FAR;
    float script = TITLE_FAR;
    const float even = even_cost(record, fonts);
    for (int number = 1; number <= TITLE_FONTS; number++) {
        const title_face *face = &fonts->faces[number];
        if (face->even && record->scores[number] < TITLE_FAR) {
            record->scores[number] = fmaxf(0.0F, record->scores[number] + even);
        }
        if (face->kind == TITLE_KIND_SCRIPT) {
            script = fminf(script, record->scores[number]);
        } else {
            usual = fminf(usual, record->scores[number]);
        }
    }
    if (script <= SCRIPT_SCORE || script > SCRIPT_LIMIT || script > usual - SCRIPT_LEAD) {
        return;
    }
    for (int number = 1; number <= TITLE_FONTS; number++) {
        record->scores[number] =
            fonts->faces[number].kind == TITLE_KIND_SCRIPT ? record->scores[number] - script + SCRIPT_SCORE : TITLE_FAR;
    }
}

/**
 * @brief Compares all words with all fonts, first coarsely, and then exactly with those that come close to one of them.
 * @param made the decision with its words
 */
static void compare_records(decision *made) {
    bool wanted[TITLE_FONTS + 1] = {false};
    for (int number = 1; number <= TITLE_FONTS; number++) {
        wanted[number] = made->fonts->faces[number].font != NULL;
    }
    bool closer[TITLE_FONTS + 1] = {false};
    for (int index = 0; index < made->count; index++) {
        title_record *record = &made->records[index];
        title_record_compare(record, made->fonts, TITLE_COARSE, wanted);
        for (int look = 0; look < CLOSER_LOOK; look++) {
            const int best = title_record_best(record);
            closer[best] = best > 0;
            record->scores[best] = TITLE_FAR;
        }
    }
    for (int index = 0; index < made->count; index++) {
        title_record_compare(&made->records[index], made->fonts, TITLE_FINE, closer);
        weigh_kinds(&made->records[index], made->fonts);
    }
}

/**
 * @brief How far the closest font is from a word.
 * @param record the word
 * @return its difference
 */
static float least(const title_record *record) { return record->scores[title_record_best(record)]; }

/**
 * @brief Number of letters and digits in a part of the title.
 * @param text   the title
 * @param from   place of the first character
 * @param behind place behind the last one
 * @return their number
 */
static int count_letters(const title_text *text, int from, int behind) {
    int count = 0;
    for (int place = from; place < behind; place++) {
        count += title_is_letter(text, place) ? 1 : 0;
    }
    return count;
}

/**
 * @brief What it costs to believe that a word shows its part of the title.
 * @param made   the decision
 * @param record the word
 * @return less for one that is more likely
 */
static float belief_cost(const decision *made, const title_record *record) {
    const int letters = count_letters(made->text, record->sight.from, record->sight.behind);
    return least(record) - LENGTH_GAIN * (float)(letters < LENGTH_MOST ? letters : LENGTH_MOST) +
           (title_cuts_word(made->text, record->sight.from, record->sight.behind) ? CUT_COST : 0.0F);
}

/**
 * @brief Whether a piece of a word is believed although its shape says little.
 * @param sight the piece
 * @return true for a long one that was read without a mistake
 */
static bool is_certain_piece(const title_sight *sight) {
    return sight->cost <= 0.0F && sight->behind - sight->from >= CERTAIN_LETTERS;
}

/**
 * @brief Gives the characters a word shows to it, unless others have too many of them.
 * @param made  the decision
 * @param index number of the word
 */
static void take_letters(decision *made, int index) {
    const title_record *record = &made->records[index];
    const float difference = least(record);
    const int from = record->sight.from;
    const int behind = record->sight.behind;
    const bool may_cut = difference <= LIMIT || is_certain_piece(&record->sight);
    if (difference > PLACE_LIMIT || (!may_cut && title_cuts_word(made->text, from, behind))) {
        return;
    }
    int open = 0;
    for (int place = from; place < behind; place++) {
        open += made->letters[place].record < 0 && title_is_letter(made->text, place) ? 1 : 0;
    }
    if ((float)open < FREE_LETTERS * (float)count_letters(made->text, from, behind)) {
        return;
    }
    for (int place = from; place < behind; place++) {
        if (made->letters[place].record < 0) {
            made->letters[place].record = index;
        }
    }
}

/**
 * @brief The place behind the word of the title that begins at a place.
 * @param text the title
 * @param from place of a letter
 * @return the first place without a letter
 */
static int word_behind(const title_text *text, int from) {
    int behind = from;
    while (behind < text->length && title_is_letter(text, behind)) {
        behind++;
    }
    return behind;
}

/**
 * @brief Takes a piece of a word back when the rest of the word is unknown and the piece fits only so-so.
 * @param made   the decision
 * @param from   place of the first letter of the word
 * @param behind place behind the last one
 */
static void drop_pieces(decision *made, int from, int behind) {
    bool whole = true;
    for (int place = from; place < behind; place++) {
        whole = whole && made->letters[place].record >= 0;
    }
    for (int place = from; !whole && place < behind; place++) {
        const int record = made->letters[place].record;
        if (record < 0 || least(&made->records[record]) <= PART_LIMIT || is_certain_piece(&made->records[record].sight)) {
            continue;
        }
        for (int other = 0; other < made->text->length; other++) {
            made->letters[other].record = made->letters[other].record == record ? -1 : made->letters[other].record;
        }
    }
}

/**
 * @brief Decides which word shows which characters.
 * @param made the decision with its compared words
 */
static void assign_letters(decision *made) {
    for (int place = 0; place < made->text->length; place++) {
        made->letters[place].record = -1;
    }
    bool done[RECORDS] = {false};
    for (int round = 0; round < made->count; round++) {
        int next = -1;
        for (int index = 0; index < made->count; index++) {
            if (!done[index] &&
                (next < 0 || belief_cost(made, &made->records[index]) < belief_cost(made, &made->records[next]))) {
                next = index;
            }
        }
        done[next] = true;
        take_letters(made, next);
    }
    for (int from = 0; from < made->text->length;) {
        const int behind = word_behind(made->text, from);
        drop_pieces(made, from, behind);
        from = behind + 1;
    }
}

/**
 * @brief Number of characters a word shows in the end.
 * @param made  the decision
 * @param index number of the word
 * @return their number, without spaces and signs
 */
static int count_owned(const decision *made, int index) {
    int count = 0;
    for (int place = 0; place < made->text->length; place++) {
        count += made->letters[place].record == index && title_is_letter(made->text, place) ? 1 : 0;
    }
    return count;
}

/**
 * @brief Whether two words stand on one line and are equally high.
 * @param first  a word
 * @param second another one
 * @return true when they do
 */
static bool is_same_line(const title_sight *first, const title_sight *second) {
    // The corners begin with the upper left one and end with the lower left one
    const float high = first->corners[TITLE_CORNERS - 1] - first->corners[1];
    const float other = second->corners[TITLE_CORNERS - 1] - second->corners[1];
    return fabsf(high - other) < SAME_LINE * high && fabsf(first->corners[1] - second->corners[1]) < SAME_LINE * high;
}

/**
 * @brief How much further away a font may be from a word because others use it as well.
 * @param made    the decision
 * @param members for each word whether it is one of them
 * @param index   number of the word
 * @return the difference beyond #TOGETHER and #SHARED_LIMIT
 */
static float shared_gain(const decision *made, const bool members[RECORDS], int index) {
    const title_record *record = &made->records[index];
    bool line = false;
    for (int other = 0; other < made->count; other++) {
        line = line || (other != index && members[other] && is_same_line(&record->sight, &made->records[other].sight));
    }
    return (line ? LINE_GAIN : 0.0F) + (record->spellings.length <= SHORT_LETTERS ? SHORT_GAIN : 0.0F);
}

/**
 * @brief Finds the font that serves several words best.
 * @param made    the decision
 * @param members for each word whether it is one of them
 * @param loss    receives how much further away than its closest font it is for the word it suits least, without shared_gain()
 * @return its number, or 0 when none is close enough for all of them
 */
static int shared_font(const decision *made, const bool members[RECORDS], float *loss) {
    int count = 0;
    float gains[RECORDS] = {0.0F};
    float closest[RECORDS] = {0.0F};
    for (int index = 0; index < made->count; index++) {
        count += members[index] ? 1 : 0;
        closest[index] = members[index] ? least(&made->records[index]) : 0.0F;
        gains[index] = members[index] ? shared_gain(made, members, index) : 0.0F;
    }
    int best = 0;
    float best_sum = 0.0F;
    *loss = TITLE_FAR;
    for (int number = 1; number <= TITLE_FONTS; number++) {
        float sum = 0.0F;
        float most = 0.0F;
        bool fits = true;
        for (int index = 0; index < made->count && fits; index++) {
            if (!members[index]) {
                continue;
            }
            const float score = made->records[index].scores[number];
            const float limit =
                count > 1 ? fminf(SHARED_LIMIT, closest[index] + TOGETHER) + gains[index] : fminf(LIMIT, closest[index] + NEAR);
            fits = score <= limit;
            sum += score;
            most = fmaxf(most, score - closest[index] - gains[index]);
        }
        if (fits) {
            *loss = fminf(*loss, most);
            if (best == 0 || sum < best_sum) {
                best = number;
                best_sum = sum;
            }
        }
    }
    return best;
}

/** @brief Words that share a font. */
typedef struct {
    bool members[RECORDS][RECORDS]; /**< @brief For each group and each word whether the word belongs to it. */
    int count;                      /**< @brief Number of groups. */
} word_groups;

/**
 * @brief Finds the two groups that lose least when they share a font.
 * @param made   the decision
 * @param groups the groups
 * @param pair   receives the numbers of both
 * @return what they lose, or #TITLE_FAR when no two groups can share one
 */
static float closest_groups(const decision *made, const word_groups *groups, int pair[2]) {
    float lowest = TITLE_FAR;
    for (int first = 0; first < groups->count; first++) {
        for (int second = first + 1; second < groups->count; second++) {
            bool both[RECORDS] = {false};
            for (int index = 0; index < made->count; index++) {
                both[index] = groups->members[first][index] || groups->members[second][index];
            }
            float loss = TITLE_FAR;
            (void)shared_font(made, both, &loss);
            if (loss < lowest) {
                lowest = loss;
                pair[0] = first;
                pair[1] = second;
            }
        }
    }
    return lowest;
}

/**
 * @brief Gathers the words of a title in groups wherever one font fits them all nearly as well as their own.
 * @param made   the decision with its letters
 * @param groups receives the groups
 */
static void gather_words(const decision *made, word_groups *groups) {
    memset(groups, 0, sizeof *groups);
    for (int index = 0; index < made->count; index++) {
        if (count_owned(made, index) > 0 && least(&made->records[index]) <= LIMIT) {
            groups->members[groups->count++][index] = true;
        }
    }
    int pair[2] = {0, 0};
    while (closest_groups(made, groups, pair) <= TOGETHER) {
        groups->count--;
        for (int index = 0; index < made->count; index++) {
            groups->members[pair[0]][index] = groups->members[pair[0]][index] || groups->members[pair[1]][index];
            groups->members[pair[1]][index] = groups->members[groups->count][index];
        }
    }
}

/**
 * @brief Chooses a font for each group of words.
 * @param made the decision with its letters
 */
static void choose_fonts(decision *made) {
    word_groups groups;
    gather_words(made, &groups);
    for (int group = 0; group < groups.count; group++) {
        float loss = 0.0F;
        const int font = shared_font(made, groups.members[group], &loss);
        int letters = 0;
        for (int index = 0; index < made->count; index++) {
            letters += groups.members[group][index] ? count_owned(made, index) : 0;
        }
        const bool is_enough =
            letters > SHORT_LETTERS || LEAST_SHARE * letters >= count_letters(made->text, 0, made->text->length);
        for (int index = 0; index < made->count; index++) {
            made->font_of[index] = groups.members[group][index] && is_enough ? font : made->font_of[index];
        }
    }
}

/**
 * @brief Whether the reader saw a word in one case only.
 * @param text  the title
 * @param sight the word
 * @param cases the characters of the title in that case
 * @return true when all of its letters are in it, and at least one is not in the other case as well
 */
static bool is_read_as(const title_text *text, const title_sight *sight, const uint32_t *cases) {
    bool only = sight->has_read;
    bool some = false;
    for (int place = sight->from; only && place < sight->behind; place++) {
        const uint32_t read = sight->read[place - sight->from];
        const bool has_case = text->upper[place] != text->lower[place];
        only = !has_case || read == cases[place] || (read != text->upper[place] && read != text->lower[place]);
        some = some || (has_case && read == cases[place]);
    }
    return only && some;
}

/**
 * @brief The character at a place of the title that no word shows, as a word writes it that covers more than that.
 * @param made  the decision
 * @param place the place
 * @return the character as the closest of such words has it, or that of the title without one
 */
static uint32_t hinted_character(const decision *made, int place) {
    uint32_t character = made->text->written[place];
    float closest = HINT_LIMIT;
    for (int index = 0; index < made->count; index++) {
        const title_record *record = &made->records[index];
        const int best = title_record_best(record);
        if (record->sight.from <= place && place < record->sight.behind && record->sight.cost <= HINT_COST &&
            record->scores[best] < closest) {
            closest = record->scores[best];
            character = record->spellings.words[record->spelling_of[best]][place - record->sight.from];
        }
    }
    return character;
}

/**
 * @brief Writes the characters of the title as the cover does.
 * @param made the decision with its fonts
 */
static void write_letters(decision *made) {
    const title_text *text = made->text;
    for (int place = 0; place < text->length; place++) {
        known_letter *letter = &made->letters[place];
        letter->look.character = text->written[place];
        if (letter->record < 0) {
            letter->look.character = hinted_character(made, place);
            continue;
        }
        const title_record *record = &made->records[letter->record];
        const int font = made->font_of[letter->record];
        letter->look.font = font;
        // The shape cannot tell capitals from small letters in a font whose small letters are low capitals
        const bool is_clear = font == 0 || record->spellings.length >= CASE_LETTERS;
        if (is_clear && is_read_as(text, &record->sight, text->upper)) {
            letter->look.character = text->upper[place];
        } else if (is_clear && is_read_as(text, &record->sight, text->lower)) {
            letter->look.character = text->lower[place];
        } else {
            // Without a font of its own the closest one tells the case
            const int closest = font > 0 ? font : title_record_best(record);
            letter->look.character = record->spellings.words[record->spelling_of[closest]][place - record->sight.from];
        }
    }
}

/** @brief Letters in one case. */
typedef struct {
    int known; /**< @brief Characters a word shows, digits included. */
    int cased; /**< @brief Letters among them that have two cases. */
    int upper; /**< @brief Capitals among those. */
} case_count;

/**
 * @brief Counts capitals and small letters that were found in a part of the title.
 * @param made   the decision
 * @param from   place of the first character
 * @param behind place behind the last one
 * @return the numbers
 */
static case_count count_cases(const decision *made, int from, int behind) {
    case_count count = {0, 0, 0};
    for (int place = from; place < behind; place++) {
        if (made->letters[place].record < 0 || !title_is_letter(made->text, place)) {
            continue;
        }
        count.known++;
        if (made->text->upper[place] != made->text->lower[place]) {
            count.cased++;
            count.upper += made->letters[place].look.character == made->text->upper[place] ? 1 : 0;
        }
    }
    return count;
}

/**
 * @brief Writes the characters no word shows in the case of the others, where that is the same everywhere.
 * @param made        the decision
 * @param from        place of the first character
 * @param behind      place behind the last one
 * @param least_known how many characters have to be known
 * @param small       whether small letters may spread as well as capitals
 */
static void spread_case(decision *made, int from, int behind, float least_known, bool small) {
    const case_count count = count_cases(made, from, behind);
    const bool upper = count.upper == count.cased;
    if (count.cased < CASE_LETTERS || (float)count.known < least_known || (!upper && (count.upper > 0 || !small))) {
        return;
    }
    for (int place = from; place < behind; place++) {
        if (made->letters[place].record < 0) {
            made->letters[place].look.character = upper ? made->text->upper[place] : made->text->lower[place];
        }
    }
}

/**
 * @brief Finds the first letter of a word that has a color.
 * @param made  the decision with its colors
 * @param index number of the word
 * @return the letter, or `NULL` for a word whose color is unknown
 */
static const known_letter *colored_letter(const decision *made, int index) {
    for (int place = 0; place < made->text->length; place++) {
        if (made->letters[place].record == index && made->letters[place].look.colored) {
            return &made->letters[place];
        }
    }
    return NULL;
}

/** @brief What a word has to have to be the main one of a title. */
typedef enum {
    HAS_FONT, /**< @brief A font of its own. */
    HAS_COLOR /**< @brief A color. */
} main_quality;

/**
 * @brief Finds the largest word of a title that has a quality.
 * @param made    the decision
 * @param quality the quality
 * @return its number, or -1 without one
 */
static int main_record(const decision *made, main_quality quality) {
    int best = -1;
    double most = 0.0;
    for (int index = 0; index < made->count; index++) {
        const int owned = count_owned(made, index);
        const bool lacks_font = quality == HAS_FONT && made->font_of[index] == 0;
        const bool lacks_color = quality == HAS_COLOR && colored_letter(made, index) == NULL;
        if (owned == 0 || lacks_font || lacks_color) {
            continue;
        }
        const double size =
            (double)made->records[index].sight.height * ui_exact_power((double)owned / (double)TITLE_LETTERS, LENGTH_POWER);
        if (size > most) {
            most = size;
            best = index;
        }
    }
    return best;
}

/**
 * @brief The mean of some colors.
 * @param colors the colors
 * @param from   number of the first one
 * @param behind number behind the last one
 * @return their mean
 */
static ui_lab mean_color(const ui_lab *colors, int from, int behind) {
    ui_lab_sum sum = {0.0, 0.0, 0.0, 0};
    for (int index = from; index < behind; index++) {
        ui_lab_sum_add(&sum, colors[index]);
    }
    return ui_lab_sum_mean(&sum);
}

/**
 * @brief Finds where the color of a word changes. A word has one color unless whole groups of its letters differ clearly.
 * @param colors the colors of its letters
 * @param count  their number, at least 1
 * @param cut    whether the word begins within a word of the title, whose letters before it may have the color of the first one
 * @param starts receives the first letter of each group, and behind them `count`
 * @return the number of groups
 */
static int color_groups(const ui_lab *colors, int count, bool cut, int starts[WORD_COLORS + 1]) {
    int groups = 1;
    bool clear = true;
    starts[0] = 0;
    for (int index = 1; index < count && clear; index++) {
        const ui_lab before = mean_color(colors, starts[groups - 1], index);
        ui_lab hue = colors[index];
        hue.lightness = before.lightness;
        if (ui_lab_distance(before, colors[index]) > COLOR_STEP && ui_lab_distance(before, hue) > HUE_STEP) {
            // One letter alone is more likely a mistake, except at the end or where a word was cut
            clear = groups < WORD_COLORS && (index - starts[groups - 1] > 1 || (cut && groups == 1));
            if (clear) {
                starts[groups++] = index;
            }
        }
    }
    groups = clear ? groups : 1;
    starts[groups] = count;
    return groups;
}

/**
 * @brief Gives the characters of a word their colors.
 * @param made  the decision
 * @param index number of the word
 */
static void color_record(decision *made, int index) {
    const title_record *record = &made->records[index];
    ui_lab found[TITLE_WORD];
    bool known[TITLE_WORD];
    if (made->font_of[index] == 0 && least(record) > COLOR_LIMIT) {
        return;
    }
    title_record_colors(record, made->fonts, found, known);
    ui_lab colors[TITLE_WORD];
    int places[TITLE_WORD];
    int count = 0;
    for (int letter = 0; letter < record->spellings.length; letter++) {
        if (known[letter] && made->letters[record->sight.from + letter].record == index) {
            colors[count] = found[letter];
            places[count++] = record->sight.from + letter;
        }
    }
    if (count == 0) {
        return;
    }
    int starts[WORD_COLORS + 1];
    const int from = record->sight.from;
    const bool cut = from > 0 && title_is_letter(made->text, from) && title_is_letter(made->text, from - 1);
    int groups = color_groups(colors, count, cut, starts);
    if (made->font_of[index] == 0 && least(record) > COLORS_LIMIT) {
        groups = 1;
        starts[1] = count;
    }
    for (int place = record->sight.from; place < record->sight.behind; place++) {
        if (made->letters[place].record != index) {
            continue;
        }
        // A sign without a color has that of the letter before it
        int group = 0;
        while (group + 1 < groups && places[starts[group + 1]] <= place) {
            group++;
        }
        made->letters[place].color = mean_color(colors, starts[group], starts[group + 1]);
        made->letters[place].look.colored = true;
    }
}

/**
 * @brief Gives a letter nobody could see the look of the one beside it in the same word.
 * @param made   the decision
 * @param place  place of the letter
 * @param beside place of the other one
 */
static void follow_neighbor(decision *made, int place, int beside) {
    const bool are_letters =
        beside >= 0 && beside < made->text->length && title_is_letter(made->text, place) && title_is_letter(made->text, beside);
    if (!are_letters) {
        return;
    }
    known_letter *letter = &made->letters[place];
    if (letter->record < 0 && !letter->look.colored && made->letters[beside].look.colored) {
        letter->look.font = made->letters[beside].look.font;
        letter->look.colored = true;
        letter->color = made->letters[beside].color;
    }
}

/**
 * @brief Gives every character that is still without a look one. A letter gets that of its neighbor in the same word, or else
 * that of the largest word, and a sign gets that of the character before it.
 * @param made the decision
 */
static void complete_letters(decision *made) {
    for (int place = made->text->length - 1; place >= 0; place--) {
        follow_neighbor(made, place, place + 1);
    }
    for (int place = 0; place < made->text->length; place++) {
        follow_neighbor(made, place, place - 1);
    }
    const int main_font = main_record(made, HAS_FONT);
    const int main_color = main_record(made, HAS_COLOR);
    const known_letter *seen = main_font >= 0 ? colored_letter(made, main_font) : NULL;
    if (seen == NULL && main_color >= 0) {
        seen = colored_letter(made, main_color);
    }
    const known_letter usual = seen != NULL ? *seen : (known_letter){.record = -1};
    const int font = main_font >= 0 ? made->font_of[main_font] : 0;
    for (int place = 0; place < made->text->length; place++) {
        known_letter *letter = &made->letters[place];
        const bool is_sign = !title_is_letter(made->text, place) && letter->record < 0 && place > 0;
        if (letter->look.font == 0) {
            letter->look.font = is_sign ? letter[-1].look.font : font;
        }
        if (!letter->look.colored) {
            const known_letter *model = is_sign ? &letter[-1] : &usual;
            letter->color = model->color;
            letter->look.colored = model->look.colored;
        }
    }
}

/**
 * @brief Makes nearly equal colors of a title the same, and writes them down.
 * @param made the decision
 */
static void join_colors(decision *made) {
    ui_lab kinds[TITLE_LETTERS];
    int count = 0;
    for (int place = 0; place < made->text->length; place++) {
        known_letter *letter = &made->letters[place];
        if (!letter->look.colored) {
            continue;
        }
        int kind = 0;
        while (kind < count && ui_lab_distance(kinds[kind], letter->color) >= SAME_COLOR) {
            kind++;
        }
        if (kind == count) {
            kinds[count++] = letter->color;
        }
        bool shown = false;
        const ui_color color = ui_lab_color(kinds[kind], &shown);
        letter->look.color = (uint32_t)(color.r * (float)UINT8_MAX + 0.5F) << 16U |
                             (uint32_t)(color.g * (float)UINT8_MAX + 0.5F) << 8U | (uint32_t)(color.b * (float)UINT8_MAX + 0.5F);
    }
}

bool title_search_finish(title_search *search, title_fonts *fonts, title_letter *letters) {
    decision *made = calloc(1U, sizeof *made);
    title_record *records = calloc(RECORDS, sizeof *records);
    if (made == NULL || records == NULL) {
        free(made);
        free(records);
        return false;
    }
    made->text = &search->text;
    made->fonts = fonts;
    made->records = records;
    const bool ok = open_records(made, search);
    if (ok) {
        compare_records(made);
        assign_letters(made);
        choose_fonts(made);
        write_letters(made);
        const int length = search->text.length;
        spread_case(made, 0, length, KNOWN_LETTERS * (float)count_letters(&search->text, 0, length), true);
        for (int from = 0; from < length;) {
            const int behind = word_behind(&search->text, from);
            spread_case(made, from, behind, 0.0F, false);
            from = behind + 1;
        }
        for (int index = 0; index < made->count; index++) {
            color_record(made, index);
        }
        complete_letters(made);
        join_colors(made);
        for (int place = 0; place < length; place++) {
            letters[place] = made->letters[place].look;
        }
    }
    for (int index = 0; index < made->count; index++) {
        title_record_close(&records[index]);
    }
    free(records);
    free(made);
    return ok;
}
