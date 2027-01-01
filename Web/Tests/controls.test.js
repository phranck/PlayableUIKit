/** @file Checks the controls as a page uses them: state in, parts and actions out. The tests of the kit check how they look. */
import assert from 'node:assert/strict';
import { readFile } from 'node:fs/promises';
import { test } from 'node:test';
import {
  CAP_COLOR, CAPTION_PART, DISH_SIDE, FADER_ACTION, FADER_PART, FADER_ROOM, KEY_ACTION, KEY_PART, KEY_ROOM, LAMP_PART, LAMP_SIZE,
  LIGHT, METAL, PLATE_PART, PLATE_ROOM, PRESS, RECESS_PART, ROLE, SCROLL_BAR_ACTION, SCROLL_BAR_PART, SIGN, TOUCH,
} from '../Kit/control-values.js';
import { ControlKit } from '../Kit/controls.js';
import { KitModule } from '../Kit/module.js';

const MODULE = new URL('../build/player.wasm', import.meta.url);
/** The font of the captions in the apps. */
const CAPTIONS = new URL('../../Fonts/Captions/InterTight-Medium.ttf', import.meta.url);

const module = await KitModule.start(await WebAssembly.compile(await readFile(MODULE)), {
  calls: { draw_letters: () => 0, fit_letters: () => 0 },
});
const kit = new ControlKit(module);
const font = kit.openFont(await readFile(CAPTIONS));

const KEY = { width: DISH_SIDE, height: DISH_SIDE }, MIDDLE = { x: KEY_ROOM + DISH_SIDE / 2, y: KEY_ROOM + DISH_SIDE / 2 };
const named = (view, name) => view.parts.find(part => part.name === name);

test('a key is a button that is pressed and asks for its action', () => {
  const key = kit.open('key', { ...KEY, color: CAP_COLOR.green }, 0);
  assert.deepEqual(key.parts.map(part => [part.name, part.touch, part.role]), [[KEY_PART.cap, TOUCH.takes, ROLE.button]]);
  const before = named(key, KEY_PART.cap).picture, resting = key.paint(KEY_PART.cap, 2);
  assert.equal(key.partAt(MIDDLE, 1), KEY_PART.cap);
  assert.equal(key.press(PRESS.down, MIDDLE, 1), null);
  assert.notEqual(named(key, KEY_PART.cap).picture, before);
  assert.notDeepEqual(key.paint(KEY_PART.cap, 2), resting);
  assert.deepEqual(key.press(PRESS.up, MIDDLE, 2), { name: KEY_ACTION.pressed, value: 0 });
  assert.deepEqual(key.paint(KEY_PART.cap, 2), resting);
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

test('a key that is locked in the hand springs up and does nothing', () => {
  const key = kit.open('key', KEY, 0), resting = key.paint(KEY_PART.cap, 2);
  key.press(PRESS.down, MIDDLE, 1);
  key.show({ locked: true }, 2);
  assert.deepEqual(key.paint(KEY_PART.cap, 2), resting);
  assert.equal(key.press(PRESS.up, MIDDLE, 3), null);
  key.close();
});

test('a lamp blinks along a course that begins again', () => {
  const lamp = kit.open('lamp', { width: LAMP_SIZE, height: LAMP_SIZE, color: LIGHT.red, strength: 1, blinks: true }, 5);
  const { course } = named(lamp, LAMP_PART.light);
  assert.equal(course.repeats, true);
  assert.equal(course.moments[0].at, 0);
  assert.ok(course.moments.length >= 2);
  assert.ok(course.moments.some(moment => moment.opacity === 0) && course.moments.some(moment => moment.opacity === 1));
  assert.equal(named(lamp, LAMP_PART.bulb).course, null);
  lamp.close();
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
    const { x, course } = named(fader, FADER_PART.cap);
    assert.equal(course, null);
    assert.notEqual(x, before);
    fader.show({ focused: true }, 1.1);
    assert.equal(named(fader, FADER_PART.cap).x, x);
    assert.equal(named(fader, FADER_PART.area).value, value);
    // A page that wants the old level gets it from the motor
    fader.show({ level: 0.5, byHand: false }, 1.2);
    assert.equal(named(fader, FADER_PART.cap).x, before);
    assert.ok(named(fader, FADER_PART.cap).course);
    fader.close();
  }
});

test('a scroll bar turns a page back as a negative number of rows', () => {
  const bar = kit.open('scrollBar', { height: 400, rows: 14, seen: 6, position: 8 }, 0);
  const turned = bar.press(PRESS.loweredFar, { part: SCROLL_BAR_PART.area }, 1);
  assert.deepEqual(turned, { name: SCROLL_BAR_ACTION.turned, value: -6 });
  bar.close();
});

test('a caption is as wide as its word, and a sign needs no font', () => {
  const widthOf = state => {
    const caption = kit.open('caption', state, 0), { width } = named(caption, CAPTION_PART.print);
    assert.ok(caption.paint(CAPTION_PART.print, 2).pixels.some(Boolean));
    caption.close();
    return width;
  };
  assert.ok(widthOf({ font, text: 'AIRPLAY' }) > widthOf({ font, text: 'PLAY' }));
  assert.ok(widthOf({ font, text: 'LAUTLOS Ä' }) > 0);
  assert.ok(widthOf({ sign: SIGN.minus }) > 0);
});

test('plates and recesses have their room around them', () => {
  const plate = kit.open('plate', { width: 120, height: 80, corner: 10, edged: true }, 0);
  const metal = named(plate, PLATE_PART.metal);
  assert.deepEqual([metal.x, metal.y, metal.width, metal.height], [PLATE_ROOM, PLATE_ROOM, 120, 80]);
  assert.deepEqual([plate.paint(PLATE_PART.metal, 2).width, plate.paint(PLATE_PART.metal, 2).height], [240, 160]);
  const recess = kit.open('recess', { width: 40, height: 40, corner: 4 }, 0);
  assert.deepEqual(recess.parts.map(part => part.name), [RECESS_PART.wall]);
  for (const each of [plate, recess]) each.close();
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

test('the page learns the colors of the metal', () => {
  assert.notEqual(kit.plateColor(METAL.light), kit.plateColor(METAL.dark));
  assert.notEqual(kit.printColor(METAL.light), kit.printColor(METAL.dark));
});
