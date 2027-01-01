/** @file Checks the displays as a page uses them: what the kit asks the page for when a text has other letters, and how a text is cut. */
import assert from 'node:assert/strict';
import { readFile } from 'node:fs/promises';
import { test } from 'node:test';
import { DisplayKit } from '../Kit/displays.js';
import { FACE, PHOSPHOR, TONE } from '../Kit/values.js';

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
