# Tareas para el PC del director

Lo que no se puede hacer en la nube (Unreal, tarjeta gráfica, Windows) se apunta aquí, paso a paso. Cuando una sesión de Claude Code trabaje en el PC, **empieza por esta lista**.

Estado: ⏳ pendiente · ✅ hecho · 💤 todavía no hace falta

---

## 1. ⏳ Comprobar el hardware del PC (lo hace el estudio en la primera sesión en el PC)

> **16-12 (0040 §7):** el PC de trabajo es el **del hermano del director**. El del director no da la talla para Unreal 5 con calidad alta. Todo lo de este documento se hace en el PC del hermano.

Sirve para fijar los objetivos de rendimiento. El director ya dijo que su PC es potente y que el juego puede ser muy exigente (ADR 0014), así que **no tiene que hacer nada**: la primera sesión de Claude Code en ese PC lo mide sola con PowerShell y anota aquí el resultado:

```powershell
Get-CimInstance Win32_OperatingSystem | Select-Object Caption, Version
Get-CimInstance Win32_Processor | Select-Object Name, NumberOfCores, NumberOfLogicalProcessors, MaxClockSpeed
Get-CimInstance Win32_PhysicalMemory | Measure-Object -Property Capacity -Sum
Get-CimInstance Win32_VideoController | Select-Object Name, DriverVersion
Get-PhysicalDisk | Select-Object FriendlyName, MediaType, Size
Get-Volume | Select-Object DriveLetter, SizeRemaining, Size
```

La memoria de vídeo (VRAM) que da `Win32_VideoController` se queda corta por encima de 4 GB, así que se lee con `dxdiag /t dxdiag.txt` (sección *Display Devices*, *Dedicated Memory*). Con esas cifras se fijan los objetivos de fotogramas por segundo de cada calidad.

Si el director prefiere adelantarlo, puede seguir la opción manual de abajo.

**Opción manual (sin instalar nada):**
1. Pulsa `Windows + R`, escribe `dxdiag` y pulsa Intro. Si pregunta por firmas digitales, di que sí.
2. En la pestaña **Sistema** apunta: *Sistema operativo*, *Procesador* y *Memoria*.
3. En la pestaña **Pantalla** (o **Representación**) apunta: *Nombre* de la tarjeta gráfica y *Memoria de pantalla (VRAM)*.
4. Abre el Explorador de archivos → *Este equipo* y apunta el espacio libre de cada disco y si es SSD (si no lo sabes, no pasa nada).
5. Envíame esos datos (o una captura de las dos pestañas).

**Referencia (para comparar):**

| | Recomendado por Epic para UE 5.x | Lo que recomienda el estudio para este juego (mundo abierto, calidad alta) |
|---|---|---|
| Sistema | Windows 11 | Windows 11 |
| Procesador | 4 núcleos, 2,5 GHz o más | 8 núcleos o más |
| Memoria | 32 GB | 64 GB (32 GB como mínimo) |
| Gráfica | 8 GB de VRAM o más | 12 GB de VRAM o más (gama NVIDIA RTX 4070 / AMD RX 7800 o superior) |
| Disco | — | SSD NVMe con 300 GB libres o más |

Fuente de la columna de Epic: https://dev.epicgames.com/documentation/unreal-engine/hardware-and-software-specifications-for-unreal-engine (consultada el 2026-12-08). La columna del estudio es una estimación propia para un mundo abierto grande con Nanite y Lumen; se afinará con mediciones reales.

## 2. ⏳ Sesión del fin de semana (19–20 de diciembre de 2026, PC del hermano; 0044 §4)

**Qué es:** la primera sesión de Unreal. Tú (o tu hermano) dejáis el PC preparado y el estudio hace el resto: mide el PC, compila el núcleo, crea el proyecto de Unreal y abre la primera escena de Castrolandín. Calcula 2–3 h el día de la sesión. Las descargas, mejor el viernes por la noche, porque son muchos GB.

**Comprobado el 16-12-2026** en las páginas oficiales de Epic: [requisitos](https://dev.epicgames.com/documentation/unreal-engine/hardware-and-software-specifications-for-unreal-engine) y [Visual Studio](https://dev.epicgames.com/documentation/unreal-engine/setting-up-visual-studio-development-environment-for-cplusplus-projects-in-unreal-engine). La última versión con tabla de compatibilidad es la **5.8**; la documentación ya lleva el rótulo 5.9. Ese día se instala la más nueva que el lanzador dé como estable.

### 2.1 Antes de empezar (5 minutos)
1. **Espacio:** unos **300 GB libres** en un disco SSD. Unreal ocupa del orden de 100–150 GB y Visual Studio unos 40–60 GB; son estimaciones del estudio, porque Epic no da la cifra. Si hay dos discos, usad el más rápido.
2. **Cuentas** (las creáis vosotros; el estudio no crea cuentas):
   - una cuenta de **Epic Games**, gratis, para descargar Unreal;
   - tu cuenta de **Claude**, para abrir Claude Code en ese PC;
   - tu cuenta de **GitHub** (ya la tienes), solo si el estudio tiene que subir cambios desde ese PC. Para descargar el proyecto no hace falta, porque es público.
3. **Windows 11** al día (Windows Update) y el controlador de la tarjeta gráfica al día (NVIDIA App o AMD Software).

### 2.2 Instalar, en este orden (sobre todo esperar descargas)
1. **Git para Windows**: https://git-scm.com/download/win. Siguiente, siguiente… dejando las opciones por defecto; ya trae Git LFS.
2. **Python 3**: https://www.python.org/downloads/. En la primera pantalla, marca **«Add python.exe to PATH»**.
3. **Visual Studio 2026 Community** (gratis): https://visualstudio.microsoft.com/. Epic lo recomienda para el desarrollo general; con la 5.8 vale también la 2022 versión 17.14 o posterior. En el instalador marca estas cargas de trabajo:
   - **Desarrollo de juegos con C++**, y en su lista de la derecha, **Unreal Engine installer** y **Windows 11 SDK** (el más nuevo);
   - **Desarrollo para el escritorio con C++** (trae CMake);
   - **Desarrollo de escritorio de .NET**.
4. **Epic Games Launcher**: https://store.epicgames.com/download. Entra con la cuenta de Epic, ve a **Unreal Engine → Biblioteca → +** y elige la versión estable más nueva (5.8 o posterior). En **Opciones**, deja marcados *Core Components*, *Starter Content* y *Templates and Feature Packs*. *Editor symbols for debugging* es opcional y ocupa mucho.
5. **Claude Code**: sigue la guía oficial de instalación para Windows de la documentación de Claude Code. Para trabajar con el estudio, lo más cómodo es instalar también la **app de escritorio de Claude**.

### 2.3 Bajar el proyecto (2 minutos)
Abre **PowerShell** (botón de Inicio, escribe «PowerShell») y copia estas dos líneas. Una ruta corta como `C:\Lethes` evita problemas de Unreal con las rutas largas.

```powershell
git clone https://github.com/manuelrodriguezlandin/JUEGO-CELTA.git C:\Lethes
cd C:\Lethes
```

### 2.4 El día de la sesión: dos formas de trabajar
- **a ★ El estudio trabaja desde aquí en ese PC.** En la app de escritorio de Claude, añade la carpeta `C:\Lethes` en *Ajustes → Claude Code → Remote Control*, o ejecuta `claude remote-control` en PowerShell dentro de `C:\Lethes`. Después escribe aquí «el PC está listo»: el estudio pide permiso para usar esa carpeta (lo apruebas tú) y sigue con la misma memoria y el mismo equipo.
- **b Una sesión nueva en ese PC:** en PowerShell, dentro de `C:\Lethes`, escribe `claude`, entra con tu cuenta y dile: «Empieza por docs/tareas-pc.md».

### 2.5 Lo que hará el estudio esa tarde (no tienes que hacer nada)
1. Medir el PC (§1) y fijar los objetivos de fotogramas por segundo.
2. Compilar el núcleo con Visual Studio y pasar sus pruebas (`cmake --preset windows`, `ctest --preset windows`), y medir su coste (§3.3).
3. Crear el proyecto de Unreal en `game/`, conectar el núcleo (§3) y abrir una primera escena: el cerro de Castrolandín con el relieve real (§5) y gente simulada moviéndose.
4. Apuntar aquí lo que haya salido y lo que falte.

## 3. 💤 Integrar el núcleo de simulación en Unreal

Para una sesión de Claude Code en el PC (no para el director):
1. Compilar el núcleo con MSVC: `cmake --preset windows` y `cmake --build --preset windows`, y pasar `ctest --preset windows`.
2. Crear el proyecto de Unreal y un módulo *ThirdParty* que enlace `galsim_core` como biblioteca estática (ver `docs/decisiones/0001-arquitectura-nucleo-y-motor.md`). Si da problemas, probar la variante DLL con la misma interfaz C.
   - Primera prueba de humo desde Unreal: `galsim_world_create_castro(semilla, año, 150, ruta_a_data, error, tamaño)`, avanzar con `galsim_world_step_days` y leer personas con `galsim_world_person` y `galsim_world_partner` (ver `sim/include/galsim/c_api.h` y su prueba en `sim/tests/test_c_api.cpp`). La carpeta `data/` debe empaquetarse con el juego.
3. Medir el coste por fotograma de avanzar la simulación y fijar presupuestos de rendimiento. Primero, sin Unreal: compilar con `cmake --preset windows` y ejecutar `build\windows\sim\Release\galsim_bench.exe --fundacion --perfil`, `--fundacion --texto` y `--castro 1500 --sistemas --years 1 --perfil`, y comparar con la tabla de presupuestos de `docs/decisiones/0041-fluidez-presupuestos-y-rendimiento-en-la-ci.md` (medida en la nube).
4. Evaluar el plugin MCP experimental de UE 5.8, los scripts de Python del editor y los *commandlets* para automatizar el editor.

## 4. 💤 Leer fuentes que la nube no puede abrir (para una sesión de Claude Code en el PC)

Desde la nube, Dialnet, CORE, OJS de la Universitat de València, Minerva (USC) y PubMed Central **cortan la conexión o devuelven 403** a los accesos automáticos aunque la red del entorno los permite (comprobado el 9-12-2026). Digital.CSIC sí funciona desde el 11-12-2026 (se descargaron las memorias *TAPA* 29 y 37). La base epigráfica de Heidelberg (EDH) está permitida en la red, pero su protección contra robots bloquea las descargas automáticas: sus fichas hay que leerlas desde el PC. Persée y Wikipedia sí responden. Por eso muchas fuentes de `docs/historia/` solo se han comprobado por su registro o resumen y en `data/fuentes.json` figuran con `"verificada": false`.

Para una sesión de Claude Code en el PC del director (no hace falta que el director haga nada a mano):
1. Recorrer `data/fuentes.json` y las marcas **[SIN VERIFICAR]** de `docs/historia/`, empezando por las fuentes de las épocas (`data/epocas.json`) y de la demografía (`04-hierro-castreno/sociedad-y-demografia.md`).
2. Abrir cada texto completo, comprobar que respalda lo que se le atribuye y corregir título, autoría, páginas y etiqueta de certeza.
3. Poner `"verificada": true` solo en las fuentes leídas de verdad, y anotar en `docs/diario.md` qué se comprobó.
4. Prioridad para el director de eventos (Roma): Orosio V.5.12 (cifras de la batalla de Bruto) y VI.21 (foso del Medulio: 15 millas frente a las 18 de Floro), Mela III.11 (*Turris Augusti*), Silio Itálico, *Punica* III 344–353 (ya cotejado en latín en The Latin Library el 15-12-2026), y la cronología de Paulo Fabio Máximo (Diccionario Biográfico de la RAH). También los museos de Ourense y Viladonga (puñales de antenas, tipo Cariño).
5. Fauna de los castros (para los meses del ganado y el reparto del rebaño de `data/economia.json`): Fernández Rodríguez (1996), *Férvedes* 3: 201–216 (número coordinado por Ramil Rego y Fernández Rodríguez), en `https://portalcientifico.unileon.es/documentos/5f94cd0d2999521ddf0b9e02`; el número de *Estudios Humanísticos. Historia* en `https://revpubli.unileon.es/ojs/index.php/EEHHHistoria/issue/download/470/50`; `https://dialnet.unirioja.es/descarga/articulo/6528860.pdf` (devolvió 503); y el estudio del castro de Punta de Cantodorxo, O Grove (*Gallaecia* 17, 1998: 177–198; ovicaprinos ≈ 60 % en castros costeros, sin verificar). Buscar edades de sacrificio y cualquier indicio de estación (partos, matanza, esquileo, estabulación).
6. Lengua, habla y música (`docs/historia/guia-de-habla.md` y `docs/codice/lengua-y-habla.md`, 15-12-2026):
   - el Diccionario de la RAE (`dle.rae.es`, bloqueado), para cotejar las acepciones de la guía de habla; el tomo C–F del DCECH (Corominas y Pascual) llegó cortado desde archive.org (faltan *domingo*, *fanega* y *esclavo*);
   - Luján, «Language and writing among the Lusitanians» (2019), en `docta.ucm.es` (bloqueado), y Luján (2009) en `www.racv.es/files/07_Lujan.pdf` (no respondió) y Dialnet 3155550 (cortó la conexión): si el lusitano es o no celta;
   - la inscripción de Portas (Pontevedra) del mapa 2 de Vallejo (2021): qué forma indígena conserva (EDH o HEpOL);
   - (16-12) composición de la leche de vaca, oveja y cabra y de la carne (kcal por litro y por kilo) en la base del USDA o en las tablas de la FAO, para `un-ano-en-castrolandin.md` §3.7; y McConnell et al. (2020), *PNAS* 117: 15443–15449 (`www.pnas.org`, bloqueado), para la fecha del Okmok (P7);
   - arqueología musical: el TFG de arqueología del sonido de la Hispania céltica (`zaguan.unizar.es/record/85113`), Jiménez Pasalodos (2021) en `uvadoc.uva.es`, `ler.letras.up.pt/uploads/ficheiros/12937.pdf` y Downey (1993) sobre las trompas irlandesas (`historicbrass.org`), todos bloqueados; buscar en ellos cualquier instrumento sonoro de un castro del Noroeste.

**Actualización del 15-12-2026:** ya se leen desde la nube LacusCurtius (`penelope.uchicago.edu`), Perseus (`www.perseus.tufts.edu`), The Latin Library y la.wikisource.org, así que los textos clásicos del punto 4 se pueden cotejar allí; livius.org y topostext.org siguen bloqueados.

Alternativa sin el PC: permitir en el entorno de la nube estos dominios, que la revisión del 9-12-2026 encontró bloqueados: thelatinlibrary.com, livius.org, attalus.org, la.wikisource.org, edh.ub.uni-heidelberg.de, edh-www.adw.uni-heidelberg.de, dbe.rah.es, musarqourense.xunta.gal, viladonga.xunta.gal, revistas.uam.es, uvadoc.uva.es, portalcientifico.unileon.es y revpubli.unileon.es; y, para el calendario agrario y la composición de alimentos, fdc.nal.usda.gov, api.nal.usda.gov, www.ars.usda.gov, www.bedca.net, ria.asturias.es, link.springer.com, estudiosgallegos.revistas.csic.es, www.mapa.gob.es, www.usc.gal, cultures.alladixital.org, ressources.ciheam.org, www.fao.org y semanticscholar.org. Es una decisión del director (ajustes del entorno).

7. Indumentaria y aspecto (`docs/historia/04-hierro-castreno/indumentaria-y-aspecto.md`, 16-12-2026). Webs bloqueadas desde la nube:
   - González-Ruibal 2004, *e-Keltoi* 6, en `minds.wisc.edu` o `dc.uwm.edu`;
   - Ríos González 2021–2022, *Portvgalia*, en `ojs.letras.up.pt`;
   - las fíbulas de Ponte, en `csarmento.uminho.pt`;
   - el trabajo de máster de 2012 sobre las estatuas de guerreros, en `zaguan.unizar.es`;
   - los textiles de Hallstatt, en `nhm.at`;
   - *Archaeological Textiles Review*, en `tidsskrift.dk`;
   - `pt.wikipedia.org`.
   
   Comprobar sobre todo las estatuas de guerreros (ropa, torques, *viriae*), las fíbulas y los tintes, hoy [SIN VERIFICAR].

8. Los *Cileni* y Castrolandín (`docs/historia/pueblos-y-onomastica.md` §2.6, 16-12-2026). Webs bloqueadas desde la nube:
   - la ficha de *Aquae Celenae* en Pleiades (`pleiades.stoa.org`, lugar 236333);
   - la ficha del ara a *Edovius* del Museo de Pontevedra (`museo.depo.gal`), para saber si es de Caldas;
   - `gl.wikipedia.org` («Aquis Celenis»);
   - un artículo de *Espacio, Tiempo y Forma* sobre Caldas (`revistas.uned.es`) y otro de *ArqueoWeb* (`webs.ucm.es/info/arqueoweb/pdf/7-2/gonzalez.pdf`).

   Comprobar sobre todo los límites del territorio de los *Cileni* (Pérez Losada 2002, probablemente en *Brigantium* 13 [SIN VERIFICAR]; Sáez Taboada 2002) y las millas del Itinerario de Antonino entre *Turoqua*, *Aquis Celenis* e *Iria*.

9. Siega, trilla e insectos de verano (`04-hierro-castreno/economia-dieta-y-calendario.md`, «Respuestas a Uxía», 16-12-2026). Webs bloqueadas o protegidas desde la nube:
   - el artículo de *Agricultura* (MAPA) 2002, n.º 837: 228–230, sobre la escanda y las *mesorias* (`www.mapa.gob.es`), y «La escanda: su origen, su cultivo» (`digibuo.uniovi.es`, handle 10651/43507);
   - Sigaut (1978 y 1985) en Persée (verificación humana) y Peña-Chocarro (1996, *Hulled Wheats*, IPGRI);
   - el folleto de Viladonga en `www.cultura.gal` (hoces de hierro: ¿de qué fase?);
   - el trabajo de 2021 de *Graellsia* sobre los ortópteros de la colección de Lourizán (`graellsia.revistas.csic.es`), para saber qué grillos y saltamontes viven en el valle del Umia y cuándo cantan;
   - el latín de Plinio, *NH* XVIII (siega y trilla), en la edición de Mayhoff, para fijar el número de párrafo.

7. Música e instrumentos (Iria y Uxía, 16-12-2026): siguen bloqueadas desde la nube `cimmedieval.com`, `commons.wikimedia.org` (las miniaturas de las *Cantigas*), `cultura.deputacionlugo.gal`, `www.culturagalega.gal`, `www.diariodepontevedra.es`, `gl.wikipedia.org` y `cervantesvirtual.com`. Sirven para cotejar las fechas de los instrumentos y la gaita de Campañó. El catálogo del Consello da Cultura Galega (`consellodacultura.gal`) se abrió el 16-12.
8. Agua de Castrolandín (Xoán, 16-12-2026): cotejar con la red hidrográfica del IGN (o la de Augas de Galicia) los cauces que `tools/render/cauce.py` saca del relieve. Hoy: cabecera de arroyo a unos 120 m al norte de la croa (menos de 1 km² de cuenca, quizá seca en verano), arroyo de unos 7 km² a unos 270 m al sur-sureste y un río de más de 20 km² a unos 875 m al oeste (¿el Gallo?, sin comprobar). Desde la nube, OpenStreetMap devuelve 403. Pasar lo comprobado a `docs/historia/castros/castrolandin.md` (fila «Distancia al agua permanente»).

9. Roma y territorio del castro (Iria, 16-12-2026: `05-roma/` y `04-hierro-castreno/territorio-del-castro.md`). Bloqueadas o caídas desde la nube:
   - Fábrega y Parcero 2007 (`archcalc.cnr.it`), sobre visibilidad y territorio;
   - la ficha del Museo Arqueolóxico de Ourense sobre la tésera de Castromao (`musarqourense.xunta.gal`);
   - Sánchez-Palencia, «El oro hispano» (`um.es`), y Parcero 2000 (`tp.revistas.csic.es`, no respondió);
   - las monedas de la *caetra* en OMNI (`wikimoneda.com`) y los campamentos de *Brocar* (`publicaciones.unirioja.es`);
   - Apiano, *Iberia* 73, en `livius.org` y `cts.perseids.org` (Bruto en el Limia), y el artículo 8086812 de Dialnet (error 503 ese día);
   - también `revistaseug.ugr.es`, `uvadoc.uva.es` y `publicacions.iec.cat`.
   Sirven para cerrar las [SIN VERIFICAR] de esos archivos (fecha de la vía XIX, cronología de la *caetra*, campamentos cerca de Cuntis).
10. Decoración y objetos personales (Iria, 16-12-2026: `04-hierro-castreno/decoracion-y-objetos-personales.md`). Bloqueadas desde la nube:
   - `revistas.uvigo.es` (*Minius*, Carballo Arceo 1996, sobre la fecha de la decoración en piedra);
   - `musarqourense.xunta.gal`, `nhm-wien.ac.at` (los sacos de Hallstatt) y `academia.gal` (*goxo* y *patela* en el diccionario de la RAG);
   - `hortosurbanos.deputacionlugo.org`, y `minds.wisc.edu` y `dc.uwm.edu` (*e-Keltoi*, González-Ruibal 2004).
   Sirven para fechar la decoración castreña y fijar las capacidades de los recipientes.
11. Vida de la cubierta y de los postes de la cabaña (Iria, 16-12-2026, revisión de `data/construccion.json`). Bloqueadas desde la nube: `link.springer.com` y `livrepository.liverpool.ac.uk` (Mytum y Meek 2020, *Archaeological and Anthropological Sciences*, doi 10.1007/s12520-020-01028-y: según el buscador, casas reconstruidas de Castell Henllys en pie 15 y 21 años, Butser 13 y St Fagans hasta 20; [SIN VERIFICAR]). Buscar también Zimmermann (1998), *Pfosten, Ständer und Schwelle*, sobre cuánto dura un poste de roble hincado. Sirven para afinar `componentes.postes` (15 años, 10–25) y `componentes.cubierta` (12, 8–20).
12. Necesidades de la persona (Iria, 16-12-2026, contrato de necesidades §20 y `04-hierro-castreno/trabajo-tiempos-y-rendimientos.md` §10). Bloqueadas desde la nube: `www.aemet.es` (valores normales mensuales de Santiago Aeropuerto, estación 1428: media y mínima media de cada mes, para cambiar las temperaturas interpoladas de `data/necesidades.json`) y `www.fao.org` (FAO/OMS/ONU 2004, *Human energy requirements*, anexo de factores de actividad física, para anclar la dureza de las tareas). Si se puede, también las mediciones de temperatura dentro de casas redondas experimentales (Butser, Castell Henllys).

## 5. ⏳ Bajar la nube LiDAR de Castrolandín (5 minutos, a mano en el navegador)

Para medir el parapeto, el foso y los muros reales en vez de reconstruirlos, hace falta la nube de puntos LiDAR del PNOA. Con el MDT de 5 m del IGN que usan hoy los renders, un parapeto de 1,5 m apenas se nota. El Centro de Descargas del CNIG la ofrece gratis (CC BY 4.0, como el resto de datos del IGN), pero su descarga lleva una protección contra programas automáticos, así que desde la nube no se puede bajar (comprobado el 14-12-2026).

1. Abre https://centrodedescargas.cnig.es/CentroDescargas/catalogo.do?Serie=LIDA3 (PNOA-LiDAR, tercera cobertura).
2. Busca por municipio (Cuntis) o por coordenadas (42,6368 N; 8,5523 O). El archivo es **`PNOA-2024-GAL-536-4721-H29-NPC01.LAZ`** (2024, 5 puntos por m², 53,69 MB).
3. Pulsa el icono de descarga y acepta la licencia.
4. Para que lo use la nube, adjúntalo en el chat con Claude. Si no se puede, guárdalo en el PC; la primera sesión de Claude Code allí lo procesará.

Alternativa más antigua y menos densa: `PNOA-2015-GAL-W-536-4722-ORT-CLA-COL.LAZ` (segunda cobertura, en la serie LIDA2).

Qué se hará con él: un relieve de 0,5 m del cerro, perfiles medidos del parapeto y del foso para la ficha `docs/historia/castros/castrolandin.md`, y la escena de `tools/render/` sobre el relieve real.

## 6. 💤 Bajar los originales de audio de Freesound (cuando el sonido entre en Unreal)

La muestra de sonido (`docs/audio/`) usa las vistas previas públicas de Freesound, comprimidas a 128 kb/s. Para el juego hacen falta los **originales sin comprimir** (WAV o FLAC), y Freesound solo los deja bajar con una **cuenta gratuita** (el estudio no crea cuentas: `CLAUDE.md`, límites).

1. Si te parece bien, crea una cuenta gratuita en https://freesound.org. Si prefieres no hacerlo, se sigue con las vistas previas y con grabaciones propias.
2. Con la sesión abierta, baja cada sonido de la lista «Muestra: sí» de `docs/audio/fuentes.md` con el botón *Download*.
3. Guárdalos en el PC (no en el repositorio: pesan mucho); la sesión de Claude Code en el PC los importará a Unreal.

Alternativa sin cuenta: la API de Freesound también exige registrarse. Sin originales, las vistas previas valen para prototipos, no para el juego final.

Pendiente también, sin prisa: **grabaciones propias** de lo que no existe con licencia libre (molino de vaivén de piedra, telar de pesas, lluvia sobre paja, murmullo de pueblo sin palabras). Se propondrán al director con su coste en la fase de pulido.

## 7. 💤 Arte en el PC: licencias, MetaHuman, vegetación y luz (Xoán, biblia visual §5.4; 16-12-2026)

Para una sesión de Claude Code en el PC, salvo el punto 5, que es opcional y a mano:
1. **Licencias, antes de descargar nada.** Leer el EULA de Unreal en lo que toca a MetaHuman y la licencia estándar de Fab para Megascans, y anotarlos en `docs/licencias.md`. Según la prensa, MetaHuman es gratis por debajo de 1 M$ desde la 5.6 y Megascans vuelve a ser gratis desde noviembre de 2026. Está [SIN VERIFICAR] porque desde la nube no abren fab.com, cgchannel.com ni digitalproduction.com.
2. **Cara de prueba con MetaHuman.** Instalar el plugin y hacer una cara con la estatura de la biblia: 155 cm las mujeres y 163 cm los hombres de media.
3. **Inventario de especies en Fab, cada una con su licencia:** *Quercus robur*, *Ulex*, *Cytisus*, *Erica*, *Calluna*, *Pteridium*, *Alnus*, *Corylus*, *Fraxinus*, *Salix*, *Rubus* y *Sambucus*.
4. **Prueba de luz en Unreal.** Una cabaña de 4 m cuya única luz sean la puerta y el hogar, con humo bajo el cono. Medir el coste de Lumen y de la niebla volumétrica: es la base del presupuesto de rendimiento de Antía.
5. **Opcional, a mano: fotogrametría** de las piedras de Castrolandín, si alguien puede ir a Cuntis. Hacen falta 200–400 fotos con el móvil, con luz nublada y sin tocar nada.
6. **Red de la nube.** `www.fab.com` no resolvía desde la nube aunque está permitido (0020 §3), y `www.metahuman.com` no está permitido. Se propondrá al director.

## 8. ✅ Hacer público el repositorio en GitHub (hecho el 16-12; 0032 §1)

Con el repositorio público, las comprobaciones automáticas (CI) son gratis y sin límite de minutos, también en Windows. El estudio no puede hacerlo desde la nube: el proxy no deja cambiar los ajustes del repositorio. Ya está preparado: no hay claves, correos ni tu nombre en el historial, y `LICENSE.md` deja claro que todos los derechos son tuyos.
1. En github.com, abre el repositorio JUEGO-CELTA → **Settings** (arriba a la derecha, la rueda dentada) → pestaña **General**.
2. Baja hasta el final, a **Danger Zone** → **Change repository visibility** → **Change to public**.
3. GitHub pide confirmar varias veces; al final escribe el nombre del repositorio. Si te pide la contraseña o el código de verificación, es normal.
4. Avísanos en el chat. El estudio relanza la CI y comprueba que pasa en Linux y Windows.

Si lo prefieres privado, la alternativa es subir el límite de gasto en **Settings → Billing and licensing → Budgets and alerts** y revisar la tarjeta en **Payment information**.
