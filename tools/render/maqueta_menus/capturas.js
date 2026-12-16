// Screenshots of the menu mock-up (docs/maquetas/menus/index.html) for the director and for
// Iria's review: 1600x900 at deviceScaleFactor 2, into docs/capturas/maqueta-menus/.
//   python3 tools/render/maqueta_menus.py && node tools/render/maqueta_menus/capturas.js
const path = require('path');
const fs = require('fs');
const { chromium } = require('playwright');

const root = path.resolve(__dirname, '..', '..', '..');
const page_url = 'file://' + path.join(root, 'docs', 'maquetas', 'menus', 'index.html');
const out = path.join(root, 'docs', 'capturas', 'maqueta-menus');

const shots = [
  ['01-inicio', 'S1'],
  ['02-campanas', 'S2'],
  ['03-ficha-campana', 'S3'],
  ['04-ajustes', 'S4'],
  ['05-quien-eres', 'S5'],
  ['06-estampa', 'S7'],
  ['07-gestor', 'S8'],
  ['08-gestor-limpia', 'S8&d=limpia'],
  ['09-gestor-completa', 'S8&d=completa'],
  ['10-suceso-boutius', 'S8&s=mSuceso'],
  ['11-asamblea-sondeo', 'S8&o=J', async (p) => { await p.click('[data-sondeo="s1"]'); }],
  ['12-castro-casas', 'S8&o=C'],
  ['13-persona', 'S9'],
  ['14-persona-sin-ayudas', 'S9&a=ninguna'],
  ['15-persona-ayudas-completas', 'S9&a=completas'],
  ['16-persona-rueda', 'S9&w=1'],
  ['17-persona-lo-que-sabes', 'S9&f=1'],
  ['18-pausa-gestor', 'S10a'],
  ['19-pausa-persona', 'S10b'],
  ['20-codice-gaita', 'S14&e=gaita'],
  ['21-codice-grano', 'S14&e=grano'],
  ['22-historia', 'S15'],
  ['23-mapa-de-pantallas', 'S1&m=1'],
];

(async () => {
  fs.mkdirSync(out, { recursive: true });
  const browser = await chromium.launch();
  const ctx = await browser.newContext({ viewport: { width: 1600, height: 900 }, deviceScaleFactor: 2 });
  const page = await ctx.newPage();
  for (const [name, hash, act] of shots) {
    await page.goto(page_url + '#' + hash + '&cap=1');
    await page.reload();
    await page.waitForLoadState('load');
    await page.waitForTimeout(300);
    if (act) { await act(page); await page.waitForTimeout(200); }
    await page.screenshot({ path: path.join(out, name + '.jpg'), type: 'jpeg', quality: 80 });
    console.log(name);
  }
  await browser.close();
})();
