// Captures of the three visual directions (docs/maquetas/menus/direcciones.html) at 1600x900:
//   python3 tools/render/direcciones.py && node tools/render/direcciones/capturas.js
const path = require('path');
const { chromium } = require(require.resolve('playwright', { paths: [path.join(__dirname, '..', 'maqueta_menus')] }));
const fs = require('fs');

const root = path.resolve(__dirname, '..', '..', '..');
const url = 'file://' + path.join(root, 'docs', 'maquetas', 'menus', 'direcciones.html');
const out = path.join(root, 'docs', 'capturas', 'direcciones');
const shots = [['a-gestor', 'a-g'], ['a-tu', 'a-t'], ['b-gestor', 'b-g'], ['b-tu', 'b-t'], ['c-gestor', 'c-g'], ['c-tu', 'c-t']];

(async () => {
  fs.mkdirSync(out, { recursive: true });
  const browser = await chromium.launch();
  const page = await (await browser.newContext({ viewport: { width: 1600, height: 900 } })).newPage();
  for (const [name, hash] of shots) {
    await page.goto(url + '#' + hash + '&cap=1');
    await page.reload();
    await page.waitForLoadState('load');
    await page.waitForTimeout(1400);   // the entrance animations
    await page.screenshot({ path: path.join(out, name + '.jpg'), type: 'jpeg', quality: 86 });
    console.log(name);
  }
  await browser.close();
})();
