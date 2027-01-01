/** @file The letters a display has no pattern for, drawn by the browser. `LWHostLetters.m` does the same with the letters of the apps. */

/** The letters of the system in the weight the apps use. */
const FONT = size => `500 ${size}px system-ui, -apple-system, sans-serif`;

/** How far a letter may reach beyond the rows of its line without being made smaller. Only a faint edge gets lost. */
const EXCESS = 0.6;

/** How much each color of a pictogram adds to its brightness, as ITU-R BT.601 weighs them. */
const RED = 0.299, GREEN = 0.587, BLUE = 0.114;

/** The strongest value of a color. */
const FULL = 255;

/** The numbers of a pixel in an `ImageData`. */
const CHANNELS = 4;

/** Draws letters into a grid of dots. */
export class BrowserLetters {
  #canvas;
  #segmenter = globalThis.Intl?.Segmenter && new Intl.Segmenter(undefined, { granularity: 'grapheme' });

  /** @param {HTMLCanvasElement|OffscreenCanvas} canvas a canvas for its own use, whose size it changes */
  constructor(canvas) {
    this.#canvas = canvas;
  }

  /**
   * A line of letters, as in `ui_letters_line`.
   * @typedef {{text: string, fromRight: boolean, name: boolean, size: number, rows: number, baseline: number}} Line
   * @property {boolean} fromRight true for a text that is read from the right
   * @property {boolean} name true for the letters of a large name
   */

  /**
   * The width a text needs, with the places at which it is drawn.
   * @param {Line} line
   */
  #place(line) {
    const { ink, font } = this.#sized(line), { name, rows, baseline } = line;
    // Letters stand on the line of the patterns. Those that reach too far up go down as far as they fit.
    const above = Math.ceil(ink.actualBoundingBoxAscent - EXCESS), below = Math.ceil(ink.actualBoundingBoxDescent - EXCESS);
    const base = Math.min(Math.max(baseline, above), rows - Math.max(below, 0));
    // Marks of some scripts reach beyond the width of their letters. The space a large font keeps before its first letter would move
    // a name off the line of the text below.
    const first = -ink.actualBoundingBoxLeft;
    const left = name ? -Math.round(first) : Math.max(Math.ceil(-first), 0);
    return { font, left, base, needed: Math.max(left + Math.ceil(Math.max(ink.width, ink.actualBoundingBoxRight)), 1) };
  }

  /** Measures a text. Letters that are too tall for the grid become smaller. */
  #sized({ text, fromRight, size, rows }) {
    const plain = this.#context(FONT(size), fromRight).measureText(text), height = plain.actualBoundingBoxAscent + plain.actualBoundingBoxDescent;
    if (!(height > rows + EXCESS)) return { ink: plain, font: FONT(size) };
    const font = FONT(size * (rows + EXCESS) / height);
    return { ink: this.#context(font, fromRight).measureText(text), font };
  }

  /** The canvas, ready for a text. Its places count from the left, from wherever the text is read, and not as the page has it. */
  #context(font, fromRight) {
    const context = this.#canvas.getContext('2d', { willReadFrequently: true });
    context.font = font;
    context.direction = fromRight ? 'rtl' : 'ltr';
    context.textAlign = 'left';
    return context;
  }

  /**
   * Draws a line, or only measures it.
   * @param {Line} line
   * @param {number} columns width of the grid in dots
   * @param {?Uint8Array} coverage receives how much of each dot is covered, or `null` to measure
   * @returns {number} the columns the text needs
   */
  draw(line, columns, coverage) {
    const { font, left, base, needed } = this.#place(line);
    if (!coverage || columns !== needed) return needed;
    const canvas = this.#canvas;
    // A canvas forgets everything with its size.
    canvas.width = columns;
    canvas.height = line.rows;
    const context = this.#context(font, line.fromRight);
    context.fillStyle = '#fff';
    context.fillText(line.text, left, base);
    const { data } = context.getImageData(0, 0, columns, line.rows);
    // A pictogram has colors, and its brightness is what counts.
    for (let dot = 0; dot < coverage.length; dot++) {
      const [red, green, blue, alpha] = data.subarray(dot * CHANNELS, (dot + 1) * CHANNELS);
      coverage[dot] = Math.round((RED * red + GREEN * green + BLUE * blue) * alpha / FULL);
    }
    return needed;
  }

  /**
   * The beginning of a text that fits together with an ellipsis. It ends behind a whole letter, and the last one is always left out.
   * @param {Omit<Line, 'name' | 'baseline'>} line
   * @param {number} columns the room in dots
   * @returns {string} the beginning, empty when nothing fits
   */
  fit(line, columns) {
    const context = this.#context(this.#sized(line).font, line.fromRight);
    const letters = this.#segmenter ? Array.from(this.#segmenter.segment(line.text), ({ segment }) => segment) : [...line.text];
    const room = columns - context.measureText('…').width;
    let most = letters.length - 1;
    while (most > 0 && context.measureText(letters.slice(0, most).join('')).width > room) most--;
    return letters.slice(0, Math.max(0, most)).join('');
  }
}
