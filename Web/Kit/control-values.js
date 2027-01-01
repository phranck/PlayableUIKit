/** @file Values of the controls of PlayableUIKit. Scripts/build-web.sh writes this file from the headers of the kit. */
/** A `ui_part` with its `ui_aid`. */
export const PART = Object.freeze({ size: 52, fields: { name: [0, 'Uint32'], picture: [4, 'Uint32'], x: [8, 'Float32'], y: [12, 'Float32'], width: [16, 'Float32'], height: [20, 'Float32'], course: [24, 'Uint32'], touch: [28, 'Uint32'], role: [32, 'Uint32'], disabled: [36, 'Uint8'], value: [40, 'Float32'], low: [44, 'Float32'], high: [48, 'Float32'] } });
/** A `ui_course`. */
export const COURSE = Object.freeze({ size: 24, fields: { moments: [0, 'Uint32'], count: [4, 'Int32'], start: [8, 'Float64'], repeats: [16, 'Uint8'] } });
/** A `ui_moment`. */
export const MOMENT = Object.freeze({ size: 32, fields: { at: [0, 'Float64'], x: [8, 'Float32'], y: [12, 'Float32'], scaleX: [16, 'Float32'], scaleY: [20, 'Float32'], angle: [24, 'Float32'], opacity: [28, 'Float32'] } });
/** A `ui_press`. */
export const PRESS_STEP = Object.freeze({ size: 32, fields: { step: [0, 'Uint32'], x: [4, 'Float32'], y: [8, 'Float32'], part: [12, 'Uint32'], time: [16, 'Float64'], turn: [24, 'Float32'] } });
/** A `ui_action`. */
export const ACTION = Object.freeze({ size: 8, fields: { name: [0, 'Uint32'], value: [4, 'Float32'] } });
/** Values of `ui_press_step`. */
export const PRESS = Object.freeze({ over: 0, away: 1, down: 2, moved: 3, up: 4, canceled: 5, rolled: 6, notched: 7, chosen: 8, raised: 9, lowered: 10, raisedFar: 11, loweredFar: 12, most: 13, least: 14 });
/** Values of `ui_touch`. */
export const TOUCH = Object.freeze({ passes: 0, blocks: 1, takes: 2 });
/** Values of `ui_aid_role`. */
export const ROLE = Object.freeze({ none: 0, text: 1, button: 2, switch: 3, slider: 4, choice: 5, field: 6, link: 7, list: 8 });
/** A `control_caption`. */
export const CAPTION_STATE = Object.freeze({ size: 16, fields: { metal: [0, 'Uint32'], sign: [4, 'Uint32'], font: [8, 'Uint32'], text: [12, 'Uint32'] } });
/** A `control_fader`. */
export const FADER_STATE = Object.freeze({ size: 20, fields: { metal: [0, 'Uint32'], width: [4, 'Float32'], level: [8, 'Float32'], byHand: [12, 'Uint8'], snaps: [13, 'Uint8'], still: [14, 'Uint8'], locked: [15, 'Uint8'], focused: [16, 'Uint8'] } });
/** A `control_key`. */
export const KEY_STATE = Object.freeze({ size: 60, fields: { metal: [0, 'Uint32'], shape: [4, 'Uint32'], color: [8, 'Uint32'], width: [16, 'Float32'], height: [20, 'Float32'], down: [53, 'Uint8'], atOnce: [54, 'Uint8'], locked: [55, 'Uint8'], focused: [56, 'Uint8'] } });
/** A `control_lamp`. */
export const LAMP_STATE = Object.freeze({ size: 28, fields: { metal: [0, 'Uint32'], width: [4, 'Float32'], height: [8, 'Float32'], color: [12, 'Uint32'], strength: [16, 'Float32'], bed: [20, 'Uint32'], blinks: [24, 'Uint8'], calm: [25, 'Uint8'], still: [26, 'Uint8'] } });
/** A `control_plate`. */
export const PLATE_STATE = Object.freeze({ size: 24, fields: { metal: [0, 'Uint32'], lift: [4, 'Uint32'], width: [8, 'Float32'], height: [12, 'Float32'], corner: [16, 'Float32'], edged: [20, 'Uint8'] } });
/** A `control_recess`. */
export const RECESS_STATE = Object.freeze({ size: 24, fields: { metal: [0, 'Uint32'], form: [4, 'Uint32'], width: [8, 'Float32'], height: [12, 'Float32'], corner: [16, 'Float32'] } });
/** A `control_scroll_bar`. */
export const SCROLL_BAR_STATE = Object.freeze({ size: 40, fields: { metal: [0, 'Uint32'], height: [4, 'Float32'], rows: [8, 'Int32'], seen: [12, 'Int32'], position: [16, 'Float32'], seconds: [24, 'Float64'], locked: [32, 'Uint8'], focused: [33, 'Uint8'] } });
/** Values of `control_metal`. */
export const METAL = Object.freeze({ light: 0, medium: 1, dark: 2 });
/** Values of `control_key_shape`. */
export const KEY_SHAPE = Object.freeze({ dish: 0, oval: 1, round: 2, square: 3 });
/** Values of `control_cap_color`. */
export const CAP_COLOR = Object.freeze({ gray: 0, yellow: 1, red: 2, green: 3, amberDisplay: 4, blueDisplay: 5, whiteDisplay: 6, alarm: 7 });
/** Colors of a lamp as 0xRRGGBB. */
export const LIGHT = Object.freeze({ white: 15856895, green: 8844642, yellow: 16705282, amber: 16756481, red: 16728633, blue: 3838463 });
/** Values of `control_lamp_bed`. */
export const LAMP_BED = Object.freeze({ plate: 0, oval: 1, cap: 2, tile: 3 });
/** Values of `control_sign`. */
export const SIGN = Object.freeze({ none: 0, minus: 1, plus: 2 });
/** Values of `control_plate_lift`. */
export const PLATE_LIFT = Object.freeze({ flat: 0, near: 1, high: 2 });
/** Values of `control_recess_form`. */
export const RECESS_FORM = Object.freeze({ slot: 0, display: 1 });
/** The part of a caption. */
export const CAPTION_PART = Object.freeze({ print: 1 });
/** The parts of a fader. */
export const FADER_PART = Object.freeze({ area: 1, cap: 2, ring: 3, bulb: 4, light: 9 });
/** The actions of a fader. */
export const FADER_ACTION = Object.freeze({ moved: 1 });
/** The parts of a key. */
export const KEY_PART = Object.freeze({ cap: 1, ring: 2 });
/** The actions of a key. */
export const KEY_ACTION = Object.freeze({ pressed: 1 });
/** The parts of a lamp. */
export const LAMP_PART = Object.freeze({ bulb: 1, light: 2 });
/** The parts of a plate. */
export const PLATE_PART = Object.freeze({ shadow: 1, metal: 2, edge: 3 });
/** The part of a recess. */
export const RECESS_PART = Object.freeze({ wall: 1 });
/** The parts of a scroll bar. */
export const SCROLL_BAR_PART = Object.freeze({ area: 1, slider: 2, ring: 3 });
/** The actions of a scroll bar. */
export const SCROLL_BAR_ACTION = Object.freeze({ dragged: 1, settled: 2, turned: 3 });
/** Height of a caption in points. */
export const CAPTION_HEIGHT = 15;
/** From its upper edge to the line its letters stand on. */
export const CAPTION_BASE = 11;
/** Width and height of a key with a dish in points. */
export const DISH_SIDE = 41;
/** Radius of its corners. */
export const DISH_CORNER = 4.756;
/** Width of a key of the toolbar in points. */
export const OVAL_WIDTH = 72;
/** Height of such a key. */
export const OVAL_HEIGHT = 32;
/** Width of the lamp in it. */
export const OVAL_LAMP_WIDTH = 32;
/** Height of the lamp in it. */
export const OVAL_LAMP_HEIGHT = 6;
/** Points around a key for its ring. */
export const KEY_ROOM = 6;
/** Diameter of a round lamp in points. */
export const LAMP_SIZE = 8;
/** Points around a lamp for its glow. */
export const LAMP_ROOM = 12;
/** Height of the area of a fader in points. */
export const FADER_HEIGHT = 24;
/** Height of the track in the middle of that area. */
export const FADER_TRACK = 8;
/** Points around a fader. */
export const FADER_ROOM = 12;
/** Width of a scroll bar in points. */
export const SCROLL_BAR_WIDTH = 17;
/** Points around a scroll bar. */
export const SCROLL_BAR_ROOM = 10;
/** Points around a plate for its shadow. */
export const PLATE_ROOM = 56;
/** Points around what lies in a recess for its wall. */
export const RECESS_ROOM = 3;
/** Points between two keys in one slot, and of the dark wall around them. */
export const RECESS_GAP = 2;
