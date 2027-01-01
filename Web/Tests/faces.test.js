/** @file Checks how a page shows controls: when it draws their pictures again, and which actions reach it. No browser is needed. */
import assert from 'node:assert/strict';
import { readFile } from 'node:fs/promises';
import { afterEach, test } from 'node:test';
import { DISH_SIDE, KEY_PART, KEY_ROOM, METAL, PRESS } from '../Kit/control-values.js';
import { ControlKit } from '../Kit/controls.js';
import { Face } from '../Kit/faces.js';
import { KitModule } from '../Kit/module.js';

/** Stands in for an element and for a canvas, which counts how often it was painted. */
class Element {
  style = {};
  dataset = {};
  children = [];
  painted = 0;
  getContext() { return { putImageData: () => { this.painted++; } }; }
  replaceChildren(...children) { this.children = children; }
}

Object.assign(globalThis, {
  document: { createElement: () => new Element() },
  ImageData: class { constructor(pixels, width, height) { Object.assign(this, { pixels, width, height }); } },
});

const module = await KitModule.start(await WebAssembly.compile(await readFile(new URL('../build/player.wasm', import.meta.url))), {
  calls: { draw_letters: () => 0, fit_letters: () => 0 },
});
const kit = new ControlKit(module);

const open = [];
const faceOf = (kind, state, act) => {
  const face = new Face(kit, kind, state, { act, scale: 2, clock: () => 0 });
  open.push(face);
  return face;
};
afterEach(() => {
  for (const face of open.splice(0)) face.close();
});

const KEY = { width: DISH_SIDE, height: DISH_SIDE }, MIDDLE = { x: KEY_ROOM + DISH_SIDE / 2, y: KEY_ROOM + DISH_SIDE / 2 };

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
