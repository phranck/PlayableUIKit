/** @file Values of PlayableUIKit. Scripts/build-web.sh writes this file from the headers of the kit. */
/** The version of the kit. */
export const VERSION = '0.1.2';
/** Bundled files in the order of `book_asset`. */
export const ASSETS = Object.freeze([
  'source-serif.ttf',
  'gelasio.ttf',
  'baskervville.ttf',
  'vollkorn.ttf',
  'garamond.ttf',
  'lora.ttf',
  'playfair.ttf',
  'inter.ttf',
  'figtree.ttf',
  'jost.ttf',
  'cabin.ttf',
  'ysabeau.ttf',
  'arimo.ttf',
  'nunito.ttf',
  'rounded.ttf',
  'jetbrains-mono.ttf',
  'bitter.ttf',
  'courier-prime.ttf',
  'initial-serif.ttf',
  'initial-sans.ttf',
  'text.ttf',
  'text-more.ttf',
  'han.ttf',
  'hangul.ttf',
  'italic.ttf',
  'fat-slab.ttf',
  'poppins.ttf',
  'archivo-black.ttf',
  'barlow-bold.ttf',
  'barlow-medium.ttf',
  'humanist.ttf',
  'heavy-round.ttf',
  'narrow.ttf',
  'bebas.ttf',
  'pixel.ttf',
  'bangers.ttf',
  'fjalla.ttf',
  'chunky.ttf',
  'asap-bold.ttf',
  'archivo-narrow.ttf',
  'afacad-heavy.ttf',
  'montserrat.ttf',
  'hanuman.ttf',
  'red-hat.ttf',
  'barlow-black.ttf',
  'fredoka.ttf',
  'asap-narrow.ttf',
  'google-narrow.ttf',
  'grotesk-narrow.ttf',
  'golos.ttf',
  'clean-sans.ttf',
  'chiron.ttf',
  'titillium.ttf',
  'alegreya-small.ttf',
  'office-sans.ttf',
  'mulish.ttf',
  'square-narrow.ttf',
  'zilla.ttf',
  'barlow-wide.ttf',
  'machine-mono.ttf',
  'old-serif.ttf',
  'finlandica.ttf',
  'luckiest.ttf',
  'barlow-half.ttf',
  'cal.ttf',
  'rasa.ttf',
  'soft-round.ttf',
  'archivo-wide.ttf',
  'exo-italic.ttf',
  'inria.ttf',
  'humanist-heavy.ttf',
  'gothic-slanted.ttf',
  'texturina-italic.ttf',
  'anybody-narrow.ttf',
  'cabin-narrow.ttf',
  'roboto-display.ttf',
  'rubik-one.ttf',
  'anybody.ttf',
  'crimson.ttf',
  'atkinson.ttf',
  'inconsolata.ttf',
  'grotesk-italic.ttf',
  'georama-narrow.ttf',
  'battambang.ttf',
  'anek-wide.ttf',
  'worn-typewriter.ttf',
  'comic.ttf',
  'style-script.ttf',
  'retro-script.ttf',
  'carattere.ttf',
  'ribbon-script.ttf',
  'great-vibes.ttf',
  'pacifico.ttf',
  'bold-script.ttf',
  'caveat.ttf',
  'lively-script.ttf',
  'brush-script.ttf',
  'edge-top.png',
  'edge-bottom.png',
  'wear-top.png',
  'wear-bottom.png',
]);
/** Place in `ASSETS` of the first font that most books do not need. */
export const RARE_FROM = 22;
/** Place in `ASSETS` behind the last one of them. */
export const RARE_TO = 97;
/** Least pixels per point. */
export const COARSEST = 0.5;
/** Most pixels per point. */
export const FINEST = 4;
/** Bytes of a pixel. */
export const PIXEL_BYTES = 4;
/** Highest number of a binding. The kit itself knows which of them are free. */
export const BINDINGS = 42;
/** Highest number of a title font. */
export const TITLE_FONTS = 91;
/** The most pieces of a title. */
export const TITLE_PARTS = 24;
/** Where the fields of a `book_part` begin, in numbers. */
export const PART = Object.freeze({ text: 0, font: 1, color: 2 });
/** How many numbers it has. */
export const PART_NUMBERS = 3;
/** Length of a permanent ID with its closing zero. */
export const ID_BYTES = 37;
/** Number of frames of the motion of a book. */
export const FRAMES = 49;
/** Duration of that motion in milliseconds. */
export const MOTION_MS = 820;
/** Distance of the eye from it in points. */
export const PERSPECTIVE = 1900;
/** Over how many points a description that goes on fades at its edge. */
export const FADE = 14;
/** Values of `book_button_state`. */
export const BUTTON = Object.freeze({ idle: 0, over: 1, down: 2 });
/** Where the fields of a `book_layout` begin, in numbers. */
export const LAYOUT = Object.freeze({ text: 0, textHeight: 4, actions: 5, centered: 9, close: 10, sheet: 14, small: 18 });
/** How many numbers it has. */
export const LAYOUT_NUMBERS = 19;
/** Where the fields of a `book_frame` begin, in numbers. */
export const FRAME = Object.freeze({ x: 0, y: 1, z: 2, scaleY: 3, angle: 4, shadeFront: 5, shadeSpine: 6, castOpacity: 7, castX: 8, castScale: 9 });
/** How many numbers it has. */
export const FRAME_NUMBERS = 10;
/** How many numbers a `book_button` has. It begins with its rectangle. */
export const BUTTON_NUMBERS = 7;
/** Values of `display_phosphor`, the colors of a display. */
export const PHOSPHOR = Object.freeze({ blue: 0, white: 1, amber: 2 });
/** Values of `display_tone`, from an unlit dot to the brightest. */
export const TONE = Object.freeze({ ghost: 0, faint: 1, dim: 2, normal: 3, bright: 4, peak: 5 });
/** Values of `display_face`, the letterings of a display. */
export const FACE = Object.freeze({ small: 0, name: 1, number: 2, tiny: 3 });
/** Values of `display_alignment`. */
export const ALIGNMENT = Object.freeze({ left: 0, center: 1, right: 2 });
/** Where the fields of a `display_run` begin, in numbers. */
export const RUN = Object.freeze({ start: 0, steps: 1, forward: 2 });
/** How many numbers it has. */
export const RUN_NUMBERS = 3;
/** Points from one dot of a display to the next. */
export const DOT_PITCH = 2;
/** Points of glass between the edge of a display and its first dot. */
export const DISPLAY_PAD = 5;
/** Radius of the corners of a display in points. */
export const DISPLAY_CORNER = 6;
/** The most bands of an analyzer. */
export const MOST_BANDS = 48;
/** Values of `display_style`, how an analyzer shows the sound. */
export const STYLE = Object.freeze({ fromFloor: 0, fromMiddle: 1, oscilloscope: 2, waterfall: 3 });
/** The samples an analyzer reads at once. */
export const HEARD_SAMPLES = 2048;
