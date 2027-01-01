/** @file The page of the examples: all components of the kit by name, on the metal somebody chooses. */
import { METAL, PLATE_PART } from '../Kit/control-values.js';
import { pageClock } from '../Kit/faces.js';
import { KitModule } from '../Kit/module.js';
import { openFont } from '../Kit/view.js';
import { ExampleSet } from './examples.js';
import { Stage } from './stage.js';

const MODULE = new URL('../build/examples.wasm', import.meta.url);
const FONT = new URL('../../Sources/LWBooks/Assets/inter.ttf', import.meta.url);

/** How far outside of the window an example is drawn already, so nobody sees it appear. */
const AHEAD = '600px';

/** The line across the window that decides which component is the current one: a fifth of its height below the upper edge. */
const READING_LINE = '-20% 0px -80%';

/** The piece of metal that repeats behind the page, in points. */
const GROUND = Object.freeze({ width: 360, height: 180 });

/** @returns {Promise<Uint8Array>} the bytes of a file, or an error that names it */
const load = async url => {
  const answer = await fetch(url);
  if (!answer.ok) throw new Error(`${url.pathname} is missing. Scripts/build-web.sh makes the module.`);
  return new Uint8Array(await answer.arrayBuffer());
};

/**
 * Makes an element.
 * @param {string} tag
 * @param {{className?: string, text?: string}} [options] nothing by default
 * @param {...Node} children what follows the text
 * @returns {HTMLElement}
 */
const create = (tag, { className = '', text = '' } = {}, ...children) => {
  const element = document.createElement(tag);
  Object.assign(element, { className, textContent: text });
  element.append(...children);
  return element;
};

/** The part of an address that names a component. */
const anchorOf = component => component.toLowerCase().replaceAll(/[^a-z0-9]+/g, '-');

/** The navigation. It leads to every component and says which one is in sight. */
class Navigation {
  /** The links to the groups. Each has the address of the first component of its group. */
  #groups = [...document.querySelectorAll('.groups a')];
  #key = document.querySelector('.now');
  #menu = document.querySelector('.menu');
  /** The link to each component in the menu, and the one to its group. */
  #links = new Map();

  /** Starts with an empty menu. */
  constructor() {
    this.#menu.addEventListener('beforetoggle', () => this.#menu.style.setProperty('--menu-left', `${this.#key.getBoundingClientRect().left}px`));
    // A link inside of the page leaves a menu open
    this.#menu.addEventListener('click', ({ target }) => { if (target.closest('a')) this.#menu.hidePopover(); });
  }

  /** Fills the menu with the names of all components, in their order on the page. */
  fill(components) {
    let group;
    this.#menu.replaceChildren();
    for (const component of components) {
      const link = create('a', { text: component }), first = this.#groups.find(({ hash }) => hash === `#${anchorOf(component)}`);
      link.href = `#${anchorOf(component)}`;
      if (first) this.#menu.append(create('b', { text: first.textContent }));
      group = first ?? group;
      this.#links.set(component, { link, group });
      this.#menu.append(link);
    }
    // The title of the page stands above the first one
    this.mark(this.#links.keys().next().value);
  }

  /** Marks a component as the one in sight. */
  mark(component) {
    const { link, group } = this.#links.get(component);
    for (const each of [...this.#groups, ...this.#menu.querySelectorAll('a')]) each.removeAttribute('aria-current');
    for (const each of [link, group]) each?.setAttribute('aria-current', 'location');
    this.#key.querySelector('span').textContent = component;
  }
}

/** Shows the examples of one metal at a time. */
class Page {
  #kit;
  #font;
  #set = null;
  #stages = new Map();
  #scale = Math.max(1, devicePixelRatio);
  #components = document.querySelector('.components');
  #navigation = new Navigation();
  /** The name of the component in each section. */
  #sections = new Map();
  /** The address of the picture of the metal behind the page, empty while there is none. */
  #ground = '';
  #sight = new IntersectionObserver(entries => entries.forEach(({ target, isIntersecting }) => this.#stages.get(target)?.[isIntersecting ? 'begin' : 'rest']()), { rootMargin: AHEAD });
  #place = new IntersectionObserver(entries => {
    const current = entries.find(({ target, isIntersecting }) => isIntersecting && this.#sections.has(target));
    if (current) this.#navigation.mark(this.#sections.get(current.target));
  }, { rootMargin: READING_LINE });

  /**
   * Starts without an example. `show` brings them.
   * @param {KitModule} kit
   * @param {number} font address of the font of every printed word
   */
  constructor(kit, font) {
    this.#kit = kit;
    this.#font = font;
  }

  /** Shows all examples on a metal, a name in `METAL`. The place on the page stays. */
  show(metal) {
    this.#close();
    document.documentElement.dataset.metal = metal;
    this.#set = new ExampleSet(this.#kit, METAL[metal], this.#font);
    this.#paintGround();
    const components = Map.groupBy(this.#set.examples, ({ component }) => component), place = scrollY;
    this.#navigation.fill(components.keys());
    this.#components.replaceChildren(...[...components].map(([component, examples]) => this.#section(component, examples)));
    scrollTo({ top: place, behavior: 'instant' });
  }

  /** Lays the metal of the kit behind the page. It comes from the back of an example that is large enough, and until it is there the page has the plain color. */
  #paintGround() {
    const set = this.#set, example = set.examples.find(({ width, height }) => width >= GROUND.width && height >= GROUND.height);
    if (!example) return;
    example.update(pageClock());
    const { width, height, pixels } = example.layers[0].view.paint(PLATE_PART.metal, this.#scale), canvas = document.createElement('canvas');
    Object.assign(canvas, { width: GROUND.width * this.#scale, height: GROUND.height * this.#scale });
    canvas.getContext('2d').putImageData(new ImageData(pixels, width, height), 0, 0);
    canvas.toBlob(blob => {
      // Another metal can be chosen by now
      if (this.#set !== set) return;
      this.#ground = URL.createObjectURL(blob);
      const { style } = document.documentElement;
      style.setProperty('--grain', `url(${this.#ground})`);
      style.setProperty('--grain-size', `${GROUND.width}px ${GROUND.height}px`);
    });
  }

  #section(component, examples) {
    const cards = create('div', { className: 'cards' }, ...examples.map(example => this.#figure(example)));
    cards.style.setProperty('--widest', `${Math.max(...examples.map(({ width }) => width))}px`);
    const section = create('section', {}, create('h2', { text: component }), cards);
    section.id = anchorOf(component);
    this.#sections.set(section, component);
    this.#place.observe(section);
    return section;
  }

  #figure(example) {
    const stage = new Stage(example, this.#scale);
    this.#stages.set(stage.element, stage);
    this.#sight.observe(stage.element);
    return create('figure', {}, create('figcaption', { text: example.state }), create('div', { className: 'scroller' }, stage.element));
  }

  #close() {
    this.#sight.disconnect();
    this.#place.disconnect();
    for (const stage of this.#stages.values()) stage.close();
    this.#stages.clear();
    this.#sections.clear();
    this.#set?.close();
    document.documentElement.style.removeProperty('--grain');
    URL.revokeObjectURL(this.#ground);
  }
}

/** Starts the kit and shows the metal that is chosen. */
const begin = async () => {
  const [module, font] = await Promise.all([MODULE, FONT].map(load));
  const kit = await KitModule.start(await WebAssembly.compile(module)), page = new Page(kit, openFont(kit, font));
  const form = document.querySelector('form'), show = () => page.show(new FormData(form).get('metal'));
  form.addEventListener('change', show);
  show();
  // The place an address names exists only now
  if (location.hash) document.getElementById(location.hash.slice(1))?.scrollIntoView({ behavior: 'instant' });
};

begin().catch(error => document.querySelector('.components').replaceChildren(create('p', { text: error.message })));
