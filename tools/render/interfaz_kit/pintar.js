// Rasterises the interface kit (tools/render/interfaz_kit.py): each SVG to a transparent PNG at its scale, and each
// plate (HTML) to a PNG of its full height. Chromium of Playwright; run by interfaz_kit.py with NODE_PATH set.
//   node tools/render/interfaz_kit/pintar.js trabajos.json
const fs = require('fs');
const { chromium } = require('playwright');

(async () => {
  const jobs = JSON.parse(fs.readFileSync(process.argv[2], 'utf8'));
  const browser = await chromium.launch();
  const contexts = {};
  async function pageFor(scale) {
    if (!contexts[scale]) contexts[scale] = await browser.newContext({ deviceScaleFactor: scale });
    return contexts[scale].newPage();
  }
  let errors = 0;
  for (const j of jobs) {
    const page = await pageFor(j.scale);
    page.on('pageerror', (e) => { console.error('pageerror', j.out, e.message); errors++; });
    if (j.svg) {
      await page.setViewportSize({ width: j.w, height: j.h });
      await page.goto('file://' + j.svg);
      await page.screenshot({ path: j.out, omitBackground: true, clip: { x: 0, y: 0, width: j.w, height: j.h } });
    } else {
      await page.setViewportSize({ width: j.w, height: 900 });
      await page.goto('file://' + j.html);
      await page.evaluate(() => document.fonts.ready);
      await page.waitForFunction(() => [...document.images].every((i) => i.complete));
      await page.waitForTimeout(150);
      await page.screenshot({ path: j.out, fullPage: true });
    }
    await page.close();
  }
  await browser.close();
  if (errors) process.exit(1);
  console.log(`${jobs.length} imágenes`);
})();
