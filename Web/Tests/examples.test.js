/**
 * @file Checks that every component in every state looks the same in the browser as in the app, and that the page can operate it.
 *
 * The expected checksums are read from the tests of the kit, so there is only one recording.
 */
import assert from 'node:assert/strict';
import { readFile } from 'node:fs/promises';
import { test } from 'node:test';
import { ExampleSet } from '../Examples/examples.js';
import { METAL, PRESS, ROLE } from '../Kit/control-values.js';
import { KitModule } from '../Kit/module.js';
import { openFont } from '../Kit/view.js';
import { CHECKSUM_START, RESOURCES } from './support.js';

const MODULE = new URL('../build/examples.wasm', import.meta.url);
const RECORDING = new URL('../../Tests/KitTests/recording.h', import.meta.url);
/** Pixels per point of the recorded pictures. */
const SCALE = 2;

const kit = await KitModule.start(await WebAssembly.compile(await readFile(MODULE)), { raw: true });
const font = openFont(kit, await readFile(new URL('inter.ttf', RESOURCES)));

test('every component in every state consists of the recorded pixels', async () => {
  const table = (await readFile(RECORDING, 'utf8')).split('RECORDED_EXAMPLES[]')[1].split('};')[0];
  const expected = [...table.matchAll(/(0x[0-9A-F]{16}), \/\* (.+) \*\//g)].map(([, sum, name]) => [name, BigInt(sum)]);
  const sums = new Map();
  for (const metal of [METAL.light, METAL.medium, METAL.dark]) {
    const set = new ExampleSet(kit, metal, font);
    for (const example of set.examples) {
      const name = `${example.component}, ${example.state}`;
      example.update(0);
      sums.set(name, example.sum(SCALE, sums.get(name) ?? CHECKSUM_START));
    }
    set.close();
  }
  assert.ok(expected.length > 0);
  assert.deepEqual([...sums], expected);
});

test('an example takes the answer of a press into its state', () => {
  const set = new ExampleSet(kit, METAL.light, font), example = set.examples.find(({ component, state }) => component === 'Block' && state === 'One of several');
  example.update(0);
  const number = example.layers.findIndex(({ view }) => view.parts.some(({ role }) => role === ROLE.choice));
  const choices = () => example.layers[number].view.parts.filter(({ role }) => role === ROLE.choice);
  assert.deepEqual(choices().map(({ value }) => value), [1, 0, 0]);
  assert.equal(example.press(number, PRESS.chosen, { part: choices()[2].name }, 1), true);
  assert.deepEqual(choices().map(({ value }) => value), [0, 0, 1]);
  set.close();
  assert.deepEqual(set.examples, []);
});
