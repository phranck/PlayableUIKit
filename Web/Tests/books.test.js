/** @file Checks the books as a page uses them. A podcast has the same book in every browser and in the apps. */
import assert from 'node:assert/strict';
import { readFile } from 'node:fs/promises';
import { test } from 'node:test';
import { BookRenderer } from '../Kit/books.js';
import { ASSETS } from '../Kit/values.js';

/** Fonts and textures of the app. */
const RESOURCES = new URL('../../Sources/LWBooks/Assets/', import.meta.url);

const renderer = await BookRenderer.create(await WebAssembly.compile(await readFile(new URL('../build/kit.wasm', import.meta.url))));

test('every file a page needs is read, and a podcast keeps its permanent ID and its width', async () => {
  await Promise.all(ASSETS.map(async (name, asset) => renderer.load(asset, await readFile(new URL(name, RESOURCES)))));

  // Test vectors from the documentation of the Podcasting 2.0 namespace, tag guid
  assert.equal(renderer.permanentId('podnews.net/rss'), '9b024349-ccf0-5f69-a609-6b82873eab3c');
  assert.equal(renderer.permanentId('https://podnews.net/rss/'), '9b024349-ccf0-5f69-a609-6b82873eab3c');
  assert.equal(renderer.permanentId('https://mp3s.nashownotes.com/pc20rss.xml'), '917393e3-1b1e-5cef-ace4-edaa54e1f810');
  for (const empty of ['', 'https://///']) assert.equal(renderer.permanentId(empty), null);

  // Books that are already on a shelf would change with these numbers
  assert.equal(renderer.widthOf('1'), 49);
  assert.equal(renderer.widthOf('2'), 53);
  assert.equal(renderer.widthOf('917393e3-1b1e-5cef-ace4-edaa54e1f810'), 57);
  assert.equal(renderer.widthOf('9b024349-ccf0-5f69-a609-6b82873eab3c'), 55);
});
