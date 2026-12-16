# Renders de Castrolandín (Blender + datos del IGN)

Imágenes fotorrealistas del castro hechas en la nube, sin Unreal, para enseñar al director cómo será el juego y comprobar la fidelidad a los datos. **No es el motor del juego**: los gráficos interactivos se harán en Unreal Engine 5 en el PC del director, partiendo de estos mismos datos.

## Qué es dato y qué es reconstrucción

| Elemento | Origen | Certeza |
|---|---|---|
| Relieve | MDT05 (5 m) y MDT25 del IGN, suavizados para quitar el escalonado de metro entero | Dato (relieve actual, ya alterado por la pista, el acceso de vehículos y la extracción de piedra) |
| Forma de la croa (coronación del parapeto) | Digitalizada a mano sobre la ortofoto PNOA y las curvas de nivel del MDT05 | Medida propia sobre el estado actual (± 0,5 m) |
| Planta de las casas excavadas | Zócalos consolidados de hoy en la ortofoto PNOA, cotejados en la disposición general con Parcero-Oubiña et al. 2009, fig. 25 (un plano de hacia 2005) (`planta.py`) | Medida propia (planta); alzados, reconstrucción |
| Casa con atrio y su puerta | Identificación propia con la «casa con atrio» de la divulgación; la puerta se abre al vestíbulo | Reconstrucción |
| Parapeto de tierra (+1,4 m sobre el relieve actual) | «Varios tramos de parapeto» salvo al oeste, donde «desaparece aprovechando la fuerte pendiente» (Ayán coord. 2002: 51); el render no lo pone en el tramo oeste | Reconstrucción |
| Muralla de piedra sobre el parapeto (1,6 m de alto, 1,4 m de grueso) | Solo la divulgación la menciona [SIN VERIFICAR]; Ayán coord. 2002 describe parapeto y foso, no muralla. Altura y grosor sin analogía publicada (en Alto do Castro solo hay un muro de contención interior en el parapeto) | Reconstrucción |
| Foso del este | «Pequeño foso al este» (Ayán coord. 2002: 51). Sección en V según Trazas (divulgativa, «posible»); 5 m de boca y 2 m de fondo por analogía con un foso en U de Punta dos Prados; se cierra en los últimos 9 m de cada extremo (forma de los extremos, sin dato) | Reconstrucción |
| Puerta | Posición desconocida. Se pone donde entra hoy la senda, que es el corte moderno de las defensas (no es indicio de puerta) | Reconstrucción |
| Dos muros paralelos al oeste | Cruzan el borde de la croa; pueden ser un pasillo de acceso, una cata o la musealización | No se dibujan |
| Cubiertas | Cónicas de paja en las casas circulares y a cuatro aguas en el edificio rectangular (`docs/historia/04-hierro-castreno/arquitectura-y-yacimientos.md`; paja de trigo, cebada o junco, sin centeno) | Reconstrucción |
| Piedra | La roca del cerro, comprobada en la hoja MAGNA 152 del IGME (15-12-2026): «granitoide migmatítico», un granito de dos micas gris claro de grano fino a medio con vetas oscuras de biotita. Que las casas se hicieran con ella es lo más probable, pero no está publicado. Color, líquenes y manchas de óxido, a ojo | Dato la roca; reconstrucción el aparejo y el aspecto |
| Vegetación | Taxones de los carbones de Castrolandín (Martín Seijo 2008, por resumen): robledal con avellano; aliso y fresno solo en los fondos de valle, junto al agua; tojo y brezo en las laderas (brezo en el polen de Alto do Castro); campos en las tierras llanas | Reconstrucción |
| Gente | Ropa de lana: los hombres, casi todos con sayo oscuro sobre una túnica corta ceñida, y las mujeres con vestidos largos de colores y a veces manto; todos con el pelo largo (Estrabón III 3, 7, que habla de los montañeses del norte en general, no solo de los galaicos). Colores de tintes vegetales sin identificar; cortes, cinturón, calzado, barbas y trenzas sin fuente (`creatures.py`) | Reconstrucción (el texto de Estrabón es dato; su aplicación a Castrolandín, no) |
| Ganado | Vacas de 1,08 m a la cruz de media, con variación de ±5 % (101–116 cm en los castros prerromanos, biblia: `ganado-rebanos-y-manejo.md`). Cuernos en lira, hocico claro y capa castaña: elección estética por analogía genérica con el vacuno rústico pequeño, sin cotejar con ningún estándar de raza | Alzada: dato; forma y color: reconstrucción |
| Cabras, cerdos y perros (`creatures.goat`, `pig`, `dog`) | Cabra de 0,64 m a la cruz (un solo animal de un castro romanizado, biblia); cerdo «como un jabalí», oscuro y con cresta, de unos 40 kg y 0,58 m; perro «de talla media» (La Campa Torres), de 0,50 m | Alzada de la cabra: dato débil; todo lo demás, reconstrucción |
| Ovejas | 0,50 m a la cruz de media (45–60 cm, biblia); las hembras sin cuernos, como las ovejas mochas de La Campa Torres, y los carneros con cuernos enroscados; lana pardo oscura con el vientre claro, como la oveja Soay (analogía de la biblia, sin dato castreño del color) | Alzada y ovejas mochas: dato; color y lana: reconstrucción |

Se muestran **juntas todas las estructuras consolidadas visibles hoy**; no está demostrado que fueran coetáneas (la casa oval contigua al edificio rectangular podría ser de la fase anterior, del s. II a. C.). La escena representa el castro hacia el **50 a. C.**, antes de la conquista: la ocupación principal llega a finales del s. I d. C., ya en época galaico-romana, cuando aparecen tejas que aquí no se dibujan. Hacia el **300 a. C.**, cuando empieza la partida, en el cerro habría como mucho cabañas de materiales perecederos, si el castro existía (`docs/historia/castros/castrolandin.md`, §3.3); las casas de piedra son unos dos siglos posteriores. En el juego serán el resultado de lo que construya la comunidad.

## Cómo generarlos

```bash
python3 -m venv /tmp/blendenv && /tmp/blendenv/bin/pip install bpy==5.3.1 numpy tifffile
/tmp/blendenv/bin/python tools/render/bajar_datos.py --out /tmp/castro-datos
SUN_EL=17 SUN_AZ=250 /tmp/blendenv/bin/python tools/render/build.py --lidar /tmp/castro-datos --view aerial --res 1920x1080 --samples 64 --out aerial.png
```

- **Vistas:** `aerial` (desde el sureste), `ground` (dentro de la croa), `valley` (desde el noroeste) y `top` (cenital, a la misma escala que la ortofoto `croa.jpg`, para comparar).
- **Sol:** `SUN_EL` es la altura del sol en grados y `SUN_AZ`, su dirección.
- **Vuelo en órbita** (`--view orbit`): arco de 170° del oeste-suroeste al este, acercándose y bajando, con sol de media tarde del sur-suroeste (`SUN_EL=32 SUN_AZ=200`, para no mirar nunca a contraluz). `--frames 240` guarda fotogramas numerados (la salida lleva `####`) y se salta los que ya existen, así que un render cortado se reanuda. Con `--first`/`--last` se reparte en tramos y con `--only 0,120,239` se sacan fotogramas sueltos para comprobar. Cada fotograma de 1280×720 con 16 muestras tarda unos 30 s; después se montan con ffmpeg:
  ```bash
  SUN_EL=32 SUN_AZ=200 /tmp/blendenv/bin/python tools/render/build.py --lidar /tmp/castro-datos --view orbit --res 1280x720 --samples 16 --frames 240 --out orbita/f####.png
  ffmpeg -framerate 24 -i orbita/f%04d.png -c:v libx264 -crf 20 -pix_fmt yuv420p orbita.mp4
  ```
- **Figuras de cerca** (`figuras.py`): una lámina con las 13 personas, las 4 vacas y 6 ovejas sobre un prado liso, para revisarlas sin la escena. `--shot cattle` y `--shot sheep` acercan la cámara y `--old` dibuja las figuras anteriores, para comparar:
  ```bash
  /tmp/blendenv/bin/python tools/render/figuras.py --out figuras.png --res 1280x720 --samples 32 --shot cattle
  ```
- **Tipos de persona y paleta** (`tipos.py`, `lamina_paleta.py`, `paleta.py`): los 11 tipos de persona del 300 a. C. en el trabajo y en la fiesta, y la lámina de tejidos y tintes, según `docs/arte/biblia-visual.md` §2. La cámara es ortográfica (sin perspectiva, como una lámina de vestuario). Cada lámina tarda unos 40 s con 32 muestras:
  ```bash
  /tmp/blendenv/bin/pip install pillow
  /tmp/blendenv/bin/python tools/render/tipos.py --mode trabajo --out /tmp/trabajo.png
  /tmp/blendenv/bin/python tools/render/tipos.py --mode fiesta --out /tmp/fiesta.png
  /tmp/blendenv/bin/python tools/render/tipos.py --compose /tmp/trabajo.png /tmp/fiesta.png --out docs/arte/tipos-300ac.jpg
  /tmp/blendenv/bin/python tools/render/lamina_paleta.py --out docs/arte/paleta-300ac.jpg
  ```
  `creatures.person(..., outfit={...})` fija la ropa, los colores y los útiles en vez de sortearlos; sin `outfit`, las personas de las escenas salen idénticas a antes (comprobado con 480 combinaciones de semilla, sexo y edad).
- **Año 1 de la fundación** (`ano1.py`). Desde el 16-12 (revisión de Iria, punto 2): el año 1 va **sin parapeto, foso, estacas ni montones de piedra** (el recinto es el objetivo del capítulo 4); en su lugar, leña partida junto a la primera cabaña (techo de brezo: el primer año no hay paja; con `--recinto`, paja) y gente subiendo madera y brezo. `--recinto` da la vista «hacia el año 10–20»: las nueve casas en tres grupos sueltos (techos de distinta edad) y el banco y la zanja que se describen abajo. Por defecto los robles van en bosquetes irregulares (`inicio.irregular_wood`; `--grid-wood`, la rejilla vieja). Vistas de la maqueta: año 1 `--cam 12 -68 22 --target 0 -16 0 --lens 30`; año 10–20 `--recinto` con la cámara por defecto; persona `--cam 10 -36 3.8 --target -4 -9 1.0 --lens 26` (1600×900, 32 muestras, `--threads 2`: unos 4–5 min cada una). Lo que sigue describe la escena con `--recinto`: Castrolandín hacia el 300 a. C., recién llegado el grupo de Alto do Castro, sobre el mismo relieve. No usa `build_castro`: abrigos de varas cubiertos de brezo y helecho (P64), la primera cabaña de postes y barro y otra con postes, viga perimetral y cabrios sin cubrir (P65), fosa sellada y vasijas (P66), un tramo de banco de tierra recién hecho al sureste, irregular (cargas de cesto sin apisonar, terrones oscuros de la capa de tierra vegetal y piedras de xabre salidas de la excavación) y, al pie, con una berma estrecha en medio, la zanja de la que sale su tierra (1,15 m de fondo y 3 m de ancho, de tierra oscura y húmeda; medidas de reconstrucción), estacas y cuerda donde seguirá, montones de piedra, brezal en la croa, tocones de roble cortados con hacha (raíces que se hunden en el suelo, corte claro e inclinado con la bisagra astillada, y astillas alrededor de la mitad), cercado de varas a medio tejer, robles con hoja nueva de primavera (`assets.tree(..., spring=True)`), vacas de capa castaña a parda oscura a la manera del uro (`creatures.cow(..., coat="aurochs")`, reconstrucción; las escenas antiguas no cambian), ganado y 23 personas con la ropa del año 1 sin metal a la vista. Todo es reconstrucción menos el relieve (lo dice el rótulo, que pone `--caption`). Desde el 16-12 por la noche, la cámara por defecto se ha alejado y levantado (14, −96, 34 m hacia 6, −38) para que la zanja quede por encima del rótulo. Cambios de Iria del 16-12 hechos: ningún tocón sobre el banco, la berma, la zanja ni en el suelo pisado de las dos cabañas, y el banco rebajado (`BANK_H` 1,5 → 1,0 m) para que no tenga más tierra que la que sale de la zanja (unos 54 m³ frente a 47 m³ cavados, ×1,17 por ser tierra suelta). `--threads 2` limita los hilos de Cycles cuando otro departamento compila. Unos 7 min por vista a 1920×1080 con 64 muestras en 4 núcleos (unos 7–9 con `--threads 2`):
  ```bash
  /tmp/blendenv/bin/python tools/render/ano1.py --lidar /tmp/castro-datos --res 1920x1080 --samples 64 --threads 2 --out /tmp/vista.png
  /tmp/blendenv/bin/python tools/render/ano1.py --lidar /tmp/castro-datos --res 1920x1080 --samples 64 --cam 10 -36 3.8 --target -4 -9 1.0 --lens 26 --out /tmp/cerca.png
  /tmp/blendenv/bin/python tools/render/ano1.py --caption /tmp/vista.png --out docs/capturas/render/castrolandin-ano1.jpg
  ```
  `--check` dice dónde cae cada persona y animal en el encuadre sin renderizar (para colocar el ganado).
  Desde el 16-12 por la noche (2.ª vuelta de ambientación y petición del director): los **abrigos** miran al sur y enseñan que son sitio de dormir (`shelter_camp`: lecho de helecho y brezo con pieles, fuego pequeño con luz y humo, vasijas, alguien a la entrada); la **segunda cabaña** está ya habitable (cubierta de brezo, pared tejida entera, barro en algo más de la mitad); **remate** atado en la punta de los conos (`roof_cap`); **humo** saliendo por la cubierta (`roof_smoke`; no hay chimeneas); **cercado tejido** de verdad (`wattle`: a medio hacer en el año 1, con haces de varas; entero con `--recinto`); **robledal** sin rejilla (`natural_wood`: grupos de copas, bosquetes con bordes irregulares y claros, jóvenes y avellanos en los bordes, robles viejos sueltos); y con `--recinto`, **vida junto a las casas** (`dress_households`: cobertizos con cama de matorral, leña bajo los aleros, haces de tojo y xesta, vasijas, fosas selladas, piel en su bastidor y lana tendida; sin granero ni hórreo). Todo con flujos de azar propios: lo que ya estaba no se mueve. Vista nueva del abrigo: `--cam -0.8 -11.8 1.9 --target -3.3 -3.0 0.45 --lens 30`. `inicio.py` usa la misma escena pero no se ha vuelto a generar (seguiría con su `irregular_wood`).
- **Ganado a la misma escala** (`animales.py`): vaca, oveja, carnero, cabra, cerdo y perro con un poste de 1 m, en `docs/arte/animales-300ac.jpg` (unos 30 s; `--compose` pone los rótulos).
- **EEVEE no sirve aquí:** sin tarjeta gráfica funciona por software (Mesa), pero con esta escena tarda más que Cycles (más de 10 min para una imagen de 960×540). En un PC con tarjeta gráfica sería otra cosa, pero allí se usará Unreal.
- **Prueba rápida:** `--res 800x450 --samples 12` (unos 15 s).
- **Tiempo de un render final:** unos 5–8 min por vista en 4 núcleos.

## Archivos

- `bajar_datos.py`: descarga el MDT05, el MDT25 y las ortofotos (licencia CC BY 4.0, ver `docs/licencias.md`).
- `geo.py`: sistema local en metros (origen en el centro de la croa) y muestreo del relieve.
- `planta.py`: planta digitalizada (anillo de la croa, casas, edificio rectangular, muros), en píxeles de la ortofoto.
- `assets.py`: piedras irregulares, haces de paja, árboles (roble, avellano, aliso y fresno), matorral, hierba, personas y vacas, todos procedurales.
- `cronica.py`: vídeo con la crónica de una partida de la fundación (la salida real de `galsim`) sobre un render; necesita Pillow y ffmpeg.
- `cauce.py`: distancia de la croa al cauce más cercano, sacada del propio MDT05 y MDT25 (relleno de depresiones, direcciones de flujo D8 y área drenada; solo numpy, unos 5 s). No usa una capa de hidrografía: da el resultado con varios umbrales de área drenada, porque de eso depende qué se llama cauce. `python3 tools/render/cauce.py --lidar /tmp/castro-datos`.
- `paleta.py`: colores de lana, tintes, cuero, adornos, piel y pelo del 300 a. C., con su certeza (fuente única de las láminas y de `tipos.py`).
- `tipos.py` y `lamina_paleta.py`: láminas de los tipos de persona y de la paleta (`docs/arte/`).
- `ano1.py`: la vista del año 1 de la fundación (ver arriba); reutiliza el relieve, los materiales y la vegetación de `build.py`.
- `animales.py`: lámina del ganado a la misma escala.
- `inicio.py`: fondo del menú de inicio (S1): Castrolandín en invierno con Alto do Castro humeando al fondo (casas, humo y niebla por volumen); reutiliza `ano1.py`. Versión 2 (revisión de Iria): casas agrupadas y en las terrazas del oeste, parapeto con foso al norte, brezal y tojo en flor, robledal en bosquetes. `--res 1600x900 --samples 48 --threads 3 --glow 0.45 0.6` (unos 5–6 min).
- `maqueta_menus.py` y `maqueta_menus/`: maqueta pulsable de los menús (`docs/maquetas/menus/index.html`, un solo archivo con las imágenes dentro). `python3 tools/render/maqueta_menus.py` la monta desde `plantilla.html` y comprueba nombres obligatorios y prohibidos; `node tools/render/maqueta_menus/capturas.js` saca las capturas a `docs/capturas/maqueta-menus/` (Playwright, a 2×). Desde la v3 (0042) lleva dentro las fuentes de `maqueta_menus/fuentes/` (OFL), los motivos y texturas de `maqueta_menus/motivos/` (los genera `python3 tools/render/maqueta_menus/motivos.py`; en los filtros `feTurbulence`, `color-interpolation-filters="sRGB"` o los colores salen lavados) y el juego de iconos `maqueta_menus/iconos.svg` (`<symbol>` con `currentColor`; el montaje avisa si falta uno). La opción b (entrelazado) solo puede aparecer en la lámina Q15: el montaje lo comprueba.
- `cabana_corte.py`: corte de la cabaña del año 1 en suelo plano (casa de Burnus, techo de brezo del año 1 con `assets.heather_tuft`: hogar, banco con lechos, telar de pesas, vasijas, molino de vaivén, dos personas) en tres estados, entera, sin techo y sin paredes (a la rodilla), con la misma cámara: `<out>-1-entera.png`, `-2-techo.png`, `-3-paredes.png`. Prueba: `taskset -c 0,1 /tmp/blendenv/bin/python tools/render/cabana_corte.py --out /tmp/corte --only 1,3` (800×450, 12 muestras, ~15 s por estado); final: `--res 1600x900 --samples 40` (~3 min por estado con 2 hilos). Luego a JPG en `docs/maquetas/menus/corte-*.jpg`.
- `build.py`: monta la escena, los materiales, la luz y la cámara, y renderiza con Cycles.
