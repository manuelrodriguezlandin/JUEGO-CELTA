# Memoria de xoan-arte

Notas propias entre sesiones: lo que el director me dice directamente y lo que me sirve recordar. Lo que ya está en docs/ no se copia aquí.

## Del director
- (Nada directo aún.) Objetivo final KCD II (0023 §3); «paso a paso, lo mejor y más preciso» (0024 §3).

## Aprendido (técnico)
- Entorno de Blender en la nube: `python3 -m venv /tmp/blendenv && /tmp/blendenv/bin/pip install bpy==5.3.1 numpy tifffile pillow` (unos 2 min). Se pierde entre sesiones.
- Láminas de vestuario: cámara ORTHO y sol `--sun-az 120` (de frente y en 3/4 desde la cámara en +x); exposición −0,7 con AgX, porque la lana con sol directo se ve más clara y saturada que su color base.
- La tipografía Caladea no tiene «§»: en las láminas, escribir «sección».
- `creatures.person(outfit=...)` no toca el azar: las escenas sin outfit salen idénticas (comprobado contra 4791365).
- Bloqueados desde la nube: fab.com (también con www), cgchannel.com y digitalproduction.com; las licencias de MetaHuman y Fab se comprueban en el PC.
- Breogán puede hacer commits de seguridad de mi trabajo a medias («Trabajo en curso de Xoán»): mirar `git log` antes de comparar con HEAD.

- `bajar_datos.py`: el MDT baja bien, pero la ortofoto PNOA (croa.jpg) da 403 desde la nube (16-12); para renders no hace falta.
- Encuadre: `ano1.py --check` da la posición de cada figura en el encuadre sin renderizar; con cámara alta (24 m) el borde inferior cae a ~30 m de la cámara. Usar un RNG propio para el ganado, o la colocación cambia con la vegetación.
- El relieve MDT ya trae el parapeto de hoy (7 m); en el año 1 no se rebaja: decirlo en el rótulo.
- Humo volumétrico: caja con Principled Volume, densidad ~2, color gris 0.42; volume_bounces 0 no lo encarece.
- Con `--threads 2` (y `taskset -c 0,1`) una vista final de `ano1.py` a 1920×1080/64 muestras tarda ~8–9 min; prueba 800×450/12 ~1 min.
- El rótulo de `--caption` tapa el 18 % inferior: lo importante tiene que quedar por encima.
- Una zanja vista desde el sur se funde con la cara del banco si es del mismo color: tierra húmica oscura dentro (atributo `dark`).
- Desde la nube, overpass-api.de da 403 (OSM bloqueado).
- Humo y niebla lejanos sin grano: emisión proporcional a la densidad (`inicio.lit_by_density`) y `volume_step_rate` por material (niebla 4, humo 0,5); el paso global a 4 hace rayas.
- `data/yacimientos.json` parece ED50: restar ~110 m E y ~207 m N para casar con el MDT (ETRS89). Croa de Alto do Castro ≈ local (178..184, −818..−823), 270 m.
- Maqueta de menús (encargo 0036, 16-12): plantilla en `tools/render/maqueta_menus/`; la clase `.sel` choca con `tr.sel` (usar `div.sel`). Momento fijo: semilla 42, día 85 (13 jun 300 a. C.), suceso «Lo que pide Boutius».

- Director (vía Breogán, 16-12): «muy chulo el menú de inicio» (composición, luz y humo: conservar).
- inicio v2: desde Castrolandín, Alto do Castro se ve casi de canto y desde abajo: un parapeto con la cresta a ~0,4 m bajo el centro de la croa tapa los muros y deja ver los conos; más alto lo tapa todo. Para mirar de cerca: `--lens 260 --target 178 -818 13`. Los árboles del cerro lejano (arriba a la izquierda) no salen del objeto «trees»: no les afecta `irregular_wood`.
- Playwright: `require.resolve('playwright',{paths:['tools/render/maqueta_menus']})`; el panel de la comarca, con `#S8&o=M&cap=1`.
- Menús v3 (0042, 16-12): fuentes OFL de raw.githubusercontent.com/google/fonts (funciona desde la nube). Texturas SVG con feTurbulence: `color-interpolation-filters="sRGB"` o salen lavadas. Corte de cabaña: `cabana_corte.py` (lens 20, target −1,45 −0,25 1,45 deja la cabaña entera entre la barra y la tabla). Para revisar capturas con hash, partir el argumento solo por el primer «=». Contraste: ink2 #432c17 sobre la piel más oscura da 4,7:1.
- Postura pregunta 15: a (castreños) en la interfaz; b solo como muestra rotulada.

- Director (vía Breogán, 16-12 noche): «donde duermen dentro del castro no se reconoce» → abrigos con lecho, pieles, lumbre y gente; rótulo del año 1 con la frase de dónde duerme cada uno. Hecho en `ano1.py` (`shelter_camp`).
- `ano1.scene` lo usa `inicio.py` con un Namespace sin `groves`: lo nuevo que no deba entrar en el inicio va tras `getattr(args, "groves", None) is not None`. Nada nuevo debe tirar del RNG principal (3001): flujos propios (3301 casas, 3401 cercado, 3501 abrigos, 4400+ remates, 5260 bosque).
- Scratchpad compartido con otras sesiones: usar subcarpeta propia (`.../scratchpad/x`).
- `creatures.person` tiene posturas `sit` y `crouch` (`_fold_seated`, sin azar nuevo).

## Pendiente mío (siguiente)
- Objetos de la época (ya hechos en el corte de cabaña: molino, telar, vasijas; faltan hoz, caetra, fíbula en 3D; ver `oficios-y-artesania.md` y `trabajo-tiempos-y-rendimientos.md`), casa por dentro con humo, caballo y fauna salvaje; rozas quemadas y humo en el tejado de la cabaña del año 1.
- Año 1 (16-12, 2.ª vuelta, Iria): el año 1 va SIN recinto (es el objetivo del cap. 4); el banco y la zanja solo con `ano1.py --recinto` (vista «año 10–20», 9 casas en 3 grupos). Robles en bosquetes por defecto (`irregular_wood`). Maqueta: `castro-ano10-20.jpg` solo en S3. Lámina del ganado: falta «(Asturias)» en el pie del perro (menor).
- Revisión v3 de Iria (16-12): año 1 = techo de brezo (`assets.heather_tuft`, base `heather_base`), paja solo con `--recinto`. Brezo como haz a la espalda, no en cesto (P360). Corte: niño tipo 1 con edad 8 (Alluquius). En las vistas del año 1, la maqueta usa el mismo encuadre que `castrolandin-ano1.jpg` sin rótulo.

- Retratos v4 (0044, 16-12): MakeHuman hm08 CC0 se baja de raw.githubusercontent.com (decímetros, Y arriba, mira a +Z, izquierda del personaje en +X). `humano.py` sin Blender, `figura.py` en Blender. Pelo en Curves + Principled Hair: los mechones sueltos se agrupan en cuerdas si no se abre la dirección de cada hebra; cejas sembradas sobre la piel junto al arco. Ropa: concha del propio cuerpo (el helper «tights» da escote de hombros caídos). Busto 720×900/40 muestras ≈ 1–2 min con 2 hilos. Python carga el módulo al empezar: una tanda lanzada antes de un cambio no lo recoge.
- No tengo SendMessage como subagente: si Breogán pide respuesta a mitad, va en el informe final.
- Manchas de la figura de «Tú»: se colocan con una rejilla en % sobre `tu-*.jpg` recortado como `background-size:cover` (340×580).
- Iria 16-12 (v4): pelo largo para todos (Estrabón III 3, 7); nada de casquete rapado ni banda en la frente ni dos trenzas delante (tópico); colores de lana apagados y desiguales; la lana cuelga y hace bolsa sobre la faja. El elipsoide del cráneo se hunde bajo la frente: el pelo recogido va por la ruta de raya en medio (como el suelto) y luego a la nuca. Pendiente suyo (punto 4–5): variedad de caras, flequillo solo en algún niño, alfiler 8–12 cm, fíbula solo Burnus, cuerdas del haz a los hombros, mosaico roble/brezal en la vista cercana, rótulo «sin techo» en la 07, sayo doblado en el trabajo de junio, sin torques.
- Mosaico de monte (16-12, 3.ª ronda): `WOOD_THR` 0,15 en `ano1.py`; flujos nuevos 5300 (`moorland`) y 5310 (`grove_fill` + avellano). Lo que se veía «de parque» era el corte por distancia de `build.scatter_vegetation` (sin árboles a < 140 m) y los troncos pelados de la orla: se arregla con avellano bajo y tojo/xesta altos en la orla, no con más robles sueltos. Prueba a 800×450/16: unos 75 s; final 1920×1080/64: unos 7 min.
- Correas, cordeles y broches de las figuras: siempre con `figura.lay_on` sobre la capa más externa (la ropa hace bolsa; desde el perfil del cuerpo quedan debajo). Iria 16-12: pie del monte literal con «carbones de Castrolandín y pólenes del noroeste»; en textos al jugador, «monte quemado», nunca «rozas».
- Interior de noche (`cabana_noche.py`, 16-12): la luz de las brasas va en un punto a 0,32 m (por encima de las piedras del hogar, si no los lechos quedan en sombra); los durmientes se leen por hombro y cadera altos y cintura hundida; el humo bajo el tejado necesita densidad ~2,5 para verse. Rótulo: solo lo que sale en el encuadre.
- Ceniza del hogar (16-12): que no sea un disco con borde; la malla sigue más allá de las piedras, con el color del propio suelo por fórmula, el último anillo bajo la arcilla y gris frío más claro que el suelo tiznado.
- Maqueta v5 (0051): capa CSS «v5» al final de `plantilla.html`; motivos castreños a línea propios (los de madera tallada se leen como tornillos o rayado sobre cristal y papel); `acuarela.py` para láminas. `*` no casa con pseudo-elementos: pausar `::before` a mano. Director (0052): HUD mínimo tipo KCD (brújula, barras finas) y barra de recursos fina tipo Manor Lords, sin teclas junto a las funciones (van a «Controles»); elegir modo antes que personaje; mapa con niebla, caminos, castros y zonas marcables.
- Mapa (0052 §8): `tools/render/mapa.py` → pantalla S22. Lecciones: el filtro `acuarela.wash` cuantiza el tono y en un mapa da manchas rosas; para relieve, tinta hipsométrica + sombreado fuerte + curvas sepia, sin wash. Imágenes opacas grandes como JPEG (un PNG de 3 MB en data URI no llegaba a pintarse en la captura). La niebla se lee por grados si «por lo que cuentan» es un velo uniforme (~0,46) y lo desconocido casi opaco.
- `.rows` global de la v4 rompía S4 (Ajustes); ahora es `#tu .rows`. Hay que pasar la hoja de capturas entera tras cada capa CSS.
- Director 0054 (17-12): menú de la persona con iconos (saquito, 5 caras, árbol, diario) y mapa «nítido y con personalidad» tipo KCD, varias escalas. Hecho: `tu-*` en `iconos.svg` (aguada con `--washo`), capturas 52–54; `mapa_ilustrado.py` → `ilus-*.jpg`, capturas 49–51 y 55 (`#S22&zoom=1`).
- Chromium descarta custom properties de más de ~2 MB (data URI de JPEG grande): poner la imagen directa en la regla. Las nubes en bollos se ven «perlas» si el borde es una sola fila: mezclar bollos de dentro y del borde ordenados por y.
- Hecho 17-12 (orden de Breogán): capa CSS «v5e» (inicio, S2–S4, S6, pausas, Q15 en cine limpio; S3 cuaderno); mapa de la persona (`--solo persona`, `person_grade`); nubes grabadas (`ink_clouds`); cabaña con figuras de retrato (`figura_sentada.py`), llamas de volumen (`add_flame`) y hoz plana metálica (`sickle`, vista 2 a 22 mm).
- Nubes de mapa: bollos sombreados = «pan»; contornos lisos = curvas de nivel. Lo que funciona: festón con discos por estratos, tinta plana, rayado de grabado abajo, sombra suave. Las volutas pequeñas se ven sello: pocas y grandes.
- Figuras sentadas: `to_blender` escala por la altura de la malla posada (hay que darle h × alto_posado/alto_de_pie); el manto (`drape`) toma el contorno con los brazos y hace losa si van adelante: quitar brazos del perfil. Canas: hebras blancas (melanina ~0), no 0,12 (sale rubio). Volumen emisor en Cycles: superficie sin conectar, Emission a la salida Volume; limpio a 16 muestras.
- Objetos pequeños en la cabaña (hoz): sobre el barro se pierden en el humo aunque sean oscuros; ponerlos a contraluz (en el marco de la puerta). Zonas de El común: captura 57 (capa v5f).
- Iria 17-12: parapeto de Alto do Castro de O a S por el N y el E (alto al norte), abierto el SO; brasas tapadas de noche, sin llamas; «barrero», «tierras de abajo», «tierra hozada». Con AgX y exposición 2,7, una emisión roja de más de ~0,5 sale blanca.
- `.mini` global (96×72) rompe las miniaturas de Q15. Pendiente: S2 y S4 con la mitad de abajo vacía; durmientes de la cabaña siguen siendo maniquíes; comarca dominada por brezal pardo.
- Noroeste (17-12, `mapa_noroeste.py`, captura 58, `#S22&escala=noroeste`): el MDT200 del IGN vale 0 en Portugal; el norte de Portugal sale del Copernicus GLO-90 (S3 de AWS, accesible; necesita `imagecodecs`). El GLO-90 deja el Miño bajo a nivel del mar: devolver a tierra el agua estrecha. Horas Tobler desde Castrolandín: Coruña 17, Lugo 20, Braga 25, Ponferrada 34, Navia 38. Iria (17-12): Cileni con mancha y sin «?», ríos Ulla, Laeros, Celadus (Mela III 7), Antela dibujada (3000 ha más bajas, velada), mar azul gris junto a la costa. Pendiente: licencia GLO-90 en el PC.
- 17-12 (rama claude/maqueta-persona): terrazas como medias lunas que mueren en la croa (`edge` en mapa_ilustrado.py: y se estrecha hacia CRY en los extremos; sin eso salen cuernos). Persona a 2,6 × 1,46 km; marcas de la gente en SVG con `#pm-p` (posiciones de `ilus.json["persona"]`). Corte de cabaña con `figura_sentada` (postura nueva `weave`); `--maniqui` el antiguo. `index.html` de la maqueta no se sube en mi rama (lo monta Breogán). En la nube /tmp/castro-datos y /tmp/mh-cache seguían vivos.
