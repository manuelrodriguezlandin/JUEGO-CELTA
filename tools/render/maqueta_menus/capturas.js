// Screenshots of the menu mock-up (v5) (docs/maquetas/menus/index.html) for the director and for
// Iria's review: 1600x900 at deviceScaleFactor 2, into docs/capturas/maqueta-menus/.
//   python3 tools/render/maqueta_menus.py && node tools/render/maqueta_menus/capturas.js
//   SOLO=07,32,101 node tools/render/maqueta_menus/capturas.js   (only the shots with those numbers)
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
  // v3 (decision 0042): new and remade screens
  ['24-tutorial', 'S20'],
  ['25-capas-entera', 'S8&z=1'],
  ['26-capas-sin-techos', 'S8&z=2'],
  ['27-capas-sin-paredes', 'S8&z=3'],
  ['28-rueda-hablar', 'S9&w=h'],
  ['29-dialogo', 'S9&dlg=1'],
  ['30-dialogo-apoyo', 'S9&dlg=2'],
  ['31-dialogo-tonos', 'S9&dlg=3'],
  ['32-tu-cuadricula', 'S9&tu=1&inv=a'],
  ['33-tu-lista', 'S9&tu=1&inv=b'],
  ['34-mapa-de-la-persona', 'S9&mapa=1'],
  ['35-pregunta-15-marcos', 'Q15'],
  ['36-iconos', 'ICO'],
  ['37-iconos-sin-palabras', 'ICO&nw=1'],
  // v4 (decision 0044, menus.md §21): the «Tú» figure turned and its parts lit, and a calmer manager
  ['38-tu-espalda', 'S9&tu=1&inv=a&giro=1'],
  ['39-tu-resalta-brezo', 'S9&tu=1&inv=b&lit=brezo'],
  ['40-gestor-sin-movimiento', 'S8&mov=0'],
  // v5 (ADR 0051, menus.md §22): cine limpio para jugar, cuaderno pintado para «Tú», el códice y la crónica
  ['41-tu-transicion-papel', 'S9&tu=1&inv=a&trans=1'],
  ['42-codice-fundacion', 'S14&e=fundacion'],
  ['43-cronica', 'S8&o=R'],
  // v5b (0052 §7, modos-de-juego.md §3): sin teclas, Controles, elegir modo y después persona
  ['44-como-quieres-jugar', 'S21'],
  ['45-como-quieres-jugar-una-vida', 'S21&hv5=%23S21%20.mode%3Anth-child(3)'],
  ['46-quien-eres', 'S5&hv5=%23S5%20.pcard'],
  ['47-quien-eres-todos', 'S5&todos=1'],
  ['48-controles', 'S10a&h=1'],
  // v5c (0052 §8, modos-de-juego.md §7.5, §7.6, §9): la comarca con niebla, caza y pesca, zonas y explorar
  ['49-comarca', 'S22'],
  ['50-comarca-caza', 'S22&capa=caza'],
  ['51-comarca-explorar', 'S22&explorar=1'],
  // v5d (0054 §7): el menú de la persona con iconos (saquito, cinco caras, árbol, diario)
  ['52-tu-animo', 'S9&tu=sientes'],
  ['53-tu-lo-que-sabes', 'S9&tu=sabes'],
  ['54-tu-hoy', 'S9&tu=hoy'],
  // v5d (0054 §6): la comarca ilustrada a mano, y al acercarse
  ['55-comarca-cerca', 'S22&zoom=1'],
  // v5e (17-12): personalizar al estilo nuevo (inicio, S2-S4, pausa y Q15 rehechos en sus números)
  ['56-personalizar', 'S6'],
  ['57-zonas', 'S22&zoom=1&zv=1'],
  // v5g (0054 §6): la escala grande, el Noroeste entero en el año 1
  ['58-noroeste', 'S22&escala=noroeste'],
  // v6 (0060): prestigio y rango en la cabecera, un pleito con «Zanjar · precio», el «no» de un encargo, los vecinos y un robo por momentos
  ['59-pleito', 'S8&cf=1'],
  ['60-pleito-zanjar', 'S8&cf=z'],
  ['61-pleito-sin-prestigio', 'S8&cf=pobre'],
  ['62-encargo-no', 'S8&no=1'],
  ['63-vecinos', 'S22&vec=1&vf=meira'],
  ['64-vecinos-castrovite', 'S22&vec=1&vf=castrovite'],
  ['65-robo-aviso', 'S8&rb=1'],
  ['66-robo-rastro', 'S8&rb=2'],
  ['67-robo-encuentro', 'S8&rb=3'],
  ['68-robo-cuentas', 'S8&rb=4'],
  // v7 (0064, economia.md §3.4): la despensa, la ficha de casa, el trueque, la mesa de trato y lo de casa en Una vida
  ['69-despensa', 'S8&eco=despensa&tip=1'],
  ['70-despensa-linea', 'S8&eco=celda'],
  ['71-ficha-casa', 'S8&eco=casa'],
  ['72-trueque', 'S8&eco=trueque'],
  ['73-trato-pide', 'S8&eco=trato'],
  ['74-trato-ofende', 'S8&eco=trato&tr=ofende'],
  ['75-lo-de-casa', 'S9&eco=casa'],
  // P687, P688 (QA 1 del mando): el aro del rango en la cabecera (con su texto al pasar el ratón) y el cierre de la estación
  ['76-rango', 'S8&tip=rango'],
  ['77-cierre-estacion', 'S8&ci=1'],
  // v8 (0063 §16, etapa 4 de C1): la postura, la partida tras un robo, el encuentro, el choque y las heridas
  ['78-atentos-postura', 'S8&e4=postura'],
  ['79-atentos-sola', 'S8&e4=sola'],
  ['80-robo-aviso-noche', 'S8&e4=aviso'],
  ['81-robo-al-alba', 'S8&e4=alba'],
  ['82-partida', 'S8&e4=partida'],
  ['83-encuentro', 'S8&e4=encuentro'],
  ['84-choque', 'S8&e4=choque'],
  ['85-heridas', 'S8&e4=heridas'],
  ['86-lo-que-vino-despues', 'S8&e4=despues'],
  ['87-murio-de-camino', 'S8&e4=muerte'],
  ['88-si-no-dices-nada', 'S8&e4=decide'],
  // v9 (0063 §18, P800, P806–P809): la gente con sus marcas, un roce en el parte, el corte de Una vida, las cuentas y la escalera;
  // y las charlas con tema de M2 (conversacion.md §13.3): un pleito entre casas (10a), lo que nadie ha denunciado (7h) y la matanza corta (1k)
  ['89-gente-marcas', 'S8&x9=gente'],
  ['90-parte-roce', 'S8&x9=parte'],
  ['91-vida-apartan-tu-casa', 'S9&x9=apartada'],
  ['92-cuentas-pruebas', 'S8&x9=cuentas'],
  ['93-escalera-se-van', 'S8&x9=escalera'],
  ['94-charla-entre-casas', 'S9&ch=pleito'],
  ['95-charla-en-confianza', 'S9&ch=sembrado'],
  ['96-charla-matanza', 'S9&ch=matanza'],
  // v10 (0068, monumentos.md §2.1, §10): las siete señales de los antiguos en la lámina de los vecinos, con la nota de Novedades;
  // la ficha de una conocida, de una de oídas, la piedra larga del sur ya conocida (en el borde) y su página del códice
  ['97-senales', 'S22&vec=1&nov=1'],
  ['98-senal-pena-circulos', 'S22&vec=1&sf=circulos'],
  ['99-senal-monticulos-alto', 'S22&vec=1&sf=alto'],
  ['100-senal-laguna', 'S22&vec=1&sf=laguna'],
  ['101-senal-piedra-larga', 'S22&vec=1&sf=piedra'],
  ['102-senal-monticulos-ciervos', 'S22&vec=1&sf=ciervos_m'],
  ['103-codice-antiguos', 'S14&e=antiguos'],
  // v12 (0072, 2nd round): three frames for the start plate (the default is a) and the map's layers
  ['104-marco-a-dintel', 'S1&marco=a'],
  ['105-marco-b-lamina', 'S1&marco=b'],
  ['106-marco-c-torques', 'S1&marco=c'],
  // v13 (0072, 3rd round): three ways for the start plate with no frame (the default is 1), and the pause and settings with it
  ['110-portada-1-a-sangre', 'S1&portada=1'],
  ['111-portada-2-aguada', 'S1&portada=2'],
  ['112-portada-3-tinta-a-color', 'S1&portada=3'],
  ['113-pausa-por-defecto', 'S10a'],
  ['114-ajustes-por-defecto', 'S4'],
  ['107-capas-lista', 'S22&capas=1'],
  ['108-capas-quitadas-vecinos', 'S22&vec=1&capas=1,-caminos,-rios,-cuentan,-senales'],
  ['109-capas-solo-terreno', 'S22&capas=-castros,-zonas,-rastros,-cuentan,-leyenda'],
];

(async () => {
  fs.mkdirSync(out, { recursive: true });
  const browser = await chromium.launch();
  const ctx = await browser.newContext({ viewport: { width: 1600, height: 900 }, deviceScaleFactor: 2 });
  const page = await ctx.newPage();
  const solo = (process.env.SOLO || '').split(',').filter(Boolean);
  for (const [name, hash, act] of shots) {
    if (solo.length && !solo.includes(name.split('-')[0])) continue;
    await page.goto(page_url + '#' + hash + '&cap=1');
    await page.reload();
    await page.waitForLoadState('load');
    await page.waitForTimeout(hash.startsWith('S22') ? 1200 : 300);   // the illustrated map: a big image to decode
    if (act) { await act(page); await page.waitForTimeout(200); }
    await page.screenshot({ path: path.join(out, name + '.jpg'), type: 'jpeg', quality: 80 });
    console.log(name);
  }
  await browser.close();
})();
