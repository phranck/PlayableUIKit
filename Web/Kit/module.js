/** @file PlayableUIKit, compiled to WebAssembly: its memory, its strings and the pictures it paints. Nothing here knows what is painted. */

import { PIXEL_BYTES } from './values.js';

/** What the module expects from its host. It neither reads nor writes files, so these calls have nothing to do. */
const HOST = {
  env: { emscripten_notify_memory_growth() {} },
  wasi_snapshot_preview1: { fd_close: () => 0, fd_seek: () => 0, fd_write: () => 0 },
};

/**
 * A finished picture.
 * @typedef {{width: number, height: number, pixels: Uint8ClampedArray}} Picture
 */

/**
 * Keeps bytes in the memory of the module until the call is over that asked for it.
 * @callback Hold
 * @param {Uint8Array} bytes
 * @returns {number} their address
 */

/** A running module. Every part of the kit calls it through `exports` and passes only numbers and addresses. */
export class KitModule {
  /** The functions of the kit. */
  exports;
  #raw;
  #encoder = new TextEncoder();
  // Without `ignoreBOM` it drops U+FEFF at the beginning of a text, and the lengths of both sides differ.
  #decoder = new TextDecoder('utf-8', { ignoreBOM: true });

  /**
   * Use `start`.
   * @param {WebAssembly.Instance} instance
   * @param {boolean} raw as in `start`
   */
  constructor(instance, raw) {
    this.exports = instance.exports;
    this.#raw = raw;
    this.exports._initialize?.();
  }

  /**
   * Starts a compiled module.
   * @param {WebAssembly.Module} module
   * @param {object} [options]
   * @param {boolean} [options.raw] deliver premultiplied BGRA as painted, instead of the RGBA of a canvas. Without it, `false`
   * @param {Record<string, Function>} [options.calls] functions the module calls in the page, by their names in C. None by default
   * @returns {Promise<KitModule>}
   */
  static async start(module, { raw = false, calls = {} } = {}) {
    return new KitModule(await WebAssembly.instantiate(module, { ...HOST, env: { ...HOST.env, ...calls } }), raw);
  }

  /**
   * Runs a call whose arguments lie in the memory of the module, and frees them afterwards.
   * @template Result
   * @param {(hold: Hold) => Result} call
   * @returns {Result}
   */
  within(call) {
    const held = [];
    try {
      return call(bytes => {
        const at = this.#allocate(bytes.length);
        held.push(at);
        this.bytes(at, bytes.length).set(bytes);
        return at;
      });
    } finally {
      for (const at of held) this.exports.free(at);
    }
  }

  /**
   * The bytes of a string for C. A zero inside would end the text there, so it only runs up to that.
   * @param {string} value
   * @returns {Uint8Array}
   */
  string(value) {
    return this.#encoder.encode(`${value}\0`);
  }

  /**
   * Reads a string.
   * @param {number} at its address
   * @param {number} length in bytes, without the closing zero
   * @returns {string}
   */
  text(at, length) {
    return this.#decoder.decode(this.bytes(at, length));
  }

  /**
   * Reads numbers in single precision. The copy belongs to the caller.
   * @param {number} at the address of the first one
   * @param {number} count
   * @returns {number[]}
   */
  numbers(at, count) {
    return [...new Float32Array(this.exports.memory.buffer, at, count)];
  }

  /**
   * Reads whole numbers. The copy belongs to the caller.
   * @param {number} at the address of the first one
   * @param {number} count
   * @returns {number[]}
   */
  integers(at, count) {
    return [...new Int32Array(this.exports.memory.buffer, at, count)];
  }

  /**
   * The memory itself. It moves when it grows, so nobody keeps this view beyond the next call.
   * @param {number} at the address of the first byte
   * @param {number} length
   * @returns {Uint8Array}
   */
  bytes(at, length) {
    return new Uint8Array(this.exports.memory.buffer, at, length);
  }

  /**
   * Paints into fresh memory and returns a copy that belongs to the caller.
   * @param {{width: number, height: number, scale: number}} size in points and pixels per point
   * @param {(pixels: number) => number} paint gets the address of the pixels and returns 0 when it refuses
   * @returns {Picture}
   * @throws {RangeError} when the kit refuses the picture
   */
  picture({ width, height, scale }, paint) {
    return this.pixels(this.exports.ui_pixels_of(width, scale), this.exports.ui_pixels_of(height, scale), paint);
  }

  /**
   * The same for a picture whose size is given in pixels.
   * @param {number} width
   * @param {number} height
   * @param {(pixels: number) => number} paint as in `picture`
   * @returns {Picture}
   * @throws {RangeError} when the kit refuses the picture
   */
  pixels(width, height, paint) {
    const size = width * height * PIXEL_BYTES, at = this.#allocate(size);
    try {
      if (!paint(at)) throw new RangeError(`The kit refused a picture of ${width} by ${height} pixels.`);
      if (!this.#raw) this.exports.page_convert(at, width * height);
      return { width, height, pixels: new Uint8ClampedArray(this.bytes(at, size)) };
    } finally {
      this.exports.free(at);
    }
  }

  #allocate(size) {
    const at = this.exports.malloc(Math.max(1, size));
    if (!at) throw new RangeError('The kit has no memory left.');
    return at;
  }
}
