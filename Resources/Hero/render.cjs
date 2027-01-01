// Run with Node.js, Playwright and Chrome.
const { chromium } = require("playwright");
const { join } = require("node:path");
const { pathToFileURL } = require("node:url");

(async () => {
  const browser = await chromium.launch({ channel: "chrome", headless: true });
  try {
    const page = await browser.newPage({ viewport: { width: 1200, height: 630 } });
    await page.goto(pathToFileURL(join(__dirname, "banner.html")).href);
    await page.evaluate(async () => {
      await document.fonts.ready;
      await document.querySelector("img").decode();
      if (!document.fonts.check("83px Gugi")) throw Error("Gugi did not load");
    });
    await page.screenshot({ path: join(__dirname, "readme-banner.png"), omitBackground: true });
  } finally {
    await browser.close();
  }
})();
