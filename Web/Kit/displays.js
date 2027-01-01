/** @file The displays of the app. The kit knows every dot and its light, and the page only puts them on a canvas. */
import { KitModule } from './module.js';
import { ALIGNMENT, FACE, MOST_BANDS, RUN, RUN_NUMBERS } from './values.js';

/** Bytes an ellipsis and the closing zero need. */
const CUT_ROOM = new TextEncoder().encode('…\0').length;

/**
 * How the picture of a line moves, a `display_run`.
 * @typedef {{start: number, steps: number, forward: number}} Run
 */

/** Makes displays. It draws at once, and a page needs one of it. */
export class DisplayKit {
  /** The running module. Only the classes of this file use it. */
  kit;
  #letters;

  /**
   * Starts a compiled module.
   * @param {WebAssembly.Module} module
   * @param {import('./letters.js').BrowserLetters} letters draws the letters the kit has no pattern for
   * @returns {Promise<DisplayKit>}
   */
  static async create(module, letters) {
    const displays = new DisplayKit();
    displays.#letters = letters;
    displays.kit = await KitModule.start(module, {
      calls: {
        draw_letters: (...values) => displays.#draw(...values),
        fit_letters: (...values) => displays.#fit(...values),
      },
    });
    return displays;
  }

  /**
   * Makes a dark display.
   * @param {number} columns width in dots
   * @param {number} rows height in dots
   * @param {number} phosphor one of `PHOSPHOR`
   * @returns {Display}
   */
  open(columns, rows, phosphor) {
    return new Display(this, this.kit.exports.display_open(columns, rows, phosphor));
  }

  /**
   * Makes the picture of a line. A text that is too long runs through it.
   * @param {string} text
   * @param {{length: number, alignment?: number, still?: boolean, down?: boolean}} line as in `display_line`
   * @param {{face?: number, tone: number, phosphor: number}} look
   * @returns {{picture: Display, run: Run}}
   */
  openLine(text, { length, alignment = ALIGNMENT.left, still = false, down = false }, { face = FACE.small, tone, phosphor }) {
    const { exports } = this.kit;
    const picture = new Display(this, this.kit.within(hold => exports.page_open_line(hold(this.string(text)), length, alignment, still, down, face, tone, phosphor)));
    const numbers = this.kit.integers(exports.page_run(), RUN_NUMBERS);
    return { picture, run: { start: numbers[RUN.start], steps: numbers[RUN.steps], forward: numbers[RUN.forward] } };
  }

  /**
   * Where a picture of a line is, in dots from the beginning of the line.
   * @param {Run} run
   * @param {number} seconds the time since it began
   */
  placeOf({ start, steps, forward }, seconds) {
    return this.kit.exports.page_run_place(start, steps, forward, seconds);
  }

  /**
   * Opens levels for an analyzer. Check the count before WebAssembly converts it to a 32-bit integer.
   * @param {number} count whole number of bands from `1` through `MOST_BANDS`
   * @param {{remember?: boolean}} [options] `remember` is true for the oscilloscope and the waterfall, which also show what was heard a moment ago. Such levels take longer to come to rest. Without it, `false`
   * @returns {Levels} the levels to release with `close`
   * @throws {RangeError} if the band count is invalid or the kit runs out of memory
   */
  openLevels(count, { remember = false } = {}) {
    if (!Number.isInteger(count) || count < 1 || count > MOST_BANDS) {
      throw new RangeError(`The band count must be an integer from 1 to ${MOST_BANDS}.`);
    }
    return new Levels(this, this.kit.exports.page_open_levels(count), count, remember);
  }

  /** The color of a tone as 0xRRGGBB. The parameters are one of `PHOSPHOR` and one of `TONE`. */
  colorOf(phosphor, tone) {
    return this.kit.exports.display_color(phosphor, tone);
  }

  /** Width of a text in dots. */
  columnsOf(text, face = FACE.small) {
    return this.kit.within(hold => this.kit.exports.page_text_columns(hold(this.string(text)), face, 1));
  }

  /** Shortens a text with an ellipsis until it fits into so many dots. */
  cut(text, columns, face = FACE.small) {
    return this.kit.within(hold => {
      const bytes = this.string(text), room = bytes.length + CUT_ROOM, at = hold(new Uint8Array(room));
      return this.kit.text(at, this.kit.exports.page_text_cut(hold(bytes), columns, face, at, room));
    });
  }

  /**
   * Paints the lines between the dots.
   * @param {number} columns
   * @param {number} rows
   * @param {number} scale pixels per point
   * @returns {import('./module.js').Picture}
   */
  paintLattice(columns, rows, scale) {
    const { exports } = this.kit, width = exports.display_field_length(columns), height = exports.display_field_length(rows);
    return this.kit.picture({ width, height, scale }, pixels => exports.display_paint_lattice(columns, rows, scale, pixels));
  }

  /** Paints the dark frame of a display with its glass, in points and pixels per point. */
  paintFrame({ width, height, corner, scale }) {
    return this.kit.picture({ width, height, scale }, pixels => this.kit.exports.display_paint_frame(width, height, corner, scale, pixels));
  }

  /** Paints the shade on a display. The parameters are those of `paintFrame`. */
  paintShade({ width, height, corner, scale }) {
    return this.kit.picture({ width, height, scale }, pixels => this.kit.exports.display_paint_shade(width, height, corner, scale, pixels));
  }

  /** The bytes of a text as the kit expects it, where a letter and its mark are one character. */
  string(text) {
    return this.kit.string(text.normalize('NFC'));
  }

  #draw(text, length, name, size, rows, baseline, columns, coverage) {
    const line = { ...this.#line(text, length, size, rows), name: Boolean(name), baseline };
    return this.#letters.draw(line, columns, coverage ? this.kit.bytes(coverage, rows * columns) : null);
  }

  #fit(text, length, size, rows, columns) {
    return this.kit.string(this.#letters.fit(this.#line(text, length, size, rows), columns)).length - 1;
  }

  #line(at, length, size, rows) {
    const text = this.kit.text(at, length);
    const fromRight = Boolean(this.kit.within(hold => this.kit.exports.display_text_from_the_right(hold(this.kit.string(text)))));
    return { text, fromRight, size, rows };
  }
}

/** A field of dots. It lies in the memory of the kit until `close`. */
export class Display {
  #kit;
  #displays;
  #at;

  /**
   * Use `DisplayKit.open`.
   * @param {DisplayKit} displays
   * @param {number} at its address
   */
  constructor(displays, at) {
    if (!at) throw new RangeError('The kit refused a display.');
    this.#kit = displays.kit;
    this.#displays = displays;
    this.#at = at;
    this.columns = this.#kit.exports.display_columns(at);
    this.rows = this.#kit.exports.display_rows(at);
  }

  /** Releases it. */
  close() {
    this.#kit.exports.display_close(this.#at);
    this.#at = 0;
  }

  /** Takes the light from all dots. */
  clear() {
    this.#kit.exports.display_clear(this.#at);
  }

  /** Lights a rectangle. `strength` from 0 to 1 lets the unlit dots shine through. */
  light(column, row, columns, rows, tone, strength = 1) {
    this.#kit.exports.page_light(this.#at, column, row, columns, rows, tone, strength);
  }

  /** Writes a text from a column on into the line whose upper row is `row`. */
  write(text, column, row, tone, face = FACE.small) {
    this.#kit.within(hold => this.#kit.exports.page_write(this.#at, hold(this.#displays.string(text)), column, row, face, tone, 1));
  }

  /**
   * Shows a part of another display.
   * @param {Display} other
   * @param {[number, number, number, number]} area column, row, columns and rows of the place
   * @param {number} [across] where the first column of the other one lies, counted from the place
   * @param {number} [down] the same for its first row
   */
  show(other, [column, row, columns, rows], across = 0, down = 0) {
    this.#kit.exports.page_show(this.#at, column, row, columns, rows, other.#at, across, down);
  }

  /** Draws bars from a floor. `rows` is the height of a full one. */
  drawBars(levels, column, row, rows, count) {
    this.#kit.exports.page_draw_bars(this.#at, column, row, rows, levels.at, count);
  }

  /**
   * Draws an analyzer over the whole display.
   * @param {Levels} levels the sound
   * @param {number} style one of `STYLE`
   * @param {number} [inset] dots that stay free at every edge. The waterfall does not read it. 0 by default
   */
  drawAnalyzer(levels, style, inset = 0) {
    this.#kit.exports.page_draw_analyzer(this.#at, inset, levels.at, style, levels.history);
  }

  /**
   * The dots as a picture of one pixel for each. A dot without light is clear.
   * @returns {import('./module.js').Picture}
   */
  picture() {
    return this.#kit.pixels(this.columns, this.rows, pixels => this.#kit.exports.page_copy_dots(this.#at, pixels));
  }
}

/** How loud each band of a sound is, with the marks above the bars. It lies in the memory of the kit until `close`. */
export class Levels {
  /** Its address. `Display` reads it. */
  at;
  /** Address of the waves and spectra for `Display.drawAnalyzer`, or `0` for bars alone. */
  history = 0;
  #kit;
  #count;

  /**
   * Owns the levels from `DisplayKit.openLevels` and their optional history until `close`.
   * @param {DisplayKit} displays
   * @param {number} at its address
   * @param {number} count number of bands from `1` through `MOST_BANDS`
   * @param {boolean} [remember=false] keep waves and spectra for the oscilloscope and waterfall
   * @throws {RangeError} if either allocation fails
   */
  constructor(displays, at, count, remember = false) {
    this.#kit = displays.kit;
    this.at = at;
    this.#count = count;
    if (at && remember) this.history = this.#kit.exports.page_open_history();
    if (!at || (remember && !this.history)) {
      this.close();
      throw new RangeError('The kit has no memory left.');
    }
  }

  /** Releases the levels and any waves and spectra they keep. */
  close() {
    if (this.history) this.#kit.exports.free(this.history);
    this.history = 0;
    this.#kit.exports.free(this.at);
    this.at = 0;
  }

  /** The height of each bar, 0 to 1. */
  get bands() {
    return this.#kit.numbers(this.#kit.exports.page_bands(this.at), this.#count);
  }

  /** Takes up how loud each band is, 0 to 1, from low to high. */
  take(reading) {
    this.#kit.within(hold => this.#kit.exports.display_levels_take(this.at, hold(this.#bytesOf(reading)), reading.length));
  }

  /**
   * Keeps samples for the next `advance`. Levels without a history ignore them.
   * @param {ArrayLike<number>} samples values from `-1` to `1`, the latest last. At most `HEARD_SAMPLES` are read.
   */
  hear(samples) {
    if (!this.history) return;
    this.#kit.within(hold => this.#kit.exports.display_history_hear(this.history, hold(this.#bytesOf(samples)), samples.length));
  }

  /**
   * Moves on to a time in seconds. Without sound everything falls.
   * @param {number} seconds time on a clock that never goes back
   * @param {boolean} sounding whether to use the waiting readings and samples
   * @returns {boolean} whether something is left to show
   */
  advance(seconds, sounding) {
    if (this.history) return Boolean(this.#kit.exports.display_levels_advance_with_history(this.at, this.history, seconds, sounding));
    return Boolean(this.#kit.exports.display_levels_advance(this.at, seconds, sounding));
  }

  /** Numbers in single precision, as the kit reads them. */
  #bytesOf(numbers) {
    return new Uint8Array(Float32Array.from(numbers).buffer);
  }
}
