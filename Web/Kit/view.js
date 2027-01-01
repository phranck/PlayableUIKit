/** @file What a page learns about any view of the kit: its parts, how they move, and their pictures. */
import { COURSE, MOMENT, PART, PRESS_STEP } from './control-values.js';

/**
 * Where the fields of a structure lie and how `DataView` calls their types.
 * @typedef {{size: number, fields: Record<string, [offset: number, type: string]>}} Structure
 */

/**
 * One moment of a course, a `ui_moment`.
 * @typedef {{at: number, x: number, y: number, scaleX: number, scaleY: number, angle: number, opacity: number}} Moment
 */

/**
 * How a part moves, a `ui_course`.
 * @typedef {{moments: Moment[], start: number, repeats: boolean}} Course
 */

/**
 * One piece of a view, a `ui_part`. The fields of its `ui_aid` stand beside the others.
 * @typedef {{name: number, picture: number, x: number, y: number, width: number, height: number, course: Course | null, touch: number, role: number, disabled: boolean, value: number, low: number, high: number, density: number}} Part
 */

/** Each call copies this zero into the module for the number of parts. */
const EMPTY_COUNT = new Uint8Array(Int32Array.BYTES_PER_ELEMENT);

/** Wasm numbers are little-endian on every machine. */
const LITTLE_ENDIAN = true;

/**
 * Lays values out as a structure. What is left out is 0.
 * @param {Structure} structure
 * @param {Record<string, number | boolean>} values
 * @returns {Uint8Array}
 * @throws {TypeError} for a field the structure does not have
 */
export const packed = ({ size, fields }, values) => {
  const bytes = new Uint8Array(size), view = new DataView(bytes.buffer);
  for (const [name, value] of Object.entries(values)) {
    if (!Object.hasOwn(fields, name)) throw new TypeError(`The kit knows no field named ${name}.`);
    const [offset, type] = fields[name];
    view[`set${type}`](offset, Number(value), LITTLE_ENDIAN);
  }
  return bytes;
};

/**
 * Lays out what somebody does.
 * @param {number} step one of `PRESS`
 * @param {{x?: number, y?: number, part?: number}} where a place on the surface, or the part a key or an aid means
 * @param {number} time seconds on the clock of the view
 * @returns {Uint8Array} a `ui_press`
 */
export const packedPress = (step, where, time) => packed(PRESS_STEP, { step, ...where, time });

/**
 * Opens a font for the words a view prints. It stays open as long as the page.
 * @param {import('./module.js').KitModule} kit
 * @param {Uint8Array} file a TrueType file
 * @returns {number} its address
 * @throws {RangeError} when the kit cannot read it
 */
export const openFont = (kit, file) => {
  const font = kit.within(hold => kit.exports.ui_font_open(hold(file), file.length));
  if (!font) throw new RangeError('The kit cannot read this font.');
  return font;
};

/** A view in the memory of the kit. Whoever opened it there also releases it. */
export class View {
  /** @type {Part[]} What is to be seen, the first one at the back. */
  parts = [];
  /** The running module. */
  kit;
  /** Its address, 0 when there is none. */
  at;

  /**
   * Takes a view that is open.
   * @param {import('./module.js').KitModule} kit
   * @param {number} at its address
   */
  constructor(kit, at) {
    this.kit = kit;
    this.at = at;
  }

  /** Replaces the parts with a new snapshot. Its courses stay valid after the module reuses their memory. */
  refresh() {
    this.parts = this.kit.within(hold => {
      const count = hold(EMPTY_COUNT), first = this.kit.exports.ui_view_parts(this.at, count);
      const parts = this.#readAll(PART, first, this.kit.integers(count, 1)[0]);
      const density = this.kit.exports.ui_view_density;
      for (const part of parts) {
        part.course = this.#readCourse(part.course);
        part.density = part.picture && density ? density(this.at, part.name) : 0;
      }
      return parts;
    });
  }

  /** Name of the part that would take a press at a place, or 0. */
  partAt({ x, y }, time) {
    return this.kit.exports.ui_view_part_at(this.at, x, y, time);
  }

  /**
   * Paints a part.
   * @param {number} name
   * @param {number} screenScale pixels per point of the screen. A part with a density of its own has that many instead
   * @returns {import('./module.js').Picture}
   */
  paint(name, screenScale) {
    const { width, height, density } = this.parts.find(part => part.name === name), scale = density || screenScale;
    return this.kit.picture({ width, height, scale }, pixels => this.kit.exports.ui_view_paint(this.at, name, scale, pixels));
  }

  /**
   * Reads a structure from the memory of the kit.
   * @param {Structure} structure
   * @param {number} at its address
   * @returns {Record<string, number | boolean>}
   */
  read({ size, fields }, at) {
    const { buffer, byteOffset } = this.kit.bytes(at, size), view = new DataView(buffer, byteOffset, size);
    return Object.fromEntries(Object.entries(fields).map(([name, [offset, type]]) => {
      const value = view[`get${type}`](offset, LITTLE_ENDIAN);
      return [name, type === 'Uint8' ? Boolean(value) : value];
    }));
  }

  #readCourse(at) {
    if (!at) return null;
    const { moments, count, start, repeats } = this.read(COURSE, at);
    return { moments: this.#readAll(MOMENT, moments, count), start, repeats };
  }

  #readAll(structure, first, count) {
    return Array.from({ length: count }, (_, index) => this.read(structure, first + index * structure.size));
  }
}
