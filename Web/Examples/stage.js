/** @file Shows one example and lets pointer, keys and aids operate it. It draws nothing itself. */
import { PRESS, ROLE } from '../Kit/control-values.js';
import { pageClock, Pieces, SECOND_MS } from '../Kit/faces.js';

/** What each role is for the browser. A part without an entry is decoration. */
const BROWSER_ROLE = Object.freeze({
  [ROLE.text]: 'img',
  [ROLE.button]: 'button',
  [ROLE.switch]: 'switch',
  [ROLE.slider]: 'slider',
  [ROLE.choice]: 'radio',
  [ROLE.field]: 'textbox',
  [ROLE.link]: 'link',
  [ROLE.list]: 'group',
});

/** What each key asks of the part that has the focus. */
const KEYS = Object.freeze({
  Enter: PRESS.chosen,
  ' ': PRESS.chosen,
  ArrowRight: PRESS.raised,
  ArrowUp: PRESS.raised,
  ArrowLeft: PRESS.lowered,
  ArrowDown: PRESS.lowered,
  PageUp: PRESS.raisedFar,
  PageDown: PRESS.loweredFar,
  End: PRESS.most,
  Home: PRESS.least,
});

/** The keys whose meaning is the other one where values grow downwards: on an upright slider, such as a scroll bar, and in a list. */
const UPRIGHT_KEYS = Object.freeze({ ArrowUp: PRESS.lowered, ArrowDown: PRESS.raised, PageUp: PRESS.loweredFar, PageDown: PRESS.raisedFar });

/** Lines of a wheel for one of its notches, which is what browsers report. */
const NOTCH_LINES = 3;

const px = points => `${points}px`;

/** What aids find in one view: an element at the place of every part they can read or operate. */
class Aids {
  element = document.createElement('div');
  #name;
  #press;
  #elements = new Map();
  /** Whether the view is a list with its lines. */
  #isList = false;

  /**
   * @param {string} name says which view it is
   * @param {(step: number, part: number) => void} press reports what a key or an aid does
   */
  constructor(name, press) {
    this.#name = name;
    this.#press = press;
    this.element.className = 'aids';
  }

  /** Shows the parts of the view as they are now. One that stays keeps its element, and with it the focus. */
  show(parts) {
    const shown = new Map();
    this.#isList = parts.some(({ role }) => role === ROLE.list);
    for (const part of parts.filter(({ role }) => role in BROWSER_ROLE)) {
      const element = this.#elements.get(part.name) ?? this.#make(part.name);
      this.#describe(element, part);
      shown.set(part.name, element);
    }
    for (const [name, element] of this.#elements) if (!shown.has(name)) element.remove();
    // An element that is already at its place is not touched, because it would lose the focus
    [...shown.values()].forEach((element, index) => {
      const there = this.element.children[index];
      if (there !== element) this.element.insertBefore(element, there ?? null);
    });
    this.#elements = shown;
  }

  #make(part) {
    const element = document.createElement('div');
    element.addEventListener('keydown', event => {
      const growsDown = this.#isList || element.ariaOrientation === 'vertical';
      const step = (growsDown ? UPRIGHT_KEYS[event.key] : undefined) ?? KEYS[event.key];
      if (step === undefined || event.metaKey || event.ctrlKey || event.altKey) return;
      event.preventDefault();
      this.#press(step, part);
    });
    // An aid clicks without a pointer
    element.addEventListener('click', () => this.#press(PRESS.chosen, part));
    return element;
  }

  #describe(element, { name, x, y, width, height, role, disabled, value, low, high }) {
    Object.assign(element.style, { left: px(x), top: px(y), width: px(width), height: px(height) });
    element.setAttribute('role', BROWSER_ROLE[role]);
    element.setAttribute('aria-label', `${this.#name}, part ${name}`);
    element.toggleAttribute('data-disabled', disabled);
    element.setAttribute('aria-disabled', disabled);
    if (role !== ROLE.text) element.tabIndex = disabled ? -1 : 0;
    if (role === ROLE.switch || role === ROLE.choice) element.setAttribute('aria-checked', value > 0);
    if (role !== ROLE.slider) return;
    for (const [key, number] of Object.entries({ min: low, max: high, now: value })) element.setAttribute(`aria-value${key}`, number);
    element.setAttribute('aria-orientation', height > width ? 'vertical' : 'horizontal');
  }
}

/** One example on the page. */
export class Stage {
  element = document.createElement('div');
  #example;
  #shown;
  /** The view a press went down on and the pointer that did it, `null` while there is none. @type {?{number: number, pointerId: number}} */
  #held = null;
  /** Whether somebody sees the example. Only then it changes by itself. */
  #isSeen = false;
  /** Number of the view the pointer is over, `null` for none. */
  #over = null;
  #timer = 0;

  /**
   * Prepares the place of an example. `begin` shows it.
   * @param {import('./examples.js').Example} example
   * @param {number} scale pixels per point
   */
  constructor(example, scale) {
    this.#example = example;
    this.element.className = 'stage';
    Object.assign(this.element.style, { width: px(example.width), height: px(example.height) });
    const darkest = example.layers.findLastIndex(({ shade }) => shade > 0);
    this.#shown = example.layers.map(({ x, y, shade }, number) => {
      const pieces = new Pieces(scale), aids = new Aids(`${example.component}, ${example.state}`, (step, part) => this.#report(number, step, { part }));
      aids.element.inert = number < darkest;
      for (const { style } of [pieces.element, aids.element]) Object.assign(style, { left: px(x), top: px(y) });
      if (shade > 0) this.element.append(this.#shadeOf(shade));
      this.element.append(pieces.element, aids.element);
      return { pieces, aids };
    });
    this.#listen();
  }

  /** Shows the example as it is now, and again whenever it changes by itself. */
  begin() {
    this.#isSeen = true;
    this.#example.update(pageClock());
    this.#place();
  }

  /** Lets it rest until `begin`, because nobody sees it. */
  rest() {
    this.#isSeen = false;
    clearTimeout(this.#timer);
  }

  /** Stops everything, before its example goes. */
  close() {
    this.rest();
    for (const { pieces } of this.#shown) pieces.close();
  }

  #shadeOf(opacity) {
    const shade = document.createElement('div');
    shade.className = 'shade';
    shade.style.opacity = opacity;
    return shade;
  }

  /** Shows every view as it is now, and wakes up when one of them changes next. */
  #place() {
    this.#example.layers.forEach(({ view }, number) => {
      this.#shown[number].pieces.show(view, pageClock());
      this.#shown[number].aids.show(view.parts);
    });
    clearTimeout(this.#timer);
    const { next } = this.#example;
    if (this.#isSeen && Number.isFinite(next)) this.#timer = setTimeout(() => this.begin(), Math.max(0, next - pageClock()) * SECOND_MS);
  }

  #report(number, step, where) {
    const asked = this.#example.press(number, step, where, pageClock());
    this.#place();
    return asked;
  }

  /** Where the pointer is on the surface of a view. */
  #whereOn(number, { clientX, clientY }) {
    const { left, top } = this.element.getBoundingClientRect(), { x, y } = this.#example.layers[number];
    return { x: clientX - left - x, y: clientY - top - y };
  }

  /** Number of the front view that takes a press here, or `null`. */
  #hit(event) {
    const { layers } = this.#example;
    for (let number = layers.length - 1; number >= 0; number--) {
      if (layers[number].view.partAt(this.#whereOn(number, event), pageClock())) return number;
      if (layers[number].shade > 0) return null;
    }
    return null;
  }

  #hover(number, event) {
    if (this.#over !== null && this.#over !== number) this.#report(this.#over, PRESS.away, {});
    this.#over = number;
    if (number !== null) this.#report(number, PRESS.over, this.#whereOn(number, event));
  }

  #listen() {
    const isHolding = event => this.#held?.pointerId === event.pointerId;
    const release = step => event => {
      if (!isHolding(event)) return;
      const { number } = this.#held;
      this.#held = null;
      this.#report(number, step, this.#whereOn(number, event));
    };
    const on = {
      pointerdown: event => {
        if (event.button !== 0 || this.#held !== null) return;
        const number = this.#hit(event), { pointerId } = event;
        if (number === null) return;
        this.#held = { number, pointerId };
        this.element.setPointerCapture(pointerId);
        this.#report(number, PRESS.down, this.#whereOn(number, event));
      },
      pointermove: event => {
        if (isHolding(event)) this.#report(this.#held.number, PRESS.moved, this.#whereOn(this.#held.number, event));
        else if (this.#held === null && event.pointerType === 'mouse') this.#hover(this.#hit(event), event);
      },
      pointerup: release(PRESS.up),
      pointercancel: release(PRESS.canceled),
      pointerleave: event => { if (this.#held === null) this.#hover(null, event); },
      wheel: event => {
        const number = this.#hit(event);
        if (number === null) return;
        const isSmooth = event.deltaMode === WheelEvent.DOM_DELTA_PIXEL, turn = isSmooth ? event.deltaY : event.deltaY / NOTCH_LINES;
        const looks = () => JSON.stringify(this.#example.layers[number].view.parts), before = looks();
        const asked = this.#report(number, isSmooth ? PRESS.rolled : PRESS.notched, { ...this.#whereOn(number, event), turn });
        // A list scrolls itself without asking. At its end nothing changes any more, and the page scrolls on
        if (asked || looks() !== before) event.preventDefault();
      },
    };
    for (const [name, listener] of Object.entries(on)) this.element.addEventListener(name, listener, { passive: false });
  }
}
