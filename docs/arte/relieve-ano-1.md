# El relieve del año 1 (300 a. C.) de Castrolandín

Xoán, 19-12-2026. Encargo de Breogán para U1 (`docs/diseno/demo-unreal.md` §12, riesgos R1 y R2 de Iria). **Todo lo de este documento es [RECONSTRUCCIÓN]** salvo lo que se dice medido.

## Qué es

El relieve fino del nivel `Primera` (`game/Content/Terreno/castrolandin_1009.png`, 2 km × 2 km cada 2 m) es el **MDT05 del IGN de hoy**, remuestreado y suavizado (`tools/unreal/heightmap_castrolandin.py`). Trae las defensas acabadas y las pistas de ahora. El relieve del año 1 es ese mismo mapa **con una diferencia encima** (`castrolandin_1009_ano1.png`, 108 KB), que escribe `tools/unreal/relieve_ano1.py` con parámetros a la vista y sin tocar nada más.

- Se genera: `python tools/unreal/relieve_ano1.py` (numpy, el entorno de los renders; unos 40 s). Sale igual cada vez (comprobado con la suma md5).
- Las líneas de carreteras y ríos (`castrolandin_1009_huellas.png`, 26 KB) se bajan una vez con `--bajar-huellas`.
- Opciones: `--previa DIR` (mapas de antes y después), `--png-completo` (el mapa de alturas entero del año 1, por si se usa como Landscape) y `--sin-zanja` (quita lo de hoy, sin zanja empezada).
- Unreal lo elige con `primera.ps1 -Relieve ano1` (ver `docs/tareas-pc.md` §3.9).

## Qué se ha localizado en el MDT05 (medido)

Perfiles desde el centro de la croa cada 10° y la distancia al borde de la croa (`tools/render/planta.py`, trazado sobre la ortofoto PNOA). Medido igual sobre el MDT05 sin suavizar y sobre el mapa de alturas.

| Rasgo | Dónde | Cómo se ve en el MDT05 |
|---|---|---|
| **Foso y contrafoso del este** (el «pequeño foso al este» de Ayán coord. 2002: 51) | Rumbos 70–150°, a **26–37 m** del borde de la croa (14–16 m hacia el SE) | Hondonada de 2–3 m en el mapa de alturas (5–7 m bajo la cuerda en el MDT05 sin suavizar) y el terreno vuelve a subir detrás, en el cuello que une el cerro con el este |
| **Parapeto** (7 m de media según Ayán) | Todo el borde salvo el oeste | El MDT05 de 5 m **no lo separa de la ladera**: solo un hombro de 0,5–1 m en el borde norte y noreste. La subida de 7 m es la cara de la croa |
| **Rellano del sur** | Rumbos 140–200°, de 10 a 30 m fuera del borde | Escalón casi llano (237–238 m) donde llegan el acceso de vehículos y el corte moderno de las defensas por el sur (fichas divulgativas, `castrolandin.md` §4) |
| **Pista del norte** | De 70 a 90 m al norte, y cruza al noreste del cerro | Viene en la red de transporte del IGN; en el MDT05 suavizado apenas se nota |
| **Carreteras y pistas del recorte** | 3,1 % de las celdas (red de transporte del IGN) | Desmontes y terraplenes de menos de 1 m en el mapa suavizado |
| **Canteras** | Ninguna en el recorte | La ortofoto no enseña ninguna; las manchas peladas del sureste son talas con terrazas forestales, que el MDT05 no resuelve |

## Qué cambia y por qué

| Cambio | Cifras | Por qué | Certeza |
|---|---|---|---|
| **Banda del castro rellenada** con la superficie más suave que casa con el terreno de alrededor (relleno biarmónico: sin bultos y con la misma pendiente en los bordes de la banda) | Norte (330–50°): de 8 m dentro a 24 m fuera del borde. Este (50–150°): hasta 60 m fuera. Sur (150–215°): hasta 40 m. **Oeste sin tocar**. 1,26 ha; 9 400 m³ de relleno y 460 m³ de rebaje; como mucho +3,7 m (el foso) y −1,0 m (el hombro del noreste) | En el año 1 las defensas están **a medio hacer** (biblia §4.2; `indumentaria-y-aspecto.md` §5.4) y su fecha no se conoce. Al oeste el parapeto «desaparece aprovechando la fuerte pendiente» (Ayán coord. 2002: 51): allí la ladera es natural | [RECONSTRUCCIÓN]: el cerro sin obra se supone una ladera continua |
| **Carreteras y pistas suavizadas** del mismo modo, en un pasillo de 8 m a cada lado de la línea del IGN; los ríos quedan fijos | 58 ha de pasillos; cambio medio de 3 cm y como mucho +0,8 / −0,4 m; tope de 3 m (no se ha alcanzado) | R2 de Iria. En el MDT05 suavizado casi no se notan; el paso queda hecho para cuando haya LiDAR | [RECONSTRUCCIÓN] |
| **Zanja empezada** sobre el trazado del foso de hoy, al este, de través en el cuello (rumbos 84–118°, unos 35 m) | 4 m de boca, 1,6 m de fondo plano, 1,2 m de hondo; los extremos, menos hondos (hasta donde se ha cavado); 108 m³ | Lo que pide Iria en R1: «una zanja abierta con su montón de tierra». Se empieza por el este porque es el único lado sin defensa natural (el cuello) y porque ahí está el foso que se conoce | [RECONSTRUCCIÓN] el sitio y las medidas; [CONSENSO] que haya foso al este |
| **Montón de tierra** de la zanja, del lado de la croa, a 4,6 m de su eje | 124 m³ (la tierra suelta ocupa un 15 % más), cresta de 1,1 m, irregular, como echado a cestos | El parapeto se levanta con la tierra de los fosos (`castrolandin.md`, Trazas *(divulgativa)*); la tierra se echa hacia dentro, donde irá el parapeto | [RECONSTRUCCIÓN] |
| **Nada a menos de 80 m del borde del recorte** | Los 2 016 vértices del borde salen idénticos | Junta con el anillo de la comarca (`relieve_lejano.py --comprobar --fino`: 0 vértices distintos) | — |

Las alturas de la croa (242,55 m) y de Alto do Castro no cambian.

## Lo que este relieve no hace (y quién lo lleva)

- **Precisión:** el MDT05 de 5 m, suavizado, no ve el parapeto ni los fosos con su forma (`castrolandin.md` §5.1 bis). Con la nube LiDAR del PNOA (`docs/tareas-pc.md` §5) el foso, el parapeto y las pistas se medirían de verdad, y este mismo script los quitaría mejor.
- **La zanja en Unreal:** la malla tiene un vértice cada 4 m, así que una zanja de 4 m de boca se lee como un bulto con sombra. Para verla abierta, con sus paredes de xabre y la tierra suelta, hace falta una pieza propia (malla o decal) encima del relieve. Es trabajo mío para U1, con el presupuesto de Antía.
- **Coherencia con el render del año 1:** `tools/render/ano1.py --recinto` pone el banco a 1,5 m del borde y la zanja a 5 m, en el arco sureste. Aquí la zanja va donde el MDT05 enseña el foso, de 26 a 37 m fuera del borde. Si Iria da por buena esta, cambio el render.
- **Que haya zanja en el año 1:** la revisión del 16-12 dejó el año 1 **sin recinto** (es el objetivo del capítulo 4), y R1 pide ahora «zanja abierta con su montón». Lo decide Iria. Si es sin recinto: `--sin-zanja`.
- **Pie de imagen:** «Castrolandín, 300 a. C. Relieve: MDT05 © IGN, retocado (defensas y pistas de hoy quitadas, zanja empezada: reconstrucción)».

## Vistas previas

- `docs/capturas/render/relieve-ano1-mapa.jpg`: relieve local de ±250 m, antes y después.
- `docs/capturas/render/relieve-ano1-inicio.jpg`: desde la cámara del nivel (212 m al noroeste, 40 m de alto, 10,7° hacia abajo). Desde ahí el cambio casi no se ve: está al este, detrás de la croa.
- `docs/capturas/render/relieve-ano1-cerro.jpg`: el cerro desde el noreste, con sol bajo para leer el relieve.

Se hacen con `tools/render/comarca_previa.py --relieve ano1` (y `--vistas cerro --sol 120,20 --exposicion -0.9 --borde-croa` para la del cerro).

## Fuentes

- MDT05 del IGN (CC BY 4.0), con el WCS de `servicios.idee.es`; red de transporte del IGN (WMS INSPIRE, `TN.RoadTransportNetwork.RoadLink`) y ríos del mapa IGN Base (CC BY 4.0); ortofoto PNOA, solo para mirar (`docs/licencias.md`).
- Ayán Vila, X. (coord.) 2002: 51 *(leído)*: parapeto de unos 7 m salvo al oeste, pequeño foso al este, acceso para vehículos, pista por el norte. Por medio de `docs/historia/castros/castrolandin.md`.
- `docs/historia/04-hierro-castreno/indumentaria-y-aspecto.md` §5.4: el año 1, «espacio en obra» con las defensas a medio hacer.
