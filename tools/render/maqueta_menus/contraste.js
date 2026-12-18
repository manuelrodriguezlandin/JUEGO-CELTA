// Contrast check of the menu mock-up (docs/maquetas/menus/index.html) against its real background.
// For every visible text and icon of each screenshot of capturas.js it takes the declared colour (with the
// opacity of its ancestors), then hides the text and icons and samples the background pixels under each one
// in a screenshot. The contrast is measured against the worst background pixel at the 95th percentile (the
// lightest for light text, the darkest for dark text): text shadows and halos are not counted, so the result
// is conservative. Thresholds (WCAG 2.x): 4.5:1 for small text, 3:1 for large text (>= 24 px, or >= 18.7 px
// bold) and for icons.
//   python3 tools/render/maqueta_menus.py && node tools/render/maqueta_menus/contraste.js
//   SOLO=07,49 node tools/render/maqueta_menus/contraste.js          (only those shots)
//   TODO=1 node tools/render/maqueta_menus/contraste.js               (list every element, not only failures)
//   PAGINA=otra.html SALIDA=antes.json node tools/render/maqueta_menus/contraste.js   (another build, e.g. the one before a change)
// Writes docs/capturas/maqueta-menus/contraste.json and prints the failures.
const path = require('path');
const fs = require('fs');
const { chromium } = require('playwright');

const root = path.resolve(__dirname, '..', '..', '..');
const page_url = 'file://' + (process.env.PAGINA ? path.resolve(process.env.PAGINA) : path.join(root, 'docs', 'maquetas', 'menus', 'index.html'));
const outdir = path.join(root, 'docs', 'capturas', 'maqueta-menus');

// The shots of capturas.js, read from its source so both lists never drift apart.
const src = fs.readFileSync(path.join(__dirname, 'capturas.js'), 'utf8');
const shots = [...src.matchAll(/\['(\d{2,3}-[a-z0-9-]+)', '([^']+)'(, async)?/g)].map(m => [m[1], m[2], !!m[3]]);

// Runs in the page: tags every visible text run and icon of the active screen and returns their boxes.
function collect() {
  const scr = document.querySelector('#stage');
  const pe = document.createElement('style'); pe.textContent = '#stage *{pointer-events:auto!important}'; document.head.append(pe);
  // On top: the element is what the eye sees at the centre of its box (not covered by an overlay).
  const onTop = (el, r) => { const h = document.elementFromPoint(r.left + r.width / 2, r.top + r.height / 2);
    return h && (h === el || el.contains(h) || h.contains(el)); };
  const stage = document.querySelector('#stage').getBoundingClientRect();
  const out = [];
  const alphaOf = (el) => { let a = 1; for (let e = el; e && e.nodeType === 1; e = e.parentElement) a *= +getComputedStyle(e).opacity; return a; };
  const rgba = (s) => { const m = s.match(/rgba?\(([^)]+)\)/); if (!m) return null; const p = m[1].split(/[ ,/]+/).filter(Boolean).map(Number); return [p[0], p[1], p[2], p.length > 3 ? p[3] : 1]; };
  const visible = (el) => el.checkVisibility({ checkVisibilityCSS: true });
  const inStage = (r) => r.width > 1 && r.height > 1 && r.right > stage.left && r.left < stage.right && r.bottom > stage.top && r.top < stage.bottom;
  let n = 0;
  const walker = document.createTreeWalker(scr, NodeFilter.SHOW_TEXT);
  const seen = new Map();
  for (let t = walker.nextNode(); t; t = walker.nextNode()) {
    if (!t.textContent.trim()) continue;
    const el = t.parentElement;
    if (!el || el.closest('svg,style,script,#helper') || !visible(el)) continue;
    const cs = getComputedStyle(el);
    const col = rgba(cs.webkitTextFillColor && cs.webkitTextFillColor !== cs.color && !/rgba\(0, 0, 0, 0\)/.test(cs.webkitTextFillColor) ? cs.webkitTextFillColor : cs.color);
    if (!col || col[3] === 0 || alphaOf(el) < 0.1) continue;      // hidden on purpose (hover marks, fades)
    const range = document.createRange(); range.selectNodeContents(t);
    const rects = [...range.getClientRects()].filter(inStage).filter(r => onTop(el, r));
    if (!rects.length) continue;
    const x0 = Math.min(...rects.map(r => r.left)), y0 = Math.min(...rects.map(r => r.top));
    const x1 = Math.max(...rects.map(r => r.right)), y1 = Math.max(...rects.map(r => r.bottom));
    const size = parseFloat(cs.fontSize), bold = parseInt(cs.fontWeight) >= 600;
    let id = seen.get(el);
    if (id === undefined) { id = n++; seen.set(el, id); el.setAttribute('data-cprobe', ''); }
    out.push({ id, kind: 'text', text: t.textContent.trim().replace(/\s+/g, ' ').slice(0, 48), cls: (el.className || el.tagName).toString().slice(0, 40),
      color: col, alpha: col[3] * alphaOf(el), big: size >= 24 || (bold && size >= 18.66), size,
      box: [x0 - stage.left, y0 - stage.top, x1 - x0, y1 - y0] });
  }
  for (const sv of scr.querySelectorAll('svg')) {
    if (!sv.querySelector('use') || !visible(sv)) continue;
    const r = sv.getBoundingClientRect();
    if (!inStage(r) || r.width > 64 || r.height > 64 || !onTop(sv, r)) continue;     // icons only, not drawings or maps
    const col = rgba(getComputedStyle(sv).color);
    if (!col || alphaOf(sv) < 0.1) continue;
    sv.setAttribute('data-cprobe', '');
    out.push({ id: n++, kind: 'icon', text: (sv.querySelector('use').getAttribute('href') || '').slice(1), cls: (sv.parentElement.className || '').toString().slice(0, 40),
      color: col, alpha: col[3] * alphaOf(sv), big: true, size: r.height, box: [r.left - stage.left, r.top - stage.top, r.width, r.height] });
  }
  pe.remove();
  return out;
}

const HIDE = `[data-cprobe]{color:transparent!important;-webkit-text-fill-color:transparent!important;text-shadow:none!important;
  text-decoration-color:transparent!important;caret-color:transparent!important}
  svg[data-cprobe]{visibility:hidden!important}
  [data-cprobe]::before,[data-cprobe]::after{text-shadow:none!important}`;

// Runs in a blank page: decodes the screenshot and returns background statistics for each box.
async function sample({ png, items }) {
  const img = new Image(); img.src = 'data:image/png;base64,' + png; await img.decode();
  const c = document.createElement('canvas'); c.width = img.width; c.height = img.height;
  const g = c.getContext('2d'); g.drawImage(img, 0, 0);
  const lin = (v) => { v /= 255; return v <= 0.04045 ? v / 12.92 : Math.pow((v + 0.055) / 1.055, 2.4); };
  const lum = (r, gg, b) => 0.2126 * lin(r) + 0.7152 * lin(gg) + 0.0722 * lin(b);
  return items.map(it => {
    const [x, y, w, h] = it.box.map(Math.round);
    const xx = Math.max(0, x), yy = Math.max(0, y), ww = Math.min(img.width - xx, Math.max(1, w)), hh = Math.min(img.height - yy, Math.max(1, h));
    const d = g.getImageData(xx, yy, ww, hh).data;
    const px = [];
    for (let i = 0; i < d.length; i += 4) px.push([d[i], d[i + 1], d[i + 2]]);
    px.sort((a, b) => lum(...a) - lum(...b));
    const med = px[px.length >> 1];
    const [r, gg, b] = it.color, a = it.alpha;
    const fg = [r * a + med[0] * (1 - a), gg * a + med[1] * (1 - a), b * a + med[2] * (1 - a)];
    const lf = lum(...fg);
    const worst = lf >= lum(...med) ? px[Math.floor(px.length * 0.95)] : px[Math.floor(px.length * 0.05)];
    const lb = lum(...worst);
    const ratio = (Math.max(lf, lb) + 0.05) / (Math.min(lf, lb) + 0.05);
    const lm = lum(...med);
    return { ratio: Math.round(ratio * 100) / 100, median: Math.round(((Math.max(lf, lm) + 0.05) / (Math.min(lf, lm) + 0.05)) * 100) / 100,
      bg: '#' + worst.map(v => v.toString(16).padStart(2, '0')).join('') };
  });
}

(async () => {
  const browser = await chromium.launch();
  const ctx = await browser.newContext({ viewport: { width: 1600, height: 900 }, deviceScaleFactor: 1 });
  const page = await ctx.newPage();
  const blank = await ctx.newPage();
  const solo = (process.env.SOLO || '').split(',').filter(Boolean);
  const all = {};
  let bad = 0;
  for (const [name, hash, act] of shots) {
    if (solo.length && !solo.includes(name.split('-')[0])) continue;
    if (act) { console.log(name, '(skipped: needs a click)'); continue; }
    await page.goto(page_url + '#' + hash + '&cap=1');
    await page.reload();
    await page.waitForLoadState('load');
    await page.waitForTimeout(hash.startsWith('S22') ? 1200 : 400);
    await page.addStyleTag({ content: '*,*::before,*::after{transition:none!important;animation-delay:0s!important;animation-duration:0s!important}' });
    await page.waitForTimeout(60);
    const items = await page.evaluate(collect);
    const tag = await page.addStyleTag({ content: HIDE });
    await page.waitForTimeout(80);
    const png = (await page.screenshot({ type: 'png' })).toString('base64');
    await tag.evaluate(t => t.remove());
    const res = await blank.evaluate(sample, { png, items });
    const rows = items.map((it, i) => ({ ...it, ...res[i], need: it.big ? 3 : 4.5 }));
    // One row per element: the worst of its text runs.
    const by = new Map();
    for (const r of rows) { const k = r.kind + r.id; if (!by.has(k) || by.get(k).ratio > r.ratio) by.set(k, r); }
    const list = [...by.values()];
    all[name] = list.map(r => ({ kind: r.kind, text: r.text, cls: r.cls, size: Math.round(r.size * 10) / 10, ratio: r.ratio, median: r.median, need: r.need, bg: r.bg }));
    const fails = list.filter(r => r.ratio < r.need);
    bad += fails.length;
    console.log(`${name}: ${list.length} elements, ${fails.length} below`);
    for (const r of (process.env.TODO ? list : fails))
      console.log(`   ${r.ratio < r.need ? '!!' : 'ok'} ${r.ratio.toFixed(2)} (median ${r.median.toFixed(2)}, need ${r.need}) ${r.kind} ${r.size.toFixed(0)}px «${r.text}» .${r.cls}`);
  }
  await browser.close();
  const out = process.env.SALIDA ? path.resolve(process.env.SALIDA) : path.join(outdir, solo.length ? 'contraste-parcial.json' : 'contraste.json');
  fs.writeFileSync(out, JSON.stringify(all, null, 1));
  console.log(`${bad} elements below the threshold; ${out}`);
})();
