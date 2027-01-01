/** @file The examples of the kit: every component in every state. The C code in `Tests/Sample` makes them, and the tests of the kit show the same ones. */
import { packedPress, View } from '../Kit/view.js';

/**
 * One view of an example.
 * @typedef {object} Layer
 * @property {View} view
 * @property {number} x where its surface begins in the example, in points
 * @property {number} y the same downwards
 * @property {number} shade how dark everything behind it is, 0 for not at all. A shade also keeps every press from there
 */

/** One example. It lives as long as its set. */
export class Example {
  /** Name of the component. */
  component;
  /** Name of the state it is in. */
  state;
  /** Width of its surface in points. */
  width;
  /** Height of its surface in points. */
  height;
  /** @type {Layer[]} Its views, the first one at the back. */
  layers;
  #kit;
  #set;
  #index;

  /**
   * Use `ExampleSet`.
   * @param {import('../Kit/module.js').KitModule} kit
   * @param {number} set address of the examples
   * @param {number} index
   */
  constructor(kit, set, index) {
    const { exports } = kit, text = at => kit.text(at, exports.strlen(at));
    Object.assign(this, {
      component: text(exports.example_component(set, index)),
      state: text(exports.example_state(set, index)),
      width: exports.example_width(set, index),
      height: exports.example_height(set, index),
      layers: Array.from({ length: exports.example_views(set, index) }, (_, number) => ({
        view: new View(kit, exports.example_view(set, index, number)),
        x: exports.example_x(set, index, number),
        y: exports.example_y(set, index, number),
        shade: exports.example_shade(set, index, number),
      })),
    });
    this.#kit = kit;
    this.#set = set;
    this.#index = index;
  }

  /**
   * Arranges it. It comes first, and again at `next`.
   * @param {number} time seconds on a clock that never goes back
   * @throws {RangeError} when the kit cannot show it
   */
  update(time) {
    if (!this.#kit.exports.example_update(this.#set, this.#index, time)) throw new RangeError(`The kit cannot show ${this.component}, ${this.state}.`);
    this.#refresh();
  }

  /** The time at which it changes by itself, or infinity. */
  get next() {
    return this.#kit.exports.example_next(this.#set, this.#index);
  }

  /**
   * Reports what somebody does to one of its views. The example takes the answer into its state.
   * @param {number} number the view
   * @param {number} step one of `PRESS`
   * @param {{x?: number, y?: number, part?: number, turn?: number}} where a place on the surface of the view, or the part a key or an aid means
   * @param {number} time as in `update`
   * @returns {boolean} whether the view asked for something
   */
  press(number, step, where, time) {
    const asked = this.#kit.within(hold => this.#kit.exports.example_press(this.#set, this.#index, number, hold(packedPress(step, where, time))));
    this.#refresh();
    return Boolean(asked);
  }

  /**
   * Checksum over everything the page learns about it, with every pixel.
   * @param {number} scale pixels per point
   * @param {bigint} sum the checksum it continues
   * @returns {bigint} 0 when a part cannot be painted
   */
  sum(scale, sum) {
    return BigInt.asUintN(64, this.#kit.exports.example_sum(this.#set, this.#index, scale, sum));
  }

  #refresh() {
    for (const { view } of this.layers) view.refresh();
  }
}

/** All examples on one metal. */
export class ExampleSet {
  /** @type {Example[]} Those of one component follow each other. */
  examples;
  #kit;
  #at;

  /**
   * Makes them.
   * @param {import('../Kit/module.js').KitModule} kit runs `examples.wasm`
   * @param {number} metal one of `METAL`
   * @param {number} font address of the font of every printed word
   * @throws {RangeError} when memory runs out
   */
  constructor(kit, metal, font) {
    this.#kit = kit;
    this.#at = kit.exports.examples_open(metal, font);
    if (!this.#at) throw new RangeError('The kit has no memory left.');
    this.examples = Array.from({ length: kit.exports.examples_count(this.#at) }, (_, index) => new Example(kit, this.#at, index));
  }

  /** Releases all of them. Nobody uses one afterwards. */
  close() {
    this.#kit.exports.examples_close(this.#at);
    this.#at = 0;
    this.examples = [];
  }
}
