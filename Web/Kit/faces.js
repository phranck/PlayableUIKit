/** @file Shows controls and other views on a page. Each part is a canvas, and the browser moves it along the course the kit gives it. */

/** Milliseconds of a second. */
export const SECOND_MS = 1000;

/** The seconds since the page began, which is the clock of its animations. */
export const pageClock = () => performance.now() / SECOND_MS;

/** Where a moment has a part. A browser reads a list from its end: it resizes the part first, then turns it, then moves it. */
const styleAt = ({ x, y, angle, scaleX, scaleY, opacity }) => ({
  transform: `translate(${x}px, ${y}px) rotate(${angle}deg) scale(${scaleX}, ${scaleY})`,
  opacity,
});

/** Whether two courses are the same, so that one goes on instead of the other. */
const isSame = (one, other) => JSON.stringify(one) === JSON.stringify(other);

/** One part of a control with its canvas. */
class Piece {
  canvas = document.createElement('canvas');
  #picture;
  #course = null;
  #way = null;

  constructor() {
    Object.assign(this.canvas.style, { position: 'absolute', pointerEvents: 'none' });
  }

  /**
   * Shows the part as it is now.
   * @param {import('./view.js').Part} part
   * @param {() => import('./module.js').Picture} paint draws it, which only a new picture needs
   * @param {number} now the time in seconds
   */
  show(part, paint, now) {
    const { x, y, width, height, picture, course, density } = part;
    Object.assign(this.canvas.style, {
      left: `${x}px`, top: `${y}px`, width: `${width}px`, height: `${height}px`, imageRendering: density ? 'pixelated' : '',
    });
    if (picture !== this.#picture) {
      this.#picture = picture;
      // A part without a picture only marks a place
      if (picture) this.#draw(paint());
    }
    this.#follow(course, now);
  }

  /** Stops moving. */
  close() {
    this.#way?.cancel();
  }

  #draw({ width, height, pixels }) {
    Object.assign(this.canvas, { width, height });
    this.canvas.getContext('2d').putImageData(new ImageData(pixels, width, height), 0, 0);
  }

  #follow(course, now) {
    const isOver = this.#way && !this.#course.repeats && now >= this.#course.start + this.#course.moments.at(-1).at;
    if (isSame(course, this.#course) && !isOver) return;
    this.#way?.cancel();
    this.#way = null;
    this.#course = course;
    Object.assign(this.canvas.style, { transform: '', opacity: '' });
    if (!course) return;
    const { moments, start, repeats } = course, whole = moments.at(-1).at;
    if (!repeats) Object.assign(this.canvas.style, styleAt(moments.at(-1)));
    if (!repeats && now >= start + whole) return;
    this.#way = this.canvas.animate(moments.map(moment => ({ offset: moment.at / whole, ...styleAt(moment) })), {
      duration: whole * SECOND_MS, iterations: repeats ? Infinity : 1, fill: 'both',
    });
    this.#way.startTime = start * SECOND_MS;
  }
}

/** The parts of a view on a page. They take no pointer: the page reports every press to the view. */
export class Pieces {
  /** What there is to see. Its upper left corner is that of the surface of the view. */
  element = document.createElement('div');
  #pieces = new Map();
  #scale;

  /** Starts without a part. `scale` is the number of pixels per point. */
  constructor(scale) {
    this.#scale = scale;
    Object.assign(this.element.style, { position: 'absolute', pointerEvents: 'none' });
  }

  /**
   * Shows the parts of a view as they are now. A part keeps its canvas as long as the view has it.
   * @param {import('./view.js').View} view
   * @param {number} now the time in seconds on the clock of the animations
   */
  show(view, now) {
    const shown = new Map();
    for (const part of view.parts) {
      const piece = this.#pieces.get(part.name) ?? new Piece();
      piece.show(part, () => view.paint(part.name, this.#scale), now);
      shown.set(part.name, piece);
    }
    const isUnchanged = shown.size === this.#pieces.size && [...shown.keys()].every(name => this.#pieces.has(name));
    for (const [name, piece] of this.#pieces) if (!shown.has(name)) piece.close();
    this.#pieces = shown;
    if (!isUnchanged) this.element.replaceChildren(...[...shown.values()].map(piece => piece.canvas));
  }

  /** Stops every motion. The element stays as it is. */
  close() {
    for (const piece of this.#pieces.values()) piece.close();
  }

  /** The canvas of a part, or `undefined` where it is not to be seen. */
  canvasOf(name) {
    return this.#pieces.get(name)?.canvas;
  }
}

/** A control on a page. Whoever puts its element somewhere puts the upper left corner of its surface there. */
export class Face {
  #control;
  #pieces;
  #act;
  #clock;

  /**
   * Shows a control.
   * @param {import('./controls.js').ControlKit} kit
   * @param {Parameters<import('./controls.js').ControlKit['open']>[0]} kind
   * @param {import('./controls.js').State} state
   * @param {object} options
   * @param {number} options.scale pixels per point
   * @param {(action: {name: number, value: number}) => void} [options.act] does what a press asks for. Nothing by default
   * @param {() => number} [options.clock] tells the seconds on the clock of the animations of the page, which is the default
   */
  constructor(kit, kind, state, { scale, act = () => {}, clock = pageClock }) {
    this.#act = act;
    this.#clock = clock;
    this.#pieces = new Pieces(scale);
    this.#control = kit.open(kind, state, clock());
    this.#place();
  }

  /** What there is to see. It takes no pointer: the page reports every press with `press`. */
  get element() {
    return this.#pieces.element;
  }

  /** Releases the control. Its element stays as it is, and what is still reported to it changes nothing. */
  close() {
    this.#pieces.close();
    this.#control?.close();
    this.#control = null;
  }

  /** The parts as the kit has them now. A closed face has none. */
  get parts() {
    return this.#control?.parts ?? [];
  }

  /** Changes the state. `changes` holds the fields that are different now. */
  show(changes) {
    if (!this.#control) return;
    this.#control.show(changes, this.#clock());
    this.#place();
  }

  /**
   * Reports what somebody does, and shows it before the action follows.
   * @param {number} step one of `PRESS`
   * @param {{x?: number, y?: number, part?: number}} where a place on the surface in points, or the part a key or an aid means
   */
  press(step, where) {
    if (!this.#control) return;
    const action = this.#control.press(step, where, this.#clock());
    this.#place();
    if (action) this.#act(action);
  }

  /** Name of the part that would take a press at a place on the surface, or 0. */
  partAt(where) {
    return this.#control?.partAt(where, this.#clock()) ?? 0;
  }

  /** The canvas of a part, or `undefined` where it is not to be seen. */
  canvasOf(name) {
    return this.#pieces.canvasOf(name);
  }

  #place() {
    this.#pieces.show(this.#control, this.#clock());
  }
}
