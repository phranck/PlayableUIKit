/**
 * @file control-values.c
 * @brief The values of the controls that a page needs: their states, what a view exchanges with its host, and their sizes.
 *
 * It belongs to the program of `values.c`, which writes them to `Web/Kit/control-values.js`.
 */
#include "output.h"
#include <controls/caption.h>
#include <controls/fader.h>
#include <controls/key.h>
#include <controls/lamp.h>
#include <controls/plate.h>
#include <controls/recess.h>
#include <controls/scroll-bar.h>
#include <kit/number.h>
#include <stdio.h>

/** @brief Fields of ::ui_part. Those of its ::ui_aid stand beside the others. */
static const field PART[] = {
    FIELD("name", ui_part, name),       FIELD("picture", ui_part, picture),
    FIELD("x", ui_part, place.x),       FIELD("y", ui_part, place.y),
    FIELD("width", ui_part, place.w),   FIELD("height", ui_part, place.h),
    FIELD("course", ui_part, course),   FIELD("touch", ui_part, touch),
    FIELD("role", ui_part, aid.role),   FIELD("disabled", ui_part, aid.disabled),
    FIELD("value", ui_part, aid.value), FIELD("low", ui_part, aid.low),
    FIELD("high", ui_part, aid.high),
};
/** @brief Fields of ::ui_course. */
static const field COURSE[] = {
    FIELD("moments", ui_course, moments),
    FIELD("count", ui_course, count),
    FIELD("start", ui_course, start),
    FIELD("repeats", ui_course, repeats),
};
/** @brief Fields of ::ui_moment. */
static const field MOMENT[] = {
    FIELD("at", ui_moment, at),
    FIELD("x", ui_moment, x),
    FIELD("y", ui_moment, y),
    FIELD("scaleX", ui_moment, scale_x),
    FIELD("scaleY", ui_moment, scale_y),
    FIELD("angle", ui_moment, angle),
    FIELD("opacity", ui_moment, opacity),
};
/** @brief Fields of ::ui_press. */
static const field PRESS_STEP[] = {
    FIELD("step", ui_press, step), FIELD("x", ui_press, x),       FIELD("y", ui_press, y),
    FIELD("part", ui_press, part), FIELD("time", ui_press, time), FIELD("turn", ui_press, turn),
};
/** @brief Fields of ::ui_action. */
static const field ACTION[] = {FIELD("name", ui_action, name), FIELD("value", ui_action, value)};

/** @brief Fields of ::control_caption. */
static const field CAPTION[] = {
    FIELD("metal", control_caption, metal),
    FIELD("sign", control_caption, sign),
    FIELD("font", control_caption, font),
    FIELD("text", control_caption, text),
};
/** @brief Fields of ::control_fader. */
static const field FADER[] = {
    FIELD("metal", control_fader, metal),    FIELD("width", control_fader, width),     FIELD("level", control_fader, level),
    FIELD("byHand", control_fader, by_hand), FIELD("snaps", control_fader, snaps),     FIELD("still", control_fader, still),
    FIELD("locked", control_fader, locked),  FIELD("focused", control_fader, focused),
};
/** @brief Fields of ::control_key. */
static const field KEY[] = {
    FIELD("metal", control_key, metal),    FIELD("shape", control_key, shape),   FIELD("color", control_key, color),
    FIELD("width", control_key, width),    FIELD("height", control_key, height), FIELD("down", control_key, down),
    FIELD("atOnce", control_key, at_once), FIELD("locked", control_key, locked), FIELD("focused", control_key, focused),
};
/** @brief Fields of ::control_lamp. */
static const field LAMP[] = {
    FIELD("metal", control_lamp, metal),   FIELD("width", control_lamp, width),       FIELD("height", control_lamp, height),
    FIELD("color", control_lamp, color),   FIELD("strength", control_lamp, strength), FIELD("bed", control_lamp, bed),
    FIELD("blinks", control_lamp, blinks), FIELD("calm", control_lamp, calm),         FIELD("still", control_lamp, still),
};
/** @brief Fields of ::control_plate. */
static const field PLATE[] = {
    FIELD("metal", control_plate, metal),   FIELD("lift", control_plate, lift),     FIELD("width", control_plate, width),
    FIELD("height", control_plate, height), FIELD("corner", control_plate, corner), FIELD("edged", control_plate, edged),
};
/** @brief Fields of ::control_recess. */
static const field RECESS[] = {
    FIELD("metal", control_recess, metal),   FIELD("form", control_recess, form),     FIELD("width", control_recess, width),
    FIELD("height", control_recess, height), FIELD("corner", control_recess, corner),
};
/** @brief Fields of ::control_scroll_bar. */
static const field SCROLL_BAR[] = {
    FIELD("metal", control_scroll_bar, metal),       FIELD("height", control_scroll_bar, height),
    FIELD("rows", control_scroll_bar, rows),         FIELD("seen", control_scroll_bar, seen),
    FIELD("position", control_scroll_bar, position), FIELD("seconds", control_scroll_bar, seconds),
    FIELD("locked", control_scroll_bar, locked),     FIELD("focused", control_scroll_bar, focused),
};

/** @brief The metals. */
static const named METAL[] = {{"light", CONTROL_LIGHT}, {"medium", CONTROL_MEDIUM}, {"dark", CONTROL_DARK}};
/** @brief How a key is made. The website has none of the shapes that need corners or a picture, so #KEY has no field for them. */
static const named KEY_SHAPE[] = {
    {"dish", CONTROL_DISH}, {"oval", CONTROL_OVAL}, {"round", CONTROL_ROUND}, {"square", CONTROL_SQUARE}};
/** @brief The colors of a key. */
static const named CAP_COLOR[] = {
    {"gray", CONTROL_GRAY_CAP},
    {"yellow", CONTROL_YELLOW_CAP},
    {"red", CONTROL_RED_CAP},
    {"green", CONTROL_GREEN_CAP},
    {"amberDisplay", CONTROL_AMBER_DISPLAY_CAP},
    {"blueDisplay", CONTROL_BLUE_DISPLAY_CAP},
    {"whiteDisplay", CONTROL_WHITE_DISPLAY_CAP},
    {"alarm", CONTROL_ALARM_CAP},
};
/** @brief The lights of a lamp. */
static const named LIGHT[] = {
    {"white", (int)CONTROL_WHITE_LIGHT}, {"green", (int)CONTROL_GREEN_LIGHT}, {"yellow", (int)CONTROL_YELLOW_LIGHT},
    {"amber", (int)CONTROL_AMBER_LIGHT}, {"red", (int)CONTROL_RED_LIGHT},     {"blue", (int)CONTROL_BLUE_LIGHT},
};
/** @brief What a lamp lies in. */
static const named LAMP_BED[] = {{"plate", CONTROL_LAMP_IN_PLATE},
                                 {"oval", CONTROL_LAMP_IN_OVAL},
                                 {"cap", CONTROL_LAMP_IN_CAP},
                                 {"tile", CONTROL_LAMP_IN_TILE}};
/** @brief The signs of a caption. */
static const named SIGN[] = {{"none", CONTROL_NO_SIGN}, {"minus", CONTROL_MINUS_SIGN}, {"plus", CONTROL_PLUS_SIGN}};
/** @brief How far a plate is above its ground. */
static const named PLATE_LIFT[] = {{"flat", CONTROL_PLATE_FLAT}, {"near", CONTROL_PLATE_NEAR}, {"high", CONTROL_PLATE_HIGH}};
/** @brief How a recess is made. */
static const named RECESS_FORM[] = {{"slot", CONTROL_SLOT}, {"display", CONTROL_DISPLAY_RECESS}};

/** @brief What pointer, finger, key or aid does. */
static const named PRESS[] = {
    {"over", UI_PRESS_OVER},
    {"away", UI_PRESS_AWAY},
    {"down", UI_PRESS_DOWN},
    {"moved", UI_PRESS_MOVED},
    {"up", UI_PRESS_UP},
    {"canceled", UI_PRESS_CANCELED},
    {"rolled", UI_PRESS_ROLLED},
    {"notched", UI_PRESS_NOTCHED},
    {"chosen", UI_PRESS_CHOSEN},
    {"raised", UI_PRESS_RAISED},
    {"lowered", UI_PRESS_LOWERED},
    {"raisedFar", UI_PRESS_RAISED_FAR},
    {"loweredFar", UI_PRESS_LOWERED_FAR},
    {"most", UI_PRESS_MOST},
    {"least", UI_PRESS_LEAST},
};
/** @brief What happens to a press on a part. */
static const named TOUCH[] = {{"passes", UI_TOUCH_PASSES}, {"blocks", UI_TOUCH_BLOCKS}, {"takes", UI_TOUCH_TAKES}};
/** @brief What a part is for aids. */
static const named ROLE[] = {{"none", UI_AID_NONE},     {"text", UI_AID_TEXT},     {"button", UI_AID_BUTTON},
                             {"switch", UI_AID_SWITCH}, {"slider", UI_AID_SLIDER}, {"choice", UI_AID_CHOICE},
                             {"field", UI_AID_FIELD},   {"link", UI_AID_LINK},     {"list", UI_AID_LIST}};

/** @brief The part of a caption. */
static const named CAPTION_PART[] = {{"print", CONTROL_CAPTION_PRINT}};
/** @brief The parts of a fader. */
static const named FADER_PART[] = {{"area", CONTROL_FADER_AREA},
                                   {"cap", CONTROL_FADER_CAP},
                                   {"ring", CONTROL_FADER_RING},
                                   {"bulb", CONTROL_FADER_BULB},
                                   {"light", CONTROL_FADER_LIGHT}};
/** @brief The actions of a fader. */
static const named FADER_ACTION[] = {{"moved", CONTROL_FADER_MOVED}};
/** @brief The parts of a key. */
static const named KEY_PART[] = {{"cap", CONTROL_KEY_CAP}, {"ring", CONTROL_KEY_RING}};
/** @brief The actions of a key. */
static const named KEY_ACTION[] = {{"pressed", CONTROL_KEY_PRESSED}};
/** @brief The parts of a lamp. */
static const named LAMP_PART[] = {{"bulb", CONTROL_LAMP_BULB}, {"light", CONTROL_LAMP_LIGHT}};
/** @brief The parts of a plate. */
static const named PLATE_PART[] = {
    {"shadow", CONTROL_PLATE_SHADOW}, {"metal", CONTROL_PLATE_METAL}, {"edge", CONTROL_PLATE_EDGE}};
/** @brief The part of a recess. */
static const named RECESS_PART[] = {{"wall", CONTROL_RECESS_WALL}};
/** @brief The parts of a scroll bar. */
static const named SCROLL_BAR_PART[] = {
    {"area", CONTROL_SCROLL_BAR_AREA}, {"slider", CONTROL_SCROLL_BAR_SLIDER}, {"ring", CONTROL_SCROLL_BAR_RING}};
/** @brief The actions of a scroll bar. */
static const named SCROLL_BAR_ACTION[] = {
    {"dragged", CONTROL_SCROLL_BAR_DRAGGED}, {"settled", CONTROL_SCROLL_BAR_SETTLED}, {"turned", CONTROL_SCROLL_BAR_TURNED}};

/** @brief Writes what a view exchanges with a page. */
static void write_view(void) {
    write_structure("PART", sizeof(ui_part), PART, UI_COUNT(PART), "A `ui_part` with its `ui_aid`.");
    write_structure("COURSE", sizeof(ui_course), COURSE, UI_COUNT(COURSE), "A `ui_course`.");
    write_structure("MOMENT", sizeof(ui_moment), MOMENT, UI_COUNT(MOMENT), "A `ui_moment`.");
    write_structure("PRESS_STEP", sizeof(ui_press), PRESS_STEP, UI_COUNT(PRESS_STEP), "A `ui_press`.");
    write_structure("ACTION", sizeof(ui_action), ACTION, UI_COUNT(ACTION), "A `ui_action`.");
    write_names("PRESS", PRESS, UI_COUNT(PRESS), "Values of `ui_press_step`.");
    write_names("TOUCH", TOUCH, UI_COUNT(TOUCH), "Values of `ui_touch`.");
    write_names("ROLE", ROLE, UI_COUNT(ROLE), "Values of `ui_aid_role`.");
}

/** @brief Writes the states of the controls and what their fields may be. */
static void write_states(void) {
    write_structure("CAPTION_STATE", sizeof(control_caption), CAPTION, UI_COUNT(CAPTION), "A `control_caption`.");
    write_structure("FADER_STATE", sizeof(control_fader), FADER, UI_COUNT(FADER), "A `control_fader`.");
    write_structure("KEY_STATE", sizeof(control_key), KEY, UI_COUNT(KEY), "A `control_key`.");
    write_structure("LAMP_STATE", sizeof(control_lamp), LAMP, UI_COUNT(LAMP), "A `control_lamp`.");
    write_structure("PLATE_STATE", sizeof(control_plate), PLATE, UI_COUNT(PLATE), "A `control_plate`.");
    write_structure("RECESS_STATE", sizeof(control_recess), RECESS, UI_COUNT(RECESS), "A `control_recess`.");
    write_structure("SCROLL_BAR_STATE", sizeof(control_scroll_bar), SCROLL_BAR, UI_COUNT(SCROLL_BAR), "A `control_scroll_bar`.");
    write_names("METAL", METAL, UI_COUNT(METAL), "Values of `control_metal`.");
    write_names("KEY_SHAPE", KEY_SHAPE, UI_COUNT(KEY_SHAPE), "Values of `control_key_shape`.");
    write_names("CAP_COLOR", CAP_COLOR, UI_COUNT(CAP_COLOR), "Values of `control_cap_color`.");
    write_names("LIGHT", LIGHT, UI_COUNT(LIGHT), "Colors of a lamp as 0xRRGGBB.");
    write_names("LAMP_BED", LAMP_BED, UI_COUNT(LAMP_BED), "Values of `control_lamp_bed`.");
    write_names("SIGN", SIGN, UI_COUNT(SIGN), "Values of `control_sign`.");
    write_names("PLATE_LIFT", PLATE_LIFT, UI_COUNT(PLATE_LIFT), "Values of `control_plate_lift`.");
    write_names("RECESS_FORM", RECESS_FORM, UI_COUNT(RECESS_FORM), "Values of `control_recess_form`.");
}

/** @brief Writes the names of the parts and of the actions. */
static void write_parts(void) {
    write_names("CAPTION_PART", CAPTION_PART, UI_COUNT(CAPTION_PART), "The part of a caption.");
    write_names("FADER_PART", FADER_PART, UI_COUNT(FADER_PART), "The parts of a fader.");
    write_names("FADER_ACTION", FADER_ACTION, UI_COUNT(FADER_ACTION), "The actions of a fader.");
    write_names("KEY_PART", KEY_PART, UI_COUNT(KEY_PART), "The parts of a key.");
    write_names("KEY_ACTION", KEY_ACTION, UI_COUNT(KEY_ACTION), "The actions of a key.");
    write_names("LAMP_PART", LAMP_PART, UI_COUNT(LAMP_PART), "The parts of a lamp.");
    write_names("PLATE_PART", PLATE_PART, UI_COUNT(PLATE_PART), "The parts of a plate.");
    write_names("RECESS_PART", RECESS_PART, UI_COUNT(RECESS_PART), "The part of a recess.");
    write_names("SCROLL_BAR_PART", SCROLL_BAR_PART, UI_COUNT(SCROLL_BAR_PART), "The parts of a scroll bar.");
    write_names("SCROLL_BAR_ACTION", SCROLL_BAR_ACTION, UI_COUNT(SCROLL_BAR_ACTION), "The actions of a scroll bar.");
}

/** @brief Writes the sizes of the controls in points. */
static void write_sizes(void) {
    write_number("CAPTION_HEIGHT", (double)CONTROL_CAPTION_HEIGHT, "Height of a caption in points.");
    write_number("CAPTION_BASE", (double)CONTROL_CAPTION_BASE, "From its upper edge to the line its letters stand on.");
    write_number("DISH_SIDE", (double)CONTROL_DISH_SIDE, "Width and height of a key with a dish in points.");
    write_number("DISH_CORNER", (double)CONTROL_DISH_CORNER, "Radius of its corners.");
    write_number("OVAL_WIDTH", (double)CONTROL_OVAL_WIDTH, "Width of a key of the toolbar in points.");
    write_number("OVAL_HEIGHT", (double)CONTROL_OVAL_HEIGHT, "Height of such a key.");
    write_number("OVAL_LAMP_WIDTH", (double)CONTROL_OVAL_LAMP_WIDTH, "Width of the lamp in it.");
    write_number("OVAL_LAMP_HEIGHT", (double)CONTROL_OVAL_LAMP_HEIGHT, "Height of the lamp in it.");
    write_number("KEY_ROOM", (double)CONTROL_KEY_ROOM, "Points around a key for its ring.");
    write_number("LAMP_SIZE", (double)CONTROL_LAMP_SIZE, "Diameter of a round lamp in points.");
    write_number("LAMP_ROOM", (double)CONTROL_LAMP_ROOM, "Points around a lamp for its glow.");
    write_number("FADER_HEIGHT", (double)CONTROL_FADER_HEIGHT, "Height of the area of a fader in points.");
    write_number("FADER_TRACK", (double)CONTROL_FADER_TRACK, "Height of the track in the middle of that area.");
    write_number("FADER_ROOM", (double)CONTROL_FADER_ROOM, "Points around a fader.");
    write_number("SCROLL_BAR_WIDTH", (double)CONTROL_SCROLL_BAR_WIDTH, "Width of a scroll bar in points.");
    write_number("SCROLL_BAR_ROOM", (double)CONTROL_SCROLL_BAR_ROOM, "Points around a scroll bar.");
    write_number("PLATE_ROOM", (double)CONTROL_PLATE_ROOM, "Points around a plate for its shadow.");
    write_number("RECESS_ROOM", (double)CONTROL_RECESS_ROOM, "Points around what lies in a recess for its wall.");
    write_number("RECESS_GAP", (double)CONTROL_RECESS_GAP,
                 "Points between two keys in one slot, and of the dark wall around them.");
}

void write_controls(void) {
    puts(
        "/** @file Values of the controls of PlayableUIKit. Scripts/build-web.sh writes this file from the headers of the kit. */");
    write_view();
    write_states();
    write_parts();
    write_sizes();
}
