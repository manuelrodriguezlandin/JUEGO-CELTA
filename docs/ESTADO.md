# Estado del proyecto

_Lo primero que lee cada sesión. Breve y al día._

**Fase actual:** 0 · Cimientos (en curso)
**Última actualización:** 2026-12-09

## Resumen de la última sesión (2026-12-09, continuación automática)

- Núcleo `galsim` (C++20): azar reproducible, calendario, coma fija Q32.32 (ADR 0005), guardar/cargar (formato v3), interfaz C para Unreal, registro de sucesos, lector JSON propio (ADR 0006), épocas (`load_epochs`) y **registro de personas**. CI en GCC, Clang + detectores y MSVC.
- **Nuevo: demografía de fondo provisional** (ADR 0007): `data/demografia.json` (tabla de vida y fecundidad de la biblia, con fuentes) y `DemographySystem` en el núcleo (muertes, parejas, nacimientos, viudez). `galsim --castro 150 --exportar sim.json` y **informe HTML** `tools/informe_simulacion.py` → `docs/informes/simulacion.html`: con 20 semillas, **20 de 20** partidas dentro de todos los rangos de la biblia (e0 25, 6,3 hijos, +0,47 % anual sin crisis). 100 años en 0,2 s.
- **Nuevo: nombres de persona** documentados (lista A de la biblia) en `data/nombres.json`, con fuentes, validador y cargador `galsim::load_names` (sorteo ponderado y reproducible; solo épocas del Hierro: antes no se conoce ningún nombre). Aún no se asignan a las personas (espera a H1.3).
- **Nuevo: cultivos, ganado, calendario y economía** (H1.2) en `data/cultivos.json`, `data/ganado.json`, `data/calendario.json` y `data/economia.json`, con certeza y fuentes, validador y cargadores `galsim::load_farming` y `galsim::load_economy`. Solo datos; las mecánicas de trabajo y comida esperan a H1.1/H1.5.
- **Prueba de robustez:** 300 partidas guardadas y 900 archivos de datos corrompidos al azar se rechazan limpiamente o siguen funcionando, sin fallos con los detectores de memoria.
- **Calendario con fuentes:** la investigación encontró etnografía gallega (Saavedra 2018, Teira-Brión 2022, Izco et al. 2006, García Ramos 1909, Punta dos Prados) que respalda la práctica de 13 de las 26 tareas, pero ningún mes para la Edad del Hierro; las otras 13 siguen como equilibrio provisional. Las 3300 kcal/kg del grano cuadran con la tabla del USDA. Tres propuestas sobre el calendario (mijo en mayo–junio, doble cosecha, calendario de la escanda) en `pendientes.md` para la ronda de trabajo y alimentación.
- **Revisión histórica de los datos nuevos aplicada:** sin anacronismos ni fallos graves. Salen 3 nombres lusitanos (Avelea, Ullea, Cilea) y 4 pasan a «pendientes de verificar»; quedan 12 nombres (7 de hombre, 5 de mujer), solo en Hierro II y fase final (Hierro I, pendiente del director). La escanda, cereal principal de la Galicia atlántica (el trigo desnudo, del interior). Las tareas del calendario sin fuente pasan a equilibrio provisional. Citas de fuentes corregidas.
- **Prueba de oro ampliada:** un castro de 150 personas con los datos reales de demografía debe dar la misma huella en GCC, Clang y MSVC.
- **Interfaz C para Unreal:** ya puede crear un castro con demografía (`galsim_world_create_castro`) y consultar parejas (`galsim_world_partner`), con prueba de guardar → cargar → continuar idéntico.
- **Comprobación automática del criterio de H1.4** en el informe (`--comprobar`): con 100 partidas de 50 años, las medidas del conjunto quedan 8 de 8 en los rangos de la biblia y hay 0 casos absurdos, pero solo 93 de 100 partidas tienen el crecimiento en rango (se pide 95): es azar normal de una aldea pequeña (83 con 100 personas, 98 con 300). Propuesta de cómo medirlo en `pendientes.md` (va con la hoja de ruta, H0.5).
- **Rendimiento medido** (compilación optimizada, 100 años): castro de 150 → 0,02 s; oppidum de 1500 → 0,24 s (10 482 personas en total); 5000 → 1,0 s. Muy por debajo del objetivo de H1.7 (< 60 s).
- **Biblia histórica revisada entera** (H0.2): aplicadas las revisiones de 01–05, cronología, paleoambiente, zonas, fuentes clásicas y pueblos (entre otras: centeno no prerromano, molino rotatorio raro en Hierro II, foso del Medulio 15/18 millas, lougeos astures, *Intercatia*). Quedan solo fuentes que la nube no puede abrir (`docs/tareas-pc.md` §4).
- Aviso de la revisión: la e0 ≈ 25 de las analogías ya incluye las crisis; hay que calibrar la demografía de fondo antes de añadir crisis (`sociedad-y-demografia.md`, *Ojo al doble recuento*; añadido a la pregunta de crisis en `pendientes.md`).
- Ronda 1 registrada (ADR 0004). Ronda 2 (prototipo) pendiente del director.
- Tarea programada "Continuar proyecto Lethes" cada 2 h. Nota: los subagentes pueden agotar el límite de uso de 5 h; si uno se corta, reanudarlo con SendMessage cuando se renueve.

## Siguientes objetivos (en orden)

1. **Ronda 3 preparada** (`docs/diseno/personas-opciones.md`: necesidades, emociones y personalidad, habilidades, parejas y residencia, crisis, salud y relaciones, con opciones y recomendación). Plantearla en cuanto llegue la ronda 2; mientras, no integrar nada de diseño.
2. **H0.4 Ronda 2** → registrar respuestas en `docs/decisiones/` cuando lleguen.
3. **H1.1 Documento de diseño de personas y ciclo de vida** (tras las rondas 2 y 3).
4. Técnico sin dependencias mientras tanto: casi todo lo que queda depende del director. Candidato menor: etnografía ganadera y fauna de castros para los meses del ganado; buscado el 9-12 sin éxito (las fuentes están en webs bloqueadas o caídas; lista y pista de Cantodorxo en `tareas-pc.md` §4, paso 5). No insistir desde la nube. Las herramientas como datos esperan a la fase de construcción y herramientas (su orden lo confirma el director); los oficios, a la pregunta 4 de la ronda 2 (reparto de tareas).

## Bloqueos

- Ronda 2 del director (castro base, año de inicio, vecinos, tareas por sexo y edad, nombre): `docs/decisiones/pendientes.md`. No bloquea 1 y 2.
- H0.6: especificaciones del PC del director (`docs/tareas-pc.md` §1).

---

## Hoja de ruta

El orden de las fases posteriores a la 1 se confirma con el director. Cada hito termina con una demo: qué ha cambiado, cómo probarlo y en qué fijarse.

### Fase 0 · Cimientos

| Hito | Criterio de aceptación (medible) | Estado |
|---|---|---|
| H0.1 Estructura y memoria | Existen todos los archivos de `<memoria>` de `CLAUDE.md`; `vision.md` es copia literal | ✅ |
| H0.2 Biblia histórica inicial | 10 documentos de `docs/historia/README.md` escritos; cada afirmación con etiqueta de certeza; cada fuente citada consultada; revisión del subagente `revisor-historico` sin hallazgos de gravedad alta | ✅ revisión aplicada; fuentes solo legibles desde el PC en `tareas-pc.md` §4 |
| H0.3 Decisión técnica y núcleo | ADR registrados; núcleo compila sin avisos y pasa las pruebas en Linux y Windows (CI verde) | ✅ |
| H0.4 Entrevistas con el director | Rondas 1 (pilares, nombre, idiomas) y 2 (prototipo) respondidas y en `docs/decisiones/` | 🔄 ronda 1 ✅ |
| H0.5 Hoja de ruta aprobada | El director da el visto bueno a esta hoja de ruta (o la ajusta) | ⏳ |
| H0.6 Hardware del PC | Especificaciones del PC anotadas y valoradas frente a UE 5.8 (`docs/tareas-pc.md` §1) | ⏳ |

### Fase 1 · Prototipo jugable "vida en el castro"

**1A · Simulación sin gráficos (en la nube)**

| Hito | Criterio de aceptación (medible) |
|---|---|
| H1.1 Diseño de personas y ciclo de vida | `docs/diseno/` con personas, ciclo de vida, trabajo y alimentación, relaciones; aprobado por el director |
| H1.2 Datos de la comunidad | `data/` con demografía, cultivos, ganado, calendario estacional y oficios, todo con certeza y fuente; `validar_datos.py` en verde |
| H1.3 Personas | Cada persona tiene edad, sexo, salud, necesidades, emociones, personalidad y habilidades que mejoran con la práctica; pruebas de cada regla y de determinismo |
| H1.4 Ciclo de vida | Parejas, nacimientos, envejecimiento, enfermedad y muerte. En 100 simulaciones de 50 años con semillas distintas: ≥ 95 % sin extinción ni crecimiento anual medio fuera del rango de la biblia; esperanza de vida al nacer y a los 15 años, mortalidad infantil, edad al primer hijo e intervalo entre nacimientos dentro de los rangos de `docs/historia/04-hierro-castreno/sociedad-y-demografia.md`; 0 casos absurdos (comprobados automáticamente: padres más jóvenes que sus hijos, parejas con menores, edades imposibles) |
| H1.5 Trabajo y alimentación por estaciones | Calendario agrícola-ganadero según la biblia; las reservas de comida siguen el ciclo anual; un año de mala cosecha causa escasez y más mortalidad pero no la extinción en ≥ 90 % de las simulaciones |
| H1.6 Relaciones, cooperación y conflicto | Parentesco, amistad, rivalidad; ayuda mutua y disputas con causas trazables (cada conflicto se puede explicar desde el registro de sucesos) |
| H1.7 Informe legible y demo | Página HTML con gráficas (pirámide de población, nacimientos y muertes por año, comida, oficios) y biografías de ejemplo; 100 años de un castro del tamaño documentado en < 60 s en la nube |

**1B · Unreal (en el PC del director)**

| Hito | Criterio de aceptación (medible) |
|---|---|
| H1.8 Integración | Proyecto UE 5.8 con el núcleo enlazado; compila en el PC; pruebas del núcleo pasan con MSVC |
| H1.9 Zona pequeña | Un terreno real de unos 2 × 2 km con el castro; las personas se mueven según la simulación; fotogramas por segundo dentro del objetivo fijado con el hardware del PC |
| H1.10 Organizador ⇄ individuo | Cambio de vista en < 1 s sin pausar la simulación; en modo individuo, la persona sigue sujeta a las mismas reglas que el resto |

### Fases siguientes (orden a confirmar con el director)

| Fase | Objetivo | Criterio orientativo |
|---|---|---|
| 2 · Construcción y herramientas | Construcción bloque a bloque con piedra irregular; herramientas cuya calidad depende de quién las hace | Reproducir en el juego una casa y un tramo de muralla de un yacimiento de referencia con sus medidas y materiales |
| 3 · Mapa real y mundo vivo | Galicia 1:1 con relieve, costa, ríos y vegetación por época; simulación por niveles de detalle | Mapa completo cargable; cambiar el foco entre comunidades sin incoherencias de población ni recursos |
| 4 · Economía, recursos y comercio | Producción, excedentes, intercambio con muchas variables | Precios/intercambios explicables por las variables; sin bucles de riqueza infinita en 200 años simulados |
| 5 · Política, alianzas y diplomacia | Relaciones entre comunidades, parentesco y prestigio | Alianzas y rupturas con causas trazables |
| 6 · Guerra | Combate entre Mount & Blade y Total War | Batalla de prueba con bajas, moral y terreno coherentes |
| 7 · Eras, transiciones y Roma | Transiciones graduales y director de eventos histórico | Los sucesos romanos se activan en ventanas coherentes y se puede sobrevivir con estrategias realistas |
| 8 · Dificultad, velocidad y época de inicio | Elección de época, dificultad y velocidad del tiempo | Cada época de inicio jugable 50 años sin anacronismos detectados por el revisor |
| 9 · Pulido | Sonido, interfaz, rendimiento, localización | Objetivos de rendimiento cumplidos en el PC de referencia |
