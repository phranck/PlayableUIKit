/**
 * @file example-pages.c
 * @brief Examples of blocks and forms, a page of settings that consists of them, and an alert above that page.
 */
#include "making.h"
#include <compounds/field.h>
#include <compounds/page-head.h>
#include <controls/recess.h>
#include <controls/tile.h>
#include <kit/number.h>

/** @brief Width of a screen in points. */
#define SCREEN_WIDTH 390.0F
/** @brief Points above the head of the page and below its field. */
#define SCREEN_MARGIN 16.0F
/** @brief Points of the block that have scrolled away in one example. */
#define SCROLLED 30.0F
/** @brief The most items of a page. */
#define PAGE_ITEMS 4
/** @brief The most keys of a block. */
#define PAGE_KEYS 6
/** @brief The most fields of a form. */
#define PAGE_FIELDS 2

/** @brief A block with room for its keys. */
typedef struct {
    compound_block block;               /**< @brief The block. */
    compound_block_key keys[PAGE_KEYS]; /**< @brief Its keys. */
} made_block;

/** @brief A form with room for its fields and its key. */
typedef struct {
    compound_form form;                      /**< @brief The form. */
    compound_form_field fields[PAGE_FIELDS]; /**< @brief Its fields. */
    compound_block_key keys[1];              /**< @brief The key that ends it. */
} made_form;

/** @brief What the answers of one item change. */
typedef struct {
    compound_block_key *keys;    /**< @brief The keys of a block, or NULL for another item. */
    int count;                   /**< @brief Their number. */
    compound_form_field *fields; /**< @brief The fields of a form, or NULL for another item. */
} changed_item;

/** @brief The metals to choose from. */
static const made_block METALS = {
    .block = {.name = "METAL", .count = 3},
    .keys = {{.word = "LIGHT",
              .key = {.key = {.use = CONTROL_CHOOSES, .on = true},
                      .lamp = {.there = true, .color = CONTROL_GREEN_LIGHT, .strength = 1.0F}}},
             {.word = "MEDIUM", .key = {.key = {.use = CONTROL_CHOOSES}, .lamp = {.there = true, .color = CONTROL_GREEN_LIGHT}}},
             {.word = "DARK", .key = {.key = {.use = CONTROL_CHOOSES}, .lamp = {.there = true, .color = CONTROL_GREEN_LIGHT}}}}};
/** @brief Switches in two rows. */
static const made_block SWITCHES = {
    .block = {.name = "SOUNDS", .count = PAGE_KEYS},
    .keys = {{.word = "KEYS",
              .key = {.key = {.use = CONTROL_SWITCHES, .on = true},
                      .lamp = {.there = true, .color = CONTROL_GREEN_LIGHT, .strength = 1.0F}}},
             {.word = "START", .key = {.key = {.use = CONTROL_SWITCHES}, .lamp = {.there = true, .color = CONTROL_GREEN_LIGHT}}},
             {.word = "END", .key = {.key = {.use = CONTROL_SWITCHES}, .lamp = {.there = true, .color = CONTROL_GREEN_LIGHT}}},
             {.word = "ON AIR", .key = {.key = {.use = CONTROL_SWITCHES}, .lamp = {.there = true, .color = CONTROL_GREEN_LIGHT}}},
             {.word = "SLEEP", .key = {.key = {.use = CONTROL_SWITCHES}, .lamp = {.there = true, .color = CONTROL_GREEN_LIGHT}}},
             {.word = "LOCKED",
              .key = {.key = {.use = CONTROL_SWITCHES, .locked = true}, .lamp = {.there = true, .color = CONTROL_GREEN_LIGHT}}}}};
/** @brief A display between two keys. */
static const made_block SPEED = {.block = {.name = "SPEED", .count = 3},
                                 .keys = {{.word = "SLOWER", .key = {.sign = {.width = 24.0F, .height = 24.0F}}},
                                          {.shown = "1.2x"},
                                          {.word = "FASTER", .key = {.sign = {.width = 24.0F, .height = 24.0F}}}}};

/**
 * @brief Copies a block and gives it what depends on the examples.
 * @param set   the examples
 * @param block the block
 * @return the copy, whose keys lie behind it, or NULL when there is no room
 */
static made_block *keep_block(examples *set, const made_block *block) {
    made_block *const made = example_keep(set, block, sizeof *block);
    if (made == NULL) {
        return NULL;
    }
    made->block.metal = set->metal;
    made->block.raster = compound_raster_of(SCREEN_WIDTH);
    made->block.name_type = example_type(set, 13.0F, 16.0F);
    made->block.word_type = example_type(set, 11.0F, 14.0F);
    made->block.keys = made->keys;
    for (int index = 0; index < made->block.count; index++) {
        if (made->keys[index].key.sign.width > 0.0F) {
            made->keys[index].key.sign = index == 0 ? EXAMPLE_MINUS : EXAMPLE_PLUS;
        }
    }
    return made;
}

/**
 * @brief Makes a form to sign in.
 * @param set    the examples
 * @param active true while somebody writes in its first field
 * @return the form, or NULL when there is no room
 */
static made_form *keep_form(examples *set, bool active) {
    const control_type letters = example_type(set, 16.0F, 20.0F);
    const made_form form = {
        .form = {.metal = set->metal,
                 .raster = compound_raster_of(SCREEN_WIDTH),
                 .name = "ACCOUNT",
                 .name_type = example_type(set, 13.0F, 16.0F),
                 .word_type = example_type(set, 11.0F, 14.0F),
                 .field_count = PAGE_FIELDS,
                 .key_count = 1},
        .fields = {{.label = "NAME", .writing = {.type = letters, .text = "tim", .mark = 3, .anchor = 3, .active = active}},
                   {.label = "PASSWORD", .writing = {.type = letters, .text = "geheim", .hidden = true}}},
        .keys = {{.word = "SIGN IN", .key = {.key = {.color = CONTROL_GREEN_CAP}}}}};
    made_form *const made = example_keep(set, &form, sizeof form);
    if (made != NULL) {
        made->form.fields = made->fields;
        made->form.keys = made->keys;
    }
    return made;
}

/**
 * @brief Takes the action of a block or a form into its state.
 * @param held   the ::changed_item
 * @param action its action, #COMPOUND_BLOCK_PRESSED for a block
 */
static void answer_item(void *held, ui_action action) {
    const changed_item *const item = held;
    const int place = (int)action.value;
    if (item->keys != NULL && action.name == COMPOUND_BLOCK_PRESSED) {
        for (int index = 0; index < item->count && item->keys[place].key.key.use == CONTROL_CHOOSES; index++) {
            item->keys[index].key.key.on = false;
            item->keys[index].key.lamp.strength = 0.0F;
        }
        example_press_key(&item->keys[place].key);
    }
    if (item->fields == NULL || action.name < COMPOUND_FORM_PLACED) {
        return;
    }
    const bool placed = action.name < COMPOUND_FORM_EXTENDED;
    const uint32_t chosen = action.name - (placed ? (uint32_t)COMPOUND_FORM_PLACED : (uint32_t)COMPOUND_FORM_EXTENDED);
    for (uint32_t index = 0U; index < PAGE_FIELDS; index++) {
        item->fields[index].writing.active = index == chosen;
    }
    control_writing *const writing = &item->fields[chosen].writing;
    writing->mark = place;
    writing->anchor = placed ? place : writing->anchor;
}

/**
 * @brief Takes the action of a field into the item it belongs to.
 * @param held   the ::changed_item of every item in their order
 * @param action its action, whose name holds the number of the item
 */
static void answer_field(void *held, ui_action action) {
    changed_item *const items = held;
    const ui_action own = {.name = ui_member_part(action.name), .value = action.value};
    answer_item(&items[ui_member_number(action.name) - 1U], own);
}

/**
 * @brief The recess a field lies in, as wide as the columns of the screen.
 * @param set    the examples
 * @param height height of the field in points
 * @return its state
 */
static control_recess recess_of(const examples *set, float height) {
    const compound_raster raster = compound_raster_of(SCREEN_WIDTH);
    return (control_recess){.metal = set->metal,
                            .form = CONTROL_SEAMED_RECESS,
                            .width = compound_raster_span(&raster, raster.columns),
                            .height = height,
                            .corner = CONTROL_OUTER_CORNER};
}

/**
 * @brief Begins an example with the recess of a field.
 * @param set    the examples
 * @param title  its name
 * @param height height of the field in points
 */
static void begin_field(examples *set, example_title title, float height) {
    const control_recess recess = recess_of(set, height);
    (void)example_alone(set, title, control_recess_kind(), &recess, sizeof recess,
                        (example_size){recess.width, height, CONTROL_RECESS_ROOM});
}

/**
 * @brief An example of one block.
 * @param set   the examples
 * @param name  name of its state
 * @param block the block
 */
static void make_block(examples *set, const char *name, const made_block *block) {
    made_block *const made = keep_block(set, block);
    if (made == NULL) {
        return;
    }
    begin_field(set, (example_title){"Block", name}, compound_block_height(&made->block));
    example_show(set, compound_block_kind(), &made->block, EXAMPLE_MARGIN, EXAMPLE_MARGIN);
    const changed_item item = {.keys = made->keys, .count = made->block.count};
    example_let_answer(set, answer_item, example_keep(set, &item, sizeof item));
}

/**
 * @brief All blocks.
 * @param set the examples
 */
static void make_blocks(examples *set) {
    make_block(set, "One of several", &METALS);
    make_block(set, "Two rows of switches", &SWITCHES);
    make_block(set, "Display between keys", &SPEED);
    made_block changed = METALS;
    changed.block.name = NULL;
    make_block(set, "Words alone", &changed);
    for (int index = 0; index < changed.block.count; index++) {
        changed.keys[index].word = NULL;
    }
    make_block(set, "Without a head", &changed);
    changed = METALS;
    changed.block.previews = true;
    make_block(set, "Room for a preview", &changed);
    changed = SWITCHES;
    changed.block.covered = SCROLLED;
    make_block(set, "Scrolled below its head", &changed);
    changed = SWITCHES;
    for (int index = 0; index < changed.block.count; index++) {
        changed.keys[index].key.key.picture = set->icon;
        changed.keys[index].key.key.use = CONTROL_CHOOSES;
    }
    make_block(set, "Pictures", &changed);
}

/**
 * @brief Forms at rest and while somebody writes.
 * @param set the examples
 */
static void make_forms(examples *set) {
    const char *const names[] = {"At rest", "While somebody writes"};
    for (int index = 0; index < UI_COUNT(names); index++) {
        made_form *const made = keep_form(set, index > 0);
        if (made == NULL) {
            return;
        }
        begin_field(set, (example_title){"Form", names[index]}, compound_form_height(&made->form));
        example_show(set, compound_form_kind(), &made->form, EXAMPLE_MARGIN, EXAMPLE_MARGIN);
        const changed_item item = {.fields = made->fields};
        example_let_answer(set, answer_item, example_keep(set, &item, sizeof item));
    }
}

/**
 * @brief A page of settings.
 * @param set  the examples
 * @param name name of its state
 * @return the height of the page in points, 0 when there is no room
 */
static float make_page(examples *set, const char *name) {
    made_block *const metals = keep_block(set, &METALS);
    made_block *const speed = keep_block(set, &SPEED);
    made_form *const form = keep_form(set, false);
    if (metals == NULL || speed == NULL || form == NULL) {
        return 0.0F;
    }
    const compound_way ways[] = {{.name = "Sounds",
                                  .name_type = example_type(set, 16.0F, 20.0F),
                                  .note = "2 on",
                                  .note_type = example_type(set, 14.0F, 18.0F),
                                  .sign = EXAMPLE_ON}};
    const compound_field_item items[PAGE_ITEMS] = {{.block = &metals->block},
                                                   {.block = &speed->block},
                                                   {.way = example_keep(set, ways, sizeof ways)},
                                                   {.form = &form->form}};
    const compound_field field = {.metal = set->metal,
                                  .raster = compound_raster_of(SCREEN_WIDTH),
                                  .items = example_keep(set, items, sizeof items),
                                  .count = PAGE_ITEMS};
    const compound_page_head head = {
        .metal = set->metal, .raster = field.raster, .title = "Player", .text = "The metal is light.", .back = EXAMPLE_BACK};
    if (set->failed) {
        return 0.0F;
    }
    const float top = SCREEN_MARGIN + compound_page_head_height(&head) + COMPOUND_PAGE_HEAD_GAP;
    const float height = compound_field_height(&field);
    const control_recess recess = recess_of(set, height);
    const float left = (SCREEN_WIDTH - recess.width) / 2.0F;
    const changed_item changes[PAGE_ITEMS] = {{.keys = metals->keys, .count = metals->block.count},
                                              {.keys = speed->keys, .count = speed->block.count},
                                              {0},
                                              {.fields = form->fields}};
    example_begin_on_metal(set, (example_title){"Page of settings", name}, SCREEN_WIDTH, top + height + SCREEN_MARGIN);
    example_show(set, compound_page_head_kind(), example_keep(set, &head, sizeof head), left - COMPOUND_PAGE_HEAD_ROOM,
                 SCREEN_MARGIN - COMPOUND_PAGE_HEAD_ROOM);
    example_show(set, control_recess_kind(), example_keep(set, &recess, sizeof recess), left - CONTROL_RECESS_ROOM,
                 top - CONTROL_RECESS_ROOM);
    example_show(set, compound_field_kind(), example_keep(set, &field, sizeof field), left, top);
    example_let_answer(set, answer_field, example_keep(set, changes, sizeof changes));
    return top + height + SCREEN_MARGIN;
}

/**
 * @brief The same page below an alert.
 * @param set the examples
 */
static void make_covered_page(examples *set) {
    const float height = make_page(set, "Below an alert");
    const compound_alert alert = example_question(set);
    if (set->failed) {
        return;
    }
    example_show(set, compound_alert_kind(), example_keep(set, &alert, sizeof alert),
                 (SCREEN_WIDTH - COMPOUND_ALERT_WIDTH) / 2.0F - CONTROL_PANEL_ROOM,
                 (height - compound_alert_height(&alert)) / 2.0F - CONTROL_PANEL_ROOM);
    example_darken(set, COMPOUND_ALERT_BACKDROP);
}

void make_pages(examples *set) {
    make_blocks(set);
    make_forms(set);
    (void)make_page(set, "On a phone");
    make_covered_page(set);
}
