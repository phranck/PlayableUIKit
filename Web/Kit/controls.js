/** @file The controls of the app: keys, lamps, faders and the metal they lie in. The kit knows how they look and what a press does. */
import {
  ACTION, CAPTION_STATE, FADER_ACTION, FADER_STATE, KEY_STATE, LAMP_STATE, METAL, PLATE_STATE, RECESS_STATE, SCROLL_BAR_STATE,
} from './control-values.js';
import { openFont, packed, packedPress, View } from './view.js';

/**
 * The state of a control, with the fields of its structure in C. A field that is left out has its default there.
 * @typedef {Record<string, number | boolean | string>} State
 */

/**
 * The level somebody moved a fader to is its state at once. Until the page answers, it would otherwise drive back to the old one.
 * @param {{name: number, value: number}} action
 * @returns {State} the fields the action changes
 */
const takenByFader = ({ name, value }) => (name === FADER_ACTION.moved ? { level: value, byHand: true } : {});

/** The kinds of controls: the function that names each one, its state and, where an action changes that by itself, how. */
const KINDS = Object.freeze({
  caption: { kind: 'control_caption_kind', state: CAPTION_STATE },
  fader: { kind: 'control_fader_kind', state: FADER_STATE, taken: takenByFader },
  key: { kind: 'control_key_kind', state: KEY_STATE },
  lamp: { kind: 'control_lamp_kind', state: LAMP_STATE },
  plate: { kind: 'control_plate_kind', state: PLATE_STATE },
  recess: { kind: 'control_recess_kind', state: RECESS_STATE },
  scrollBar: { kind: 'control_scroll_bar_kind', state: SCROLL_BAR_STATE },
});

/** Keeps pictures until the page has finished what it does at the moment. A player shows many equal lamps and keys, and each of them is painted once. */
class SharedPictures {
  #pictures = new Map();

  /**
   * The picture of this name, painted unless that has just happened.
   * @param {string} name says everything the picture depends on
   * @param {() => import('./module.js').Picture} paint
   * @returns {import('./module.js').Picture}
   */
  get(name, paint) {
    const known = this.#pictures.get(name);
    if (known) return known;
    if (!this.#pictures.size) setTimeout(() => this.#pictures.clear());
    const picture = paint();
    this.#pictures.set(name, picture);
    return picture;
  }
}

/** Makes controls out of a running module. */
export class ControlKit {
  /** The running module. Only the classes of this file use it. */
  kit;
  #shared = new SharedPictures();

  /**
   * Takes the module that `DisplayKit.kit` or `KitModule.start` started.
   * @param {import('./module.js').KitModule} kit
   */
  constructor(kit) {
    this.kit = kit;
  }

  /**
   * Opens a font for captions. It stays open as long as the page.
   * @param {Uint8Array} file a TrueType file
   * @returns {number} the value of `font` in the state of a caption
   * @throws {RangeError} when the kit cannot read it
   */
  openFont(file) {
    return openFont(this.kit, file);
  }

  /**
   * Makes a control and shows its first state.
   * @param {keyof typeof KINDS} kind
   * @param {State} state
   * @param {number} time seconds on a clock of the page that never goes back
   * @returns {Control}
   */
  open(kind, state, time) {
    return new Control(this.kit, KINDS[kind], state, time, this.#shared);
  }

  /** The color of the plate as 0xRRGGBB. `metal` is one of `METAL`. */
  plateColor(metal = METAL.light) {
    return this.kit.exports.control_plate_color(metal);
  }

  /** The color of what is printed on the plate as 0xRRGGBB. `metal` is one of `METAL`. */
  printColor(metal = METAL.light) {
    return this.kit.exports.control_print_color(metal);
  }
}

/** One control. It lies in the memory of the kit until `close`. */
export class Control extends View {
  #structure;
  #state = {};
  /** What an action changes in the state by itself. */
  #taken;
  #shared;
  /** What its pictures depend on as long as nothing has happened to it, `null` afterwards. */
  #beginning = null;

  /**
   * Use `ControlKit.open`.
   * @param {import('./module.js').KitModule} kit
   * @param {{kind: string, state: import('./view.js').Structure, taken?: (action: {name: number, value: number}) => State}} kind
   * @param {State} state
   * @param {number} time
   * @param {SharedPictures} shared where it finds what an equal control has just painted
   */
  constructor(kit, { kind, state: structure, taken = () => ({}) }, state, time, shared) {
    super(kit, kit.exports.ui_view_open(kit.exports[kind](), 0));
    this.#taken = taken;
    this.#structure = structure;
    this.#shared = shared;
    if (!this.at) throw new RangeError('The kit has no memory left.');
    try {
      this.show(state, time);
    } catch (error) {
      this.close();
      throw error;
    }
    this.#beginning = `${kind} ${JSON.stringify(state)}`;
  }

  /** Releases it. */
  close() {
    this.kit.exports.ui_view_close(this.at);
    this.at = 0;
    this.parts = [];
  }

  /**
   * Changes the state. A state the kit refuses leaves everything as it was.
   * @param {State} changes the fields that are different now
   * @param {number} time as in `ControlKit.open`
   * @throws {RangeError} when the kit cannot show it
   */
  show(changes, time) {
    const state = { ...this.#state, ...changes };
    this.#arrange(state, time);
    this.#state = state;
  }

  /**
   * Reports what somebody does and shows what it changes.
   * @param {number} step one of `PRESS`
   * @param {{x?: number, y?: number, part?: number}} where a place on the surface, or the part a key or an aid means
   * @param {number} time as in `ControlKit.open`
   * @returns {{name: number, value: number} | null} what the page has to do, or `null` for nothing
   */
  press(step, where, time) {
    const at = this.kit.within(hold => this.kit.exports.page_press(this.at, hold(packedPress(step, where, time))));
    const action = this.read(ACTION, at);
    this.show(this.#taken(action), time);
    return action.name ? action : null;
  }

  /**
   * Paints a part.
   * @param {number} name
   * @param {number} scale pixels per point
   * @returns {import('./module.js').Picture} belongs to equal controls as well, so nobody changes it
   */
  paint(name, scale) {
    const paint = () => super.paint(name, scale);
    return this.#beginning ? this.#shared.get(`${this.#beginning} ${name} ${scale}`, paint) : paint();
  }

  /** Arranges the control and reads its parts. A press that this takes away changes it once more. */
  #arrange(state, time) {
    const { exports } = this.kit;
    this.#beginning = null;
    this.kit.within(hold => {
      const values = 'text' in state ? { ...state, text: hold(this.kit.string(state.text)) } : state;
      const at = hold(packed(this.#structure, values));
      if (!exports.ui_view_update(this.at, at, time)) throw new RangeError('The kit cannot show this state.');
      if (exports.ui_view_next(this.at) <= time) exports.ui_view_update(this.at, at, time);
    });
    this.refresh();
  }
}
