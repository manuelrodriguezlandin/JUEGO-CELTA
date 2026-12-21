# El relieve del año 1 (300 a. C.) de Castrolandín

Xoán, 19-12-2026. Encargo de Breogán para U1 (`docs/diseno/demo-unreal.md` §12, riesgos R1 y R2 de Iria). **Todo lo de este documento es [RECONSTRUCCIÓN]** salvo lo que se dice medido.

## Qué es

El relieve fino del nivel `Primera` (`game/Content/Terreno/castrolandin_1009.png`, 2 km × 2 km cada 2 m) es el **MDT05 del IGN de hoy**, remuestreado y suavizado (`tools/unreal/heightmap_castrolandin.py`). Trae las defensas acabadas y las pistas de ahora. El relieve del año 1 es ese mismo mapa **con una diferencia encima** (`castrolandin_1009_ano1.png`, 108 KB), que escribe `tools/unreal/relieve_ano1.py` con parámetros a la vista y sin tocar nada más.

- Se genera: `python tools/unreal/relieve_ano1.py` (numpy, el entorno de los renders; unos 40 s). Sale igual cada vez (comprobado con la suma md5).
- Las líneas de carreteras y ríos (`castrolandin_1009_huellas.png`, 26 KB) se bajan una vez con `--bajar-huellas`.
- Por defecto, **sin zanja** (revisión de Iria del 19-12): es el PNG que va a Unreal. Opciones: `--previa DIR` (mapas de antes y después), `--png-completo` (el mapa de alturas entero del año 1, por si se usa como Landscape) y `--zanja` (añade la zanja empezada y su montón, para el comienzo del capítulo 4; escribe los mismos archivos, así que no se sube como año 1).
- Unreal lo elige con `primera.ps1 -Relieve ano1` (ver `docs/tareas-pc.md` §3.9).

## Qué se ha localizado en el MDT05 (medido)

Perfiles desde el centro de la croa cada 10° y la distancia al borde de la croa (`tools/render/planta.py`, trazado sobre la ortofoto PNOA). Medido igual sobre el MDT05 sin suavizar y sobre el mapa de alturas.

| Rasgo | Dónde | Cómo se ve en el MDT05 |
|---|---|---|
| **Hondonada del este**, probablemente el pequeño foso de Ayán (coord. 2002: 51; [RECONSTRUCCIÓN] hasta el LiDAR); lo que sube detrás (cuello natural o contrafoso), sin saber | Rumbos 70–150°, a **26–37 m** del borde de la croa (14–16 m hacia el SE) | Hondonada de 2–3 m en el mapa de alturas (5–7 m bajo la cuerda en el MDT05 sin suavizar) y el terreno vuelve a subir detrás, en el cuello que une el cerro con el este |
| **Parapeto** (7 m de media según Ayán) | Todo el borde salvo el oeste | El MDT05 de 5 m **no lo separa de la ladera**: solo un hombro de 0,5–1 m en el borde norte y noreste. La subida de 7 m es la cara de la croa, y **puede conservar parte del parapeto** (Ayán mide seguramente desde el pie exterior). El relieve del año 1 la deja como está: no se toca hasta tener el LiDAR |
| **Rellano del sur** | Rumbos 140–200°, de 10 a 30 m fuera del borde | Escalón casi llano (237–238 m) donde llegan el acceso de vehículos y el corte moderno de las defensas por el sur: «a pista que accede á croa, cortando o parapeto na cara S» (Ayán coord. 2002: 75; antes, solo fichas divulgativas, `castrolandin.md` §4) |
| **Pista del norte** | De 70 a 90 m al norte, y cruza al noreste del cerro | Viene en la red de transporte del IGN; en el MDT05 suavizado apenas se nota |
| **Carreteras y pistas del recorte** | 3,1 % de las celdas (red de transporte del IGN) | Desmontes y terraplenes de menos de 1 m en el mapa suavizado |
| **Canteras** | Ninguna en el recorte | La ortofoto no enseña ninguna; las manchas peladas del sureste son talas con terrazas forestales, que el MDT05 no resuelve |

## Qué cambia y por qué

| Cambio | Cifras | Por qué | Certeza |
|---|---|---|---|
| **Banda del castro rellenada** con la superficie más suave que casa con el terreno de alrededor (relleno biarmónico: sin bultos y con la misma pendiente en los bordes de la banda) | Norte (330–50°): de 8 m dentro a 24 m fuera del borde. Este (50–150°): hasta 60 m fuera. Sur (150–215°): hasta 40 m. **Oeste sin tocar**. 1,30 ha; 10 400 m³ de relleno y 460 m³ de rebaje; como mucho +3,7 m (la hondonada del este) y −1,0 m (el hombro del noreste) | En el año 1 **no hay recinto**: es la obra del capítulo 4, del año 10 al 20 (`campanas.md` §4.4), y el núcleo no tiene obra de defensa en el año 1. La fecha de las defensas de hoy, [SIN VERIFICAR]. Al oeste el parapeto «desaparece aprovechando la fuerte pendiente» (Ayán coord. 2002: 51): allí la ladera es natural | [RECONSTRUCCIÓN]: el cerro sin obra se supone una ladera continua |
| **Carreteras y pistas suavizadas** del mismo modo, en un pasillo de 8 m a cada lado de la línea del IGN; los ríos quedan fijos | 58 ha de pasillos; cambio medio de 3 cm y como mucho +0,8 / −0,4 m; tope de 3 m (no se ha alcanzado) | R2 de Iria. En el MDT05 suavizado casi no se notan; el paso queda hecho para cuando haya LiDAR | [RECONSTRUCCIÓN] |
| **Solo con `--zanja` (comienzo del capítulo 4, no el año 1): zanja empezada** sobre el trazado del foso de hoy, al este, de través en el cuello (rumbos 84–118°, unos 35 m) | 4 m de boca, 1,6 m de fondo plano, 1,2 m de hondo; los extremos, menos hondos (hasta donde se ha cavado); 108 m³ | Se empieza por el este porque es el único lado sin defensa natural (el cuello) y porque ahí está el foso que se conoce. El año 1 va sin ella: nadie la ha cavado todavía | [RECONSTRUCCIÓN] el sitio y las medidas; [CONSENSO] que **hoy** hay un pequeño foso al este; su fecha, [SIN VERIFICAR] |
| **Solo con `--zanja`: montón de tierra** de la zanja, del lado de la croa, a 4,6 m de su eje | 124 m³ (la tierra suelta ocupa un 15 % más), cresta de 1,1 m, irregular, como echado a cestos | El parapeto se levanta con la tierra de los fosos (`castrolandin.md`, Trazas *(divulgativa)*); la tierra se echa hacia dentro, donde irá el parapeto | [RECONSTRUCCIÓN] |
| **Alto do Castro en su fase 2 (21-12):** fosos y terrazas cavados (`tools/render/alto_castro.py`; `--sin-alto`, el antes) | Tres terrazas al oeste y suroeste (35, 20 y 16 m; cortar y rellenar hasta una plataforma que guarda un tercio de la pendiente); un foso por fuera del parapeto de O a S por el N y el E (al norte, 8 m de boca y 2,3 m de hondo bajo la cuerda de sus bordes; al este, sobre la hondonada del cuello que ya da el MDT05, sin cavar dos veces) y otro al pie del escarpe sur (r = 48–50 m); unos 1 200 m³ de foso | A diferencia de Castrolandín, Alto **ya tiene** sus defensas en el 300 a. C. (`alto-do-castro.md`; `demo-unreal.md` §12.3). El parapeto y las casas son mallas (`alto_juego.py`, `tareas-pc.md` §3.16) | [CONSENSO] el trazado (Cobas y Parcero 2006: 11-12; Parcero en Ayán coord. 2002: 65-66); [RECONSTRUCCIÓN] medidas, sitio exacto y la tercera terraza |
| **Nada a menos de 80 m del borde del recorte** | Los 2 016 vértices del borde salen idénticos | Junta con el anillo de la comarca (`relieve_lejano.py --comprobar --fino`: 0 vértices distintos) | — |

Las alturas de la croa (242,55 m) y del centro de la croa de Alto do Castro no cambian.

## Lo que este relieve no hace (y quién lo lleva)

- **La cara de la croa:** puede conservar parte del parapeto (los 7 m de Ayán no se separan de la ladera en el MDT05). Se deja como está hasta tener el LiDAR, que lo resolverá.
- **Precisión:** el MDT05 de 5 m, suavizado, no ve el parapeto ni los fosos con su forma (`castrolandin.md` §5.1 bis). Con la nube LiDAR del PNOA (`docs/tareas-pc.md` §5) el foso, el parapeto y las pistas se medirían de verdad, y este mismo script los quitaría mejor.
- **La zanja en Unreal (capítulo 4):** la malla tiene un vértice cada 4 m, así que una zanja de 4 m de boca se lee como un bulto con sombra. Para verla abierta, con sus paredes de xabre y la tierra suelta, hace falta una pieza propia (malla o decal) encima del relieve. Es trabajo mío para U1, con el presupuesto de Antía.
- **Coherencia con la vista del año 10–20:** `tools/render/ano1.py --recinto` pone el banco a 1,5 m del borde y la zanja a 5 m, en el arco sureste. Iria da por bueno el trazado medido: cuando rehaga esa vista, el foso va de 26 a 37 m fuera del borde (rumbos 84–118°) y el parapeto, en el borde de la croa. Pendiente.
- **Que haya zanja en el año 1:** no (revisión de Iria del 19-12, abajo). Hecho: sin zanja por defecto, `--zanja` para el capítulo 4.
- **Pie de imagen:** «Castrolandín, 300 a. C. Relieve: MDT05 © IGN, retocado (defensas y pistas de hoy rebajadas donde el MDT05 las distingue: reconstrucción). La cara de la croa puede conservar parte del parapeto; no se toca hasta tener el LiDAR». En pantalla: «(relieve del año 1, reconstrucción)».

## Vistas previas

Rehechas el 19-12 sin zanja.

- `docs/capturas/render/relieve-ano1-mapa.jpg`: relieve local de ±250 m, antes y después.
- `docs/capturas/render/relieve-ano1-inicio.jpg`: desde la cámara del nivel (212 m al noroeste, 40 m de alto, 10,7° hacia abajo). Desde ahí el cambio casi no se ve: está al este, detrás de la croa.
- `docs/capturas/render/relieve-ano1-cerro.jpg`: el cerro desde el noreste, con sol bajo para leer el relieve.

Se hacen con `tools/render/comarca_previa.py --relieve ano1 --res 960x540 --samples 32 --borde-croa` (y `--vistas cerro --sol 120,20 --exposicion -0.9` para la del cerro) y el mapa con `relieve_ano1.py --previa`.

## Fuentes

- MDT05 del IGN (CC BY 4.0), con el WCS de `servicios.idee.es`; red de transporte del IGN (WMS INSPIRE, `TN.RoadTransportNetwork.RoadLink`) y ríos del mapa IGN Base (CC BY 4.0); ortofoto PNOA, solo para mirar (`docs/licencias.md`).
- Ayán Vila, X. (coord.) 2002: 51 *(leído)*: parapeto de unos 7 m salvo al oeste, pequeño foso al este, acceso para vehículos, pista por el norte; y p. 75 *(leída por Iria)*: la pista corta el parapeto por la cara S. Por medio de `docs/historia/castros/castrolandin.md`.
- `docs/historia/04-hierro-castreno/indumentaria-y-aspecto.md` §5.4 (corregido por Iria el 19-12: los montones del año 1 son de la obra de las cabañas) y `campanas.md` §4.4 (el recinto, capítulo 4).

## Revisión de Iria (19-12-2026)

**Veredicto: apto con cambios, sin veto** si el año 1 se genera **sin zanja**. Con la zanja por defecto, no entra en `main` como «Castrolandín en el 300 a. C.».

### La cita de Ayán, comprobada

- **[CONSENSO]** Ayán Vila (coord.) 2002, TAPA 29, **p. 51** (p. 52 del PDF de Digital.CSIC; leída hoy): «varios tramos de parapeto dunhas dimensións medias duns 7 m de altura (excepto no seu vento oeste, no que o parapeto desaparece aproveitando a pronunciada pendente que presenta a orografía do terreo), así como **un pequeno foxo no seu vento leste**». La página es correcta y el oeste sin tocar está bien apoyado.
- **No dice «contrafoso».** Ayán habla de **un** foso pequeño al este. El «contrafoso» es una lectura propia del MDT05 (el terreno que vuelve a subir en el cuello) y puede ser el propio cuello natural. Y que la hondonada medida a 26–37 m del borde, de 5–7 m bajo la cuerda en el MDT05 sin suavizar, sea ese «pequeno foxo» es probable, pero es **[RECONSTRUCCIÓN]** hasta tener el LiDAR.
- **Fuente que faltaba para el sur:** la misma obra, **p. 75** (leída): «a pista que accede á croa, cortando o parapeto na cara S». Apoya, con fuente académica, que el rellano y el corte del sur son modernos y que había parapeto en ese lado. Hasta ahora `castrolandin.md` solo lo tenía de fuentes divulgativas.

### La zanja: decisión

**El año 1 va sin zanja (`--sin-zanja`).** Tengo que corregirme a mí misma: en R1 escribí «zanja abierta con su montón de tierra (**lo que diga la obra del núcleo**)», y el núcleo no tiene ninguna obra de defensa en el año 1 (`data/construccion.json` no trae foso ni parapeto). El recinto es la obra del capítulo 4, del año 10 al 20 (`campanas.md` §4.4). Una zanja de 108 m³ el día en que llega el grupo sería trabajo que nadie ha hecho y que el jugador tiene que hacer después. La frase «defensas a medio hacer» de `indumentaria-y-aspecto.md` §5.4 y §6 era mía y causó la contradicción: ya está corregida (los montones son de la obra de las cabañas).

- **El sitio de la zanja vale para cuando haya obra**: sobre el trazado del foso medido (26–37 m del borde, rumbos 84–118°) mejor que a 5 m del borde como en `ano1.py --recinto`. **[RECONSTRUCCIÓN]** con base: es donde hoy está el foso de Ayán, y en Alto do Castro el foso nuevo del s. IV a. C. es «mayor, más alejado» que el de la fase 1 (`alto-do-castro.md` §3). El sitio exacto, de nuevo, con el LiDAR.
- **Fecha de las defensas:** [SIN VERIFICAR]. Que las levanten los fundadores en sus primeros 20 años es [RECONSTRUCCIÓN] (`campanas.md` §4.0).

### Otros hallazgos

| # | Dónde | Problema | Gravedad | Qué cambiar |
|---|---|---|---|---|
| 1 | Este documento, tabla «Qué se ha localizado», fila 1; pie de `relieve-ano1-mapa.jpg`; tablón | «Foso y contrafoso» atribuido a Ayán, que solo dice «un pequeno foxo» | Media | «Hondonada del este, probablemente el pequeño foso de Ayán (coord. 2002: 51); lo que sube detrás, cuello natural o contrafoso, sin saber» |
| 2 | Tabla «Qué cambia», fila de la zanja | «[CONSENSO] que haya foso al este» mezcla hoy y el 300 a. C. | Media | «[CONSENSO] que hoy hay un pequeño foso al este; su fecha, [SIN VERIFICAR]» |
| 3 | Tabla «Qué se ha localizado», fila del parapeto | Los 7 m de Ayán (seguramente desde el pie exterior) no se separan de la ladera: el relieve del año 1 **conserva** la subida de la cara de la croa, que puede ser en parte parapeto | Media | Decirlo en el documento y en el pie; ningún cambio en el relieve hasta el LiDAR, que lo resolverá |
| 4 | Pie (§«Lo que este relieve no hace») | Habla de «zanja empezada» | Baja | «Castrolandín, 300 a. C. Relieve: MDT05 © IGN, retocado (defensas y pistas de hoy rebajadas donde el MDT05 las distingue: reconstrucción)» |
| 5 | Texto de pantalla `primera_nivel.py` («relieve del año 1, reconstruido») | Vale | — | Nada; si cabe, «relieve del año 1 (reconstrucción)», igual que los pies |
| 6 | `relieve-ano1-cerro.jpg`, `relieve-ano1-mapa.jpg` | Enseñan la zanja como año 1 | Baja | Rehacerlas sin zanja |

### Para Xoán

1. Que `relieve_ano1.py` genere **sin zanja por defecto** y que la zanja quede como opción (`--zanja`) para el comienzo del capítulo 4; el PNG del año 1 que va a Unreal, sin ella.
2. Cambiar los textos de los hallazgos 1, 2, 4 y 6, y añadir el 3 y la cita de la p. 75 para el corte del sur.
3. Cuando se rehaga la vista del año 10–20 (`ano1.py --recinto`), llevar el foso al trazado medido (26–37 m del borde) en vez de a 5 m; el parapeto, en el borde de la croa.
4. Lo demás, bien hecho: el relleno sin bultos, el oeste sin tocar, las pistas suavizadas, el borde idéntico a la comarca y que todo sea repetible.

**Hecho (Xoán, 19-12):** 1, 2 (con los hallazgos 1–4 y 6 y la p. 75) en la rama `claude/relieve-ano-1-sin-zanja`; el texto de pantalla, «relieve del año 1, reconstrucción» (el actor ya lo pone entre paréntesis). Queda el 3, para cuando se rehaga la vista del año 10–20.
