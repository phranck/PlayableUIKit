/**
 * The public reference and its examples share their sources with the kit.
 * All assets must work behind the site's same-origin content policy.
 */
import { readFileSync } from "node:fs";

const version = process.env.UI_VERSION;
const icon = "Resources/Icon/PNG/PlayableUIKit-192.png";
// The icon base and its high-contrast shade for light backgrounds.
const accentYellow = "#FFCC00";
const darkGold = "#895F00";
if (!version) throw new Error("Missing UI_VERSION");

function article(id, title) {
  const markdown = readFileSync(new URL(`./Articles/${id}.md`, import.meta.url), "utf8")
    .replace(/{{((?:Fader\/)?[a-zA-Z]+[.][a-z]+)}}/g, (_, file) =>
      readFileSync(new URL(`./Wrappers/${file}`, import.meta.url), "utf8").trimEnd());
  return { id, title, position: "before-guide", markdown };
}

function faderArticle(id, language, toolchain) {
  const section = article(`fader-${id}`, `Fader in ${language}`);
  const instructions = readFileSync(new URL("./Articles/fader-run.md", import.meta.url), "utf8");
  section.markdown += "\n" + instructions.replaceAll("{{host}}", id).replace("{{tools}}", toolchain);
  return section;
}

export default {
  site: {
    title: "PlayableUIKit",
    favicon: icon,
    description: `Articles and C reference · Version ${version}`,
    basePath: process.env.DOCS_BASE_PATH || "/",
  },
  theme: {
    defaultMode: "dark",
    fonts: { stylesheets: [] },
    colors: {
      dark: {
        background: "#1f262b", surface: "#2a3238", surfaceAlt: "#39434b",
        text: "#f1f3f4", textMuted: "#ccd3d8", textFaint: "#a4adb4",
        accent: accentYellow, border: "#4d5862", link: accentYellow,
      },
      light: {
        background: "#f1f3f4", surface: "#ffffff", surfaceAlt: "#e5e9ec",
        text: "#1f262b", textMuted: "#39434b", textFaint: "#4d5862",
        accent: darkGold, border: "#ccd3d8", link: darkGold,
      },
    },
  },
  navigation: {
    showHome: false,
    logo: icon,
    homeLabel: "PlayableUIKit",
  },
  sidebar: { title: "Articles & API" },
  customSections: [
    article("first-frame", "Drawing the first frame"),
    article("fader", "Dragging a motor fader"),
    article("motion", "Timing a moving part"),
    article("repaint", "When to repaint"),
    article("host", "Use from a host"),
    article("integration", "Adding the kit"),
    faderArticle("c", "C", "Apple Clang 21.0.0 (C17)"),
    faderArticle("objc", "Objective-C", "Apple Clang 21.0.0 with ARC and Foundation"),
    faderArticle("swift", "Swift", "Apple Swift 6.4 in Swift 6 mode"),
    faderArticle("rust", "Rust", "rustc 1.99.1 and Cargo 1.99.1 (Rust 2024)"),
    article("objective-c", "Objective-C wrapper"),
    article("swift", "Swift wrapper"),
    article("rust", "Rust wrapper"),
    article("modules", "Modules and headers"),
  ],
};
