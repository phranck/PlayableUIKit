/** @file Checks the controls as a page uses them: state in, parts and actions out. */
import assert from 'node:assert/strict';
import { readFile } from 'node:fs/promises';
import { test } from 'node:test';
import {
  CAP_COLOR, DISH_SIDE, FADER_ACTION, FADER_PART, FADER_ROOM, KEY_ACTION, KEY_PART, KEY_ROOM, METAL, PRESS, ROLE, SCROLL_BAR_ACTION,
  SCROLL_BAR_PART, TOUCH,
} from '../Kit/control-values.js';
import { ControlKit } from '../Kit/controls.js';
import { KitModule } from '../Kit/module.js';

const MODULE = new URL('../build/player.wasm', import.meta.url);

const module = await KitModule.start(await WebAssembly.compile(await readFile(MODULE)), {
  calls: { draw_letters: () => 0, fit_letters: () => 0 },
});
const kit = new ControlKit(module);

const KEY = { width: DISH_SIDE, height: DISH_SIDE }, MIDDLE = { x: KEY_ROOM + DISH_SIDE / 2, y: KEY_ROOM + DISH_SIDE / 2 };
const named = (view, name) => view.parts.find(part => part.name === name);

test('a key is a button that is pressed and asks for its action', () => {
  const key = kit.open('key', { ...KEY, color: CAP_COLOR.green }, 0);
  assert.deepEqual(key.parts.map(part => [part.name, part.touch, part.role]), [[KEY_PART.cap, TOUCH.takes, ROLE.button]]);
  const before = named(key, KEY_PART.cap).picture;
  assert.equal(key.partAt(MIDDLE, 1), KEY_PART.cap);
  assert.equal(key.press(PRESS.down, MIDDLE, 1), null);
  assert.notEqual(named(key, KEY_PART.cap).picture, before);
  assert.deepEqual(key.press(PRESS.up, MIDDLE, 2), { name: KEY_ACTION.pressed, value: 0 });
  assert.deepEqual(key.press(PRESS.chosen, { part: KEY_PART.cap }, 3), { name: KEY_ACTION.pressed, value: 0 });
  key.close();
});

test('a new state changes only what it names', () => {
  const key = kit.open('key', KEY, 0);
  key.show({ focused: true }, 1);
  assert.deepEqual(key.parts.map(part => part.name), [KEY_PART.cap, KEY_PART.ring]);
  key.show({ metal: METAL.dark }, 2);
  assert.equal(key.parts.length, 2);
  assert.throws(() => key.show({ colour: 1 }, 3), TypeError);
  assert.throws(() => key.show({ width: -1 }, 3), RangeError);
  key.show({ focused: false }, 4);
  assert.equal(key.parts.length, 1);
  key.close();
});

test('a hand moves the cap of a fader, and the fader says where to', () => {
  const width = 200, fader = kit.open('fader', { width, level: 0.5 }, 0), y = FADER_ROOM + 12;
  const { role, value, low, high } = named(fader, FADER_PART.area);
  assert.deepEqual([role, value, low, high], [ROLE.slider, 0.5, 0, 1]);
  fader.press(PRESS.down, { x: FADER_ROOM + 60, y }, 1);
  const moved = fader.press(PRESS.moved, { x: FADER_ROOM + width, y }, 1.1);
  assert.deepEqual(moved, { name: FADER_ACTION.moved, value: 1 });
  fader.close();
});

test('a fader stays where a key or a hand put it until the page says otherwise', () => {
  const width = 200, y = FADER_ROOM + 12, start = { width, level: 0.5 };
  const acts = [
    fader => fader.press(PRESS.raised, { part: FADER_PART.area }, 1),
    fader => { fader.press(PRESS.down, { x: FADER_ROOM + 20, y }, 1); return fader.press(PRESS.up, { x: FADER_ROOM + 20, y }, 1); },
  ];
  for (const act of acts) {
    const fader = kit.open('fader', start, 0), before = named(fader, FADER_PART.cap).x, { value } = act(fader);
    const { x } = named(fader, FADER_PART.cap);
    assert.notEqual(x, before);
    fader.show({ focused: true }, 1.1);
    assert.equal(named(fader, FADER_PART.cap).x, x);
    assert.equal(named(fader, FADER_PART.area).value, value);
    // A page that wants the old level gets it back
    fader.show({ level: 0.5, byHand: false }, 1.2);
    assert.equal(named(fader, FADER_PART.cap).x, before);
    fader.close();
  }
});

test('a scroll bar turns a page back as a negative number of rows', () => {
  const bar = kit.open('scrollBar', { height: 400, rows: 14, seen: 6, position: 8 }, 0);
  const turned = bar.press(PRESS.loweredFar, { part: SCROLL_BAR_PART.area }, 1);
  assert.deepEqual(turned, { name: SCROLL_BAR_ACTION.turned, value: -6 });
  bar.close();
});

test('controls that begin alike in one go are painted once', async context => {
  const paint = context.mock.method(module, 'picture'), state = { ...KEY, color: CAP_COLOR.red };
  const [one, other, pressed] = [state, state, state].map(each => kit.open('key', each, 0)), yellow = kit.open('key', { ...KEY, color: CAP_COLOR.yellow }, 0);
  const resting = one.paint(KEY_PART.cap, 2);
  assert.equal(other.paint(KEY_PART.cap, 2), resting);
  assert.equal(paint.mock.callCount(), 1);
  assert.notEqual(other.paint(KEY_PART.cap, 1).width, resting.width);
  assert.notDeepEqual(yellow.paint(KEY_PART.cap, 2), resting);
  pressed.press(PRESS.down, MIDDLE, 1);
  assert.notDeepEqual(pressed.paint(KEY_PART.cap, 2), resting);
  other.show({ color: CAP_COLOR.green }, 1);
  assert.notDeepEqual(other.paint(KEY_PART.cap, 2), resting);
  const before = paint.mock.callCount();
  await new Promise(done => setTimeout(done, 1));
  assert.deepEqual(one.paint(KEY_PART.cap, 2), resting);
  assert.equal(paint.mock.callCount(), before + 1);
  for (const each of [one, other, pressed, yellow]) each.close();
});
