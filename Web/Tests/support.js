/** @file Loads what the build made, the way the page does it, but from the disk. */
import { readFile } from 'node:fs/promises';
import { BookRenderer } from '../Kit/books.js';
import { ASSETS } from '../Kit/values.js';

const MODULE = new URL('../build/kit.wasm', import.meta.url);
/** Fonts and textures of the app. */
export const RESOURCES = new URL('../../Sources/LWBooks/Assets/', import.meta.url);

/** Where every recorded checksum begins, as the tests of the kit say it. */
export const CHECKSUM_START = BigInt((await readFile(new URL('../../Tests/Sample/checksum.h', import.meta.url), 'utf8')).match(/#define CHECKSUM_START (\d+)U/)[1]);

/**
 * Creates a renderer with all its fonts and textures.
 * @param {object} [options] as in `BookRenderer.create`
 * @returns {Promise<BookRenderer>}
 */
export const loadRenderer = async options => {
  const renderer = await BookRenderer.create(await WebAssembly.compile(await readFile(MODULE)), options);
  await Promise.all(ASSETS.map(async (name, asset) => renderer.load(asset, await readFile(new URL(name, RESOURCES)))));
  return renderer;
};
