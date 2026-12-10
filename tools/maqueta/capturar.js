// Renders the mock-up views to images with the pre-installed Chromium.
//   node tools/maqueta/capturar.js <served-folder-url> <output-folder>
// The folder must serve maqueta.html, three.module.js, heightmap.json and the
// gente_*.json exports (see tools/maqueta/README.md).
const { chromium } = require("playwright");
const path = require("path");

(async () => {
  const [base, out] = process.argv.slice(2);
  const browser = await chromium.launch({ args: ["--use-gl=angle", "--use-angle=swiftshader", "--enable-unsafe-swiftshader"] });
  const page = await browser.newPage({ viewport: { width: 1600, height: 900 }, deviceScaleFactor: 1 });
  page.on("console", m => { if (m.type() === "error") console.error("console:", m.text()); });
  page.on("pageerror", e => console.error("pageerror:", e.message));
  for (const vista of ["llegada", "decadas", "persona"]) {
    await page.goto(`${base}/maqueta.html?vista=${vista}`);
    await page.waitForFunction(() => document.title === "ready", null, { timeout: 180000 });
    const file = path.join(out, `castrolandin-${vista}.jpg`);
    await page.screenshot({ path: file, type: "jpeg", quality: 88 });
    console.log("saved", file);
  }
  await browser.close();
})();
