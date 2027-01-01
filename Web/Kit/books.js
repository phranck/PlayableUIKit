/** @file The books of the app. The kit computes their pixels, places and motion; the page only shows them. */
import { KitModule } from './module.js';
import {
  ASSETS, BUTTON, BUTTON_NUMBERS, FRAME, FRAME_NUMBERS, FRAMES, ID_BYTES, LAYOUT, LAYOUT_NUMBERS, PART, PART_NUMBERS,
} from './values.js';

/** The rectangle that begins at a place in a list of numbers. */
const rect = (numbers, at = 0) => {
  const [x, y, width, height] = numbers.slice(at);
  return { x, y, width, height };
};

/**
 * A piece of the title in the look it has on the cover.
 * @typedef {object} TitlePart
 * @property {string} text its letters, with the spaces that belong to it
 * @property {number} font number of its font, 0 when the binding decides
 * @property {number} color as 0xRRGGBB
 */

/**
 * What a book needs to be painted.
 * @typedef {object} Book
 * @property {string} id permanent identifier
 * @property {string} title
 * @property {string} [text] description
 * @property {string} [note] small addition behind the title on the spine
 * @property {number} ground color of the book as 0xRRGGBB
 * @property {number} ink color of the lettering as 0xRRGGBB
 * @property {number} [binding] number of the binding, 0 when the identifier decides
 * @property {number} [titleFont] number of the font of the whole title on the spine, 0 when the binding decides
 * @property {TitlePart[]} [titleParts] the title on the spine in pieces, which replace `title` and `titleFont` there. Together they spell the title
 * @property {number} [wear] horizontal offset of the worn edges
 * @property {boolean} [english] the spine always reads from top to bottom
 * @property {boolean} [live] larger lettering
 */

/** Paints books. It works with one book at a time and always finishes a call before it returns. */
export class BookRenderer {
  #kit;

  /**
   * Use `create`.
   * @param {KitModule} kit
   */
  constructor(kit) {
    this.#kit = kit;
  }

  /**
   * Starts a compiled module. It paints once all `ASSETS` are loaded.
   * @param {WebAssembly.Module} module
   * @param {object} [options] as in `KitModule.start`
   * @returns {Promise<BookRenderer>}
   */
  static async create(module, options) {
    return new BookRenderer(await KitModule.start(module, options));
  }

  /**
   * Loads one file.
   * @param {number} asset its place in `ASSETS`
   * @param {Uint8Array} bytes
   * @throws {Error} when the kit cannot read it
   */
  load(asset, bytes) {
    const loaded = this.#kit.within(hold => this.#kit.exports.book_load(asset, hold(bytes), bytes.length));
    if (!loaded) throw new Error(`The file ${ASSETS[asset]} cannot be read.`);
  }

  /**
   * Sets the cover for the books that follow.
   * @param {?{width: number, height: number, pixels: Uint8Array}} cover premultiplied BGRA, or `null` for a book without one
   */
  useCover(cover) {
    this.#kit.within(hold => cover
      ? this.#kit.exports.book_use_cover(hold(cover.pixels), cover.width, cover.height)
      : this.#kit.exports.book_use_cover(0, 0, 0));
  }

  /** Permanent ID that follows from the address of a feed, or `null` for an address without content. */
  permanentId(address) {
    return this.#kit.within(hold => {
      const id = hold(new Uint8Array(ID_BYTES));
      if (!this.#kit.exports.book_permanent_id(hold(this.#kit.string(address)), id)) return null;
      return this.#kit.text(id, ID_BYTES - 1);
    });
  }

  /** Width of a spine in points. It follows from the identifier alone. */
  widthOf(id) {
    return this.#kit.within(hold => this.#kit.exports.book_width(hold(this.#kit.string(id))));
  }

  /** Place in `ASSETS` of the font with a number, or their count when no title font has it. */
  titleFont(number) {
    return this.#kit.exports.book_title_font(number);
  }

  /** True for a book that is light whatever color its cover has. */
  prefersLight(id) {
    return Boolean(this.#kit.within(hold => this.#kit.exports.book_prefers_light(hold(this.#kit.string(id)))));
  }

  /** How the front of a book carries its cover, a `book_front`. */
  frontOf(book) {
    return this.#describing(book, () => this.#kit.exports.page_front());
  }

  /**
   * Paints a spine.
   * @param {Book} book
   * @param {{width: number, height: number, scale: number}} size in points and pixels per point
   * @returns {import('./module.js').Picture}
   */
  paintSpine(book, { width, height, scale }) {
    return this.#describing(book, () =>
      this.#kit.picture({ width, height, scale }, pixels => this.#kit.exports.page_paint_spine(width, height, scale, pixels)));
  }

  /**
   * Paints a front with its description and tells where its buttons belong.
   * @param {Book} book
   * @param {{width: number, height: number, scale: number}} size in points and pixels per point
   * @param {string[][]} [labels] for each button what stands on it before and after pressing
   */
  paintFront(book, { width, height, scale }, labels = []) {
    return this.#describing(book, hold => {
      const names = labels.length ? hold(new Uint8Array(Uint32Array.from(labels.flat(), label => hold(this.#kit.string(label))).buffer)) : 0;
      // The front keeps as much room free as its buttons need, so they come first.
      const buttons = this.#buttons({ width, height }, names, labels.length);
      const picture = this.#kit.picture({ width, height, scale }, pixels => this.#kit.exports.page_paint_front(width, height, scale, pixels));
      const layout = this.#layout();
      const text = layout.text.height > 0
        ? this.#kit.picture({ width: layout.text.width, height: layout.textHeight, scale }, pixels => this.#kit.exports.page_paint_text(scale, pixels))
        : null;
      const color = (filled, state) => this.#kit.exports.page_button_color(filled, state);
      const colors = filled => ({ idle: color(filled, BUTTON.idle), over: color(filled, BUTTON.over), down: color(filled, BUTTON.down) });
      return {
        picture, text, layout, buttons,
        colors: { ground: book.ground, ink: book.ink, filled: colors(true), plain: colors(false) },
      };
    });
  }

  /**
   * Computes how a book moves from the shelf to its place in front of it.
   * @param {{x: number, y: number, width: number, height: number}} from the spine
   * @param {{x: number, y: number, width: number, height: number}} to the front
   * @param {number} [hover] vertical scale of the spine at the start
   * @returns {object[]} evenly spaced frames, none when a size is impossible
   */
  motion(from, to, hover = 1) {
    const at = this.#kit.within(hold => {
      const place = ({ x, y, width, height }) => hold(new Uint8Array(Float32Array.of(x, y, width, height).buffer));
      return this.#kit.exports.page_motion(place(from), place(to), hover);
    });
    if (!at) return [];
    const numbers = this.#kit.numbers(at, FRAMES * FRAME_NUMBERS), fields = Object.entries(FRAME);
    return Array.from({ length: FRAMES }, (_, index) => Object.fromEntries(fields.map(([name, place]) => [name, numbers[index * FRAME_NUMBERS + place]])));
  }

  /** Runs calls about one book. Its strings stay in memory for exactly that long. */
  #describing({ id, title, text = '', note, ground, ink, binding = 0, titleFont = 0, titleParts = [], wear = 0, english = false, live = false }, call) {
    return this.#kit.within(hold => {
      const string = value => hold(this.#kit.string(value));
      const pieces = new Uint32Array(titleParts.length * PART_NUMBERS);
      titleParts.forEach((part, index) => {
        const at = index * PART_NUMBERS;
        pieces[at + PART.text] = string(part.text);
        pieces[at + PART.font] = part.font;
        pieces[at + PART.color] = part.color;
      });
      const parts = titleParts.length ? hold(new Uint8Array(pieces.buffer)) : 0;
      this.#kit.exports.page_describe(string(id), string(title), string(text), note ? string(note) : 0, ground, ink, binding, titleFont, parts, titleParts.length, wear, english, live);
      return call(hold);
    });
  }

  /** The places on the front painted last. */
  #layout() {
    const numbers = this.#kit.numbers(this.#kit.exports.page_layout(), LAYOUT_NUMBERS);
    return {
      text: rect(numbers, LAYOUT.text), textHeight: numbers[LAYOUT.textHeight], actions: rect(numbers, LAYOUT.actions),
      centered: numbers[LAYOUT.centered] > 0, close: rect(numbers, LAYOUT.close), sheet: rect(numbers, LAYOUT.sheet),
    };
  }

  /** The places of the buttons on the front that is painted next, from the address of their labels and their number. */
  #buttons({ width, height }, names, count) {
    const at = this.#kit.exports.page_place_buttons(width, height, names, count);
    const numbers = at ? this.#kit.numbers(at, count * BUTTON_NUMBERS) : [];
    return Array.from({ length: numbers.length / BUTTON_NUMBERS }, (_, index) => rect(numbers, index * BUTTON_NUMBERS));
  }
}
