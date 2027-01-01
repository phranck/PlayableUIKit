/** @file Checks the displays as a page uses them: commands in, dots out. The tests of the kit check the patterns themselves. */
import assert from 'node:assert/strict';
import { readFile } from 'node:fs/promises';
import { test } from 'node:test';
import { DisplayKit } from '../Kit/displays.js';
import { ALIGNMENT, DISPLAY_CORNER, FACE, HEARD_SAMPLES, MOST_BANDS, PHOSPHOR, STYLE, TONE } from '../Kit/values.js';

const MODULE = new URL('../build/player.wasm', import.meta.url);

/** The columns a letter from the page takes in these tests, and the part of a dot it covers. */
const LETTER = 4, COVERED = 255;

/** Stands in for the browser, which is not here. Every letter is a full block, and what the kit asks for is written down. */
const asked = [];
const letters = {
  draw(line, columns, coverage) {
    asked.push(line);
    coverage?.fill(COVERED);
    return [...line.text].length * LETTER;
  },
  fit: ({ text }, columns) => [...text].slice(0, Math.max(0, Math.floor(columns / LETTER) - 1)).join(''),
};

const kit = await DisplayKit.create(await WebAssembly.compile(await readFile(MODULE)), letters);

/** A display as text: a full stop for each dark dot and a number sign for each lit one. */
const drawn = display => {
  const { width, height, pixels } = display.picture();
  return Array.from({ length: height }, (_, row) =>
    Array.from({ length: width }, (_, column) => (pixels[(row * width + column) * 4 + 3] ? '#' : '.')).join(''));
};

/** The color of a dot as 0xRRGGBB. */
const colorAt = (display, column, row) => {
  const { width, pixels } = display.picture(), at = (row * width + column) * 4;
  return pixels[at] * 0x10000 + pixels[at + 1] * 0x100 + pixels[at + 2];
};

test('a rectangle has the color of its tone, and what lies outside is left out', () => {
  const display = kit.open(4, 3, PHOSPHOR.amber);
  display.light(2, 1, 9, 1, TONE.bright);
  assert.deepEqual(drawn(display), ['....', '..##', '....']);
  assert.equal(colorAt(display, 2, 1), kit.colorOf(PHOSPHOR.amber, TONE.bright));
  display.clear();
  assert.deepEqual(drawn(display), ['....', '....', '....']);
  display.close();
});

test('letters and digits come from the patterns of the kit', () => {
  const display = kit.open(5, 9, PHOSPHOR.blue);
  display.write('T', 0, 0, TONE.normal);
  assert.deepEqual(drawn(display), ['#####', '..#..', '..#..', '..#..', '..#..', '..#..', '..#..', '.....', '.....']);
  display.close();
  assert.equal(kit.columnsOf('12:34', FACE.number), 46);
  assert.deepEqual(asked, []);
});

test('a letter and its mark are one, whichever way the page writes them', () => {
  assert.equal(kit.columnsOf('u\u0308'), kit.columnsOf('\u00FC'));
  assert.deepEqual(asked, []);
});

test('the page draws what has no pattern', () => {
  assert.equal(kit.columnsOf('東京'), 2 * LETTER);
  assert.equal(asked.at(-1).text, '東京');
  assert.equal(asked.at(-1).name, false);
  const display = kit.open(2 * LETTER, 9, PHOSPHOR.white);
  display.write('東京', 0, 0, TONE.normal, FACE.name);
  assert.equal(asked.at(-1).name, true);
  assert.equal(drawn(display)[0], '#'.repeat(2 * LETTER));
  display.close();
});

test('the page learns from where a text is read, and gets every sign of it', () => {
  kit.columnsOf('東京');
  assert.equal(asked.at(-1).fromRight, false);
  kit.columnsOf('חדשות');
  assert.equal(asked.at(-1).fromRight, true);
  kit.columnsOf('\uFEFFחדשות');
  assert.equal(asked.at(-1).text, '\uFEFFחדשות');
});

test('a text is cut to a width', () => {
  assert.equal(kit.cut('Donau Tech Radio', 200), 'Donau Tech Radio');
  assert.equal(kit.cut('Donau Tech Radio', 35), 'Donau…');
  assert.equal(kit.cut('東京東京東京', 4 * LETTER), '東京東…');
});

test('a line that is too long runs, and a short one stands where it should', () => {
  const look = { tone: TONE.normal, phosphor: PHOSPHOR.blue };
  const long = kit.openLine('A title that is too long', { length: 40 }, look), short = kit.openLine('I', { length: 40, alignment: ALIGNMENT.right }, look);
  assert.ok(long.run.steps > 0);
  assert.equal(long.run.forward, -1);
  assert.equal(kit.placeOf(long.run, 0), long.run.start);
  assert.ok(kit.placeOf(long.run, 5) < long.run.start);
  assert.equal(short.run.steps, 0);
  assert.equal(short.run.start + short.picture.columns, 40);
  const display = kit.open(10, 9, PHOSPHOR.blue);
  display.show(long.picture, [2, 0, 5, 9]);
  assert.ok(drawn(display).every(row => /^\.\.[.#]{5}\.\.\.$/.test(row)));
  for (const each of [long.picture, short.picture, display]) each.close();
});

test('levels need a whole number of bands within the capacity of the analyzer', () => {
  for (const remember of [false, true]) {
    for (const count of [1.5, 0, MOST_BANDS + 1, 2 ** 32 + 1, NaN, Infinity]) {
      assert.throws(() => kit.openLevels(count, { remember }).close(), RangeError, `count=${count}, remember=${remember}`);
    }
    for (const count of [1, MOST_BANDS]) {
      /** Both ends of the range must expose exactly the requested bands. */
      const levels = kit.openLevels(count, { remember });
      assert.equal(levels.bands.length, count);
      levels.close();
    }
  }
});

test('WebAssembly refuses band counts outside the analyzer capacity even when called directly', () => {
  for (const count of [-1, 0, MOST_BANDS + 1]) {
    /** A direct caller owns any memory the module hands back. */
    const at = kit.kit.exports.page_open_levels(count);
    if (at) kit.kit.exports.free(at);
    assert.equal(at, 0, `count=${count}`);
  }
});

test('WebAssembly keeps the single band count argument of the original levels export', () => {
  assert.equal(kit.kit.exports.page_open_levels.length, 1);
});

test('bars rise with the sound and fall without it', () => {
  const levels = kit.openLevels(MOST_BANDS), display = kit.open(4 * MOST_BANDS, 20, PHOSPHOR.blue);
  levels.advance(1, true);
  levels.take(Array.from({ length: MOST_BANDS }, () => 1));
  assert.ok(levels.advance(1.01, true));
  assert.deepEqual(new Set(levels.bands), new Set([1]));
  display.drawBars(levels, 0, 0, 20, MOST_BANDS);
  assert.ok(drawn(display).every(row => row === '###.'.repeat(MOST_BANDS)));
  assert.ok(levels.advance(1.1, false));
  assert.ok(levels.bands[0] < 1);
  let time = 1.1;
  while (levels.advance((time += 0.05), false)) assert.ok(time < 5);
  for (const each of [levels, display]) each.close();
});

test('an oscilloscope shows the samples, and a waterfall what was heard before', () => {
  const levels = kit.openLevels(MOST_BANDS, { remember: true }), display = kit.open(40, 21, PHOSPHOR.blue);
  levels.advance(1, true);
  levels.take(Array.from({ length: MOST_BANDS }, () => 1));
  levels.hear(Array.from({ length: HEARD_SAMPLES }, () => -1));
  assert.ok(levels.advance(1.1, true));
  display.drawAnalyzer(levels, STYLE.oscilloscope);
  // A loud sample is pressed together. -1 lies at -0.98 of the ten rows below the middle
  assert.equal(drawn(display)[20], '#'.repeat(40));
  display.clear();
  for (let time = 1.1; time < 3; time += 0.02) {
    levels.take(Array.from({ length: MOST_BANDS }, () => 1));
    levels.advance(time, true);
  }
  display.drawAnalyzer(levels, STYLE.waterfall);
  const full = drawn(display).join('').split('#').length;
  let time = 3;
  while (levels.advance((time += 0.05), false)) assert.ok(time < 8);
  display.clear();
  display.drawAnalyzer(levels, STYLE.waterfall);
  assert.ok(drawn(display).join('').split('#').length < full);
  for (const each of [levels, display]) each.close();
});

test('glass, lattice and shade have the size of the display', () => {
  const lattice = kit.paintLattice(3, 2, 2);
  assert.deepEqual([lattice.width, lattice.height], [11, 7]);
  assert.equal(lattice.pixels[3], 0);
  assert.equal(lattice.pixels[3 * 4 + 3], 255);
  const glass = { width: 40, height: 30, corner: DISPLAY_CORNER, scale: 2 };
  for (const { width, height, pixels } of [kit.paintFrame(glass), kit.paintShade(glass)]) {
    assert.deepEqual([width, height], [80, 60]);
    assert.ok(pixels.some(Boolean));
  }
});
