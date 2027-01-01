/**
 * @file Checks that the renderer computes the same pixels in the browser as in the app.
 *
 * The expected checksums are read from the tests of the kit, so there is only one recording.
 */
import assert from 'node:assert/strict';
import { readFile } from 'node:fs/promises';
import { test } from 'node:test';
import { FRAME } from '../Kit/values.js';
import { CHECKSUM_START, loadRenderer } from './support.js';

const RECORDING = new URL('../../Tests/KitTests/recording.h', import.meta.url);
const LARGE = { spine: 58, front: 403, height: 560 };
const SMALL = { spine: 24, front: 180, height: 250 };

/** Rows of one table of the recording: the numbers in front, then two checksums. */
const recorded = (source, table) => {
  const body = source.split(`${table}[`)[1].split('};')[0];
  return [...body.matchAll(/\{(?:(\d+), )?0x([0-9A-F]{16}), 0x([0-9A-F]{16})\}/g)].map(([, number, a, b]) => (number ? [Number(number), a, b] : [a, b]));
};

/** The book of the recording. */
const book = binding => ({
  id: '917393e3-1b1e-5cef-ace4-edaa54e1f810',
  title: 'Kunst der Unvernunft',
  text: 'Hier steht, worum es in diesem Podcast geht. Jede Woche erscheint eine neue Folge.',
  ground: 0x7B8D53,
  ink: 0xFFFFFF,
  binding,
  wear: 37,
});

/** A cover with a different color at every place, premultiplied BGRA. */
const cover = side => {
  const pixels = new Uint8Array(side * side * 4);
  for (let y = 0, at = 0; y < side; y++) {
    for (let x = 0; x < side; x++, at += 4) {
      pixels[at] = Math.floor(x * 255 / side);
      pixels[at + 1] = Math.floor(y * 255 / side);
      pixels[at + 2] = (Math.floor(x / 20) + Math.floor(y / 20)) % 2 * 200;
      pixels[at + 3] = 255;
    }
  }
  return { width: side, height: side, pixels };
};

/** FNV-1a with 64 bits over all pictures. The number is kept in two halves, because a BigInt per byte takes minutes. */
const checksum = pictures => {
  let high = Number(CHECKSUM_START >> 32n), low = Number(BigInt.asUintN(32, CHECKSUM_START));
  for (const { pixels } of pictures) {
    for (const byte of pixels) {
      low = (low ^ byte) >>> 0;
      // The prime is 2^40 + 0x1B3
      const product = low * 0x1B3;
      high = (Math.imul(high, 0x1B3) + Math.floor(product / 0x100000000) + (low << 8)) >>> 0;
      low = product >>> 0;
    }
  }
  return [high, low].map(half => half.toString(16).padStart(8, '0')).join('').toUpperCase();
};

/** Checksum over spine, front and description. */
const checksumOf = (renderer, info, { spine, front, height }) => {
  const painted = renderer.paintFront(info, { width: front, height, scale: 2 });
  const pictures = [renderer.paintSpine(info, { width: spine, height, scale: 2 }), painted.picture];
  return checksum(painted.text ? [...pictures, painted.text] : pictures);
};

const renderer = await loadRenderer({ raw: true });
const source = await readFile(RECORDING, 'utf8');
renderer.useCover(cover(300));

test('every title font consists of the recorded pixels', () => {
  const [, table] = source.split('RECORDED_TITLE_FONTS[]'), expected = [...table.split('};')[0].matchAll(/0x([0-9A-F]{16})/g)].map(([, sum]) => sum);
  assert.equal(expected.length, 91);
  const painted = expected.map((_, i) => checksum([renderer.paintSpine({ ...book(8), ground: 0x10222E, titleFont: i + 1 }, { width: 58, height: 560, scale: 2 })]));
  assert.deepEqual(painted, expected);
});

test('the pieces of a title replace its one font', () => {
  const size = { width: LARGE.spine, height: LARGE.height, scale: 1 }, title = book(8).title;
  const spine = more => checksum([renderer.paintSpine({ ...book(8), ground: 0x10222E, ...more }, size)]);
  const piece = (text, font, color = 0xFFFFFF) => ({ text, font, color });
  assert.equal(spine({ titleParts: [piece(title, 28)] }), spine({ titleFont: 28 }), 'one piece is the title in its font');
  assert.equal(spine({ titleParts: [] }), spine({}));
  const looks = [[piece(title, 28)], [piece(title, 28, 0xFFD000)], [piece('Kunst der ', 28), piece('Unvernunft', 18)], [piece(title.toUpperCase(), 18)]].map(titleParts => spine({ titleParts }));
  assert.equal(new Set(looks).size, looks.length, 'font, color, pieces and case all show');
});

test('every binding consists of the recorded pixels', () => {
  const expected = recorded(source, 'RECORDED_BINDINGS');
  assert.equal(expected.length, 33);
  const painted = expected.map(([binding]) => [binding, ...[LARGE, SMALL].map(size => checksumOf(renderer, book(binding), size))]);
  assert.deepEqual(painted, expected);
});

test('a shared shelf that names a binding that is gone opens with the one of the identifier', () => {
  const size = { width: LARGE.spine, height: LARGE.height, scale: 1 };
  const spine = binding => checksum([renderer.paintSpine(book(binding), size)]);
  const own = spine(0);
  for (const gone of [9, 14, 17, 18, 28, 30, 31, 35, 37]) assert.equal(spine(gone), own, `binding ${gone}`);
});

test('a book moves through the recorded frames', () => {
  const [, expected] = source.match(/RECORDED_MOTION = 0x([0-9A-F]{16})/);
  const fields = Object.keys(FRAME).sort((one, other) => FRAME[one] - FRAME[other]);
  const frames = renderer.motion({ x: 40, y: 20, width: 58, height: 560 }, { x: 300, y: 60, width: 403, height: 560 }, 1.02);
  const numbers = Float32Array.from(frames.flatMap(frame => fields.map(field => frame[field])));
  assert.equal(checksum([{ pixels: new Uint8Array(numbers.buffer) }]), expected);
});

test('every front consists of the recorded pixels', () => {
  const expected = recorded(source, 'RECORDED_FRONTS');
  assert.equal(expected.length, 6);
  const painted = expected.map((_, front) => {
    const info = book(0);
    let number = 0;
    do info.id = renderer.permanentId(`podcast.example/${number++}/feed`); while (renderer.frontOf(info) !== front);
    return [info, { ...info, ground: 0xF3ECDA, ink: 0x1A1712 }].map(one => checksumOf(renderer, one, LARGE));
  });
  assert.deepEqual(painted, expected);
});
