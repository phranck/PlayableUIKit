/** @file Checks how the letters of the browser get into a grid of dots. The canvas is invented, because Node.js has none. */
import assert from 'node:assert/strict';
import { test } from 'node:test';
import { BrowserLetters } from '../Kit/letters.js';

/** What the invented font gives each letter, in parts of its size. */
const WIDTH = 0.5, ASCENT = 0.7, DESCENT = 0.2;

/** A line as the kit asks for it. */
const LINE = { text: 'Жук', fromRight: false, name: false, size: 10, rows: 9, baseline: 7 };

/** A canvas that writes down each text it is given, with everything that decides where it lands. Its dots are all half covered. */
const makeCanvas = () => {
  const start = { font: '10px sans-serif', direction: 'inherit', textAlign: 'start' };
  const written = [], measured = [];
  const context = {
    ...start,
    measureText(text) {
      const size = parseFloat(/([\d.]+)px/.exec(this.font)[1]), width = [...text].length * size * WIDTH;
      measured.push({ text, direction: this.direction, textAlign: this.textAlign });
      return { width, actualBoundingBoxLeft: 0, actualBoundingBoxRight: width, actualBoundingBoxAscent: size * ASCENT, actualBoundingBoxDescent: size * DESCENT };
    },
    fillText(text, left, base) {
      written.push({ text, left, base, font: this.font, direction: this.direction, textAlign: this.textAlign });
    },
    getImageData: (left, top, columns, rows) => ({ data: new Uint8ClampedArray(columns * rows * 4).fill(255).map((value, at) => (at % 4 === 3 ? 128 : value)) }),
  };
  return {
    written, measured, context,
    getContext: () => context,
    // A real canvas takes back all settings whenever its size is set.
    set width(columns) { Object.assign(context, start); },
    set height(rows) { Object.assign(context, start); },
  };
};

/** Measures a line and draws it into a grid of that width. */
const draw = line => {
  const canvas = makeCanvas(), letters = new BrowserLetters(canvas), columns = letters.draw(line, 0, null);
  const coverage = new Uint8Array(columns * line.rows);
  assert.equal(letters.draw(line, columns, coverage), columns);
  return { ...canvas, columns, coverage };
};

test('a text lands in its grid, from wherever it is read', () => {
  for (const fromRight of [false, true]) {
    const { written, measured, columns, coverage } = draw({ ...LINE, fromRight }), way = { direction: fromRight ? 'rtl' : 'ltr', textAlign: 'left' };
    assert.equal(columns, 15);
    assert.deepEqual(written, [{ text: 'Жук', left: 0, base: 7, font: '500 10px system-ui, -apple-system, sans-serif', ...way }]);
    assert.ok(measured.every(each => each.direction === way.direction && each.textAlign === way.textAlign));
    assert.ok(coverage.every(covered => covered === 128));
  }
});

test('letters that are too tall become smaller and stay within their rows', () => {
  const { written } = draw({ ...LINE, size: 20 }), size = parseFloat(written[0].font.split(' ')[1]);
  assert.ok(Math.abs(size * (ASCENT + DESCENT) - 9.6) < 0.001);
  assert.equal(written[0].base, 7);
});

test('a grid of another width is only measured', () => {
  const canvas = makeCanvas(), coverage = new Uint8Array(9);
  assert.equal(new BrowserLetters(canvas).draw(LINE, 1, coverage), 15);
  assert.deepEqual([canvas.written, new Set(coverage)], [[], new Set([0])]);
});

test('a text ends behind a whole letter and leaves room for an ellipsis', () => {
  const letters = new BrowserLetters(makeCanvas());
  assert.equal(letters.fit({ ...LINE, text: 'абвгд' }, 20), 'абв');
  assert.equal(letters.fit({ ...LINE, text: 'абвгд' }, 900), 'абвг');
  assert.equal(letters.fit({ ...LINE, text: 'абвгд' }, 3), '');
  // The accent is a character of its own, and still part of its letter. The invented font gives it the width of one.
  assert.equal(letters.fit({ ...LINE, text: 'а\u0301б\u0301в\u0301' }, 20), 'а\u0301');
});
