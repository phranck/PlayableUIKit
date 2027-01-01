/** @file Checks how a page shows controls: which pictures it draws, when it draws them again, and how they move. No browser is needed. */
import assert from 'node:assert/strict';
import { readFile } from 'node:fs/promises';
import { afterEach, test } from 'node:test';
import { DISH_SIDE, FADER_PART, FADER_ROOM, KEY_PART, KEY_ROOM, LAMP_PART, LAMP_SIZE, LIGHT, METAL, PRESS } from '../Kit/control-values.js';
import { ControlKit } from '../Kit/controls.js';
import { Face } from '../Kit/faces.js';
import { KitModule } from '../Kit/module.js';

/** Stands in for an animation of the browser. */
class Animation {
  startTime = null;
  canceled = false;
  constructor(frames, timing) { Object.assign(this, { frames, timing }); }
  cancel() { this.canceled = true; }
}

/** Stands in for an element and for a canvas, which counts how often it was painted. */
class Element {
  style = {};
  dataset = {};
  children = [];
  painted = 0;
  animations = [];
  getContext() { return { putImageData: () => { this.painted++; } }; }
  replaceChildren(...children) { this.children = children; }
  animate(frames, timing) { return this.animations[this.animations.push(new Animation(frames, timing)) - 1]; }
}

Object.assign(globalThis, {
  document: { createElement: () => new Element() },
  ImageData: class { constructor(pixels, width, height) { Object.assign(this, { pixels, width, height }); } },
});

const module = await KitModule.start(await WebAssembly.compile(await readFile(new URL('../build/player.wasm', import.meta.url))), {
  calls: { draw_letters: () => 0, fit_letters: () => 0 },
});
const kit = new ControlKit(module);

let now = 0;
const open = [];
const faceOf = (kind, state, act) => {
  const face = new Face(kit, kind, state, { act, scale: 2, clock: () => now });
  open.push(face);
  return face;
};
afterEach(() => {
  for (const face of open.splice(0)) face.close();
  now = 0;
});

const KEY = { width: DISH_SIDE, height: DISH_SIDE }, MIDDLE = { x: KEY_ROOM + DISH_SIDE / 2, y: KEY_ROOM + DISH_SIDE / 2 };

test('a part is a canvas at its place, drawn with the pixels of the screen', () => {
  const { element } = faceOf('key', KEY), [cap] = element.children;
  assert.equal(element.children.length, 1);
  assert.equal(cap.width, Number.parseFloat(cap.style.width) * 2);
  assert.equal(cap.painted, 1);
});

test('a picture is drawn again only when it looks different', () => {
  const face = faceOf('key', KEY), [cap] = face.element.children;
  face.show({ focused: true });
  assert.equal(face.element.children.length, 2);
  assert.equal(face.element.children[0], cap);
  assert.equal(cap.painted, 1);
  face.show({ focused: false, metal: METAL.dark });
  assert.deepEqual(face.element.children, [cap]);
  assert.equal(cap.painted, 2);
});

test('a press is shown at once, and its action reaches the page', () => {
  const actions = [], face = faceOf('key', KEY, action => actions.push(action.name)), [cap] = face.element.children;
  face.press(PRESS.down, MIDDLE);
  assert.equal(cap.painted, 2);
  assert.deepEqual(actions, []);
  face.press(PRESS.up, MIDDLE);
  assert.equal(cap.painted, 3);
  assert.equal(actions.length, 1);
  face.press(PRESS.chosen, { part: KEY_PART.cap });
  assert.equal(actions.length, 2);
});

test('a blinking lamp follows its course, and the same course goes on', () => {
  now = 5;
  const face = faceOf('lamp', { width: LAMP_SIZE, height: LAMP_SIZE, color: LIGHT.red, strength: 1, blinks: true });
  const light = face.canvasOf(LAMP_PART.light), [course] = light.animations;
  assert.equal(course.timing.iterations, Infinity);
  assert.equal(course.frames[0].offset, 0);
  assert.equal(course.frames.at(-1).offset, 1);
  assert.ok(course.startTime <= 5000);
  now = 6;
  face.show({});
  assert.equal(light.animations.length, 1);
  face.show({ strength: 0 });
  assert.equal(course.canceled, true);
});

test('the cap of a fader rests where its motor took it', () => {
  const face = faceOf('fader', { width: 200, level: 0 });
  const cap = face.canvasOf(FADER_PART.cap);
  face.show({ level: 1 });
  const [way] = cap.animations;
  assert.equal(way.timing.iterations, 1);
  assert.match(way.frames[0].transform, /^translate\(-\d/);
  now = 60;
  face.show({ focused: true });
  assert.equal(way.canceled, true);
  assert.ok(Number.parseFloat(cap.style.left) > FADER_ROOM + 60);
});

test('a page hears where a key moved the cap, which is there already', () => {
  const values = [], face = faceOf('fader', { width: 200, level: 0.5 }, ({ value }) => values.push(value));
  const cap = face.canvasOf(FADER_PART.cap), before = cap.style.left;
  face.press(PRESS.most, { part: FADER_PART.area });
  assert.deepEqual(values, [1]);
  assert.notEqual(cap.style.left, before);
  assert.equal(cap.animations.length, 0);
});

test('a closed face stays as it is, whatever is still reported to it', () => {
  const actions = [], face = faceOf('key', KEY, action => actions.push(action.name)), [cap] = face.element.children;
  face.close();
  face.show({ metal: METAL.dark });
  face.press(PRESS.down, MIDDLE);
  face.press(PRESS.up, MIDDLE);
  face.close();
  assert.equal(face.partAt(MIDDLE), 0);
  assert.deepEqual(face.parts, []);
  assert.equal(cap.painted, 1);
  assert.deepEqual(actions, []);
});

test('a page finds out what lies below a finger', () => {
  const face = faceOf('key', KEY);
  assert.equal(face.partAt(MIDDLE), KEY_PART.cap);
  assert.equal(face.partAt({ x: -20, y: -20 }), 0);
});
