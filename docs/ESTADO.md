# Estado del proyecto

_Lo primero que lee cada sesión. Breve y al día._

**Fase actual:** 0 · Cimientos (en curso)
**Última actualización:** 2026-12-10

## Resumen de la última sesión (2026-12-09, continuación automática)

- **Nuevo (10-12): cada persona simulada tiene nombre.** `NamingSystem` sortea uno de la lista documentada (`data/nombres.json`) según su sexo y la época; no hay nombres antes del Hierro. Sale en la exportación (`nombre`), en las biografías del informe («Ammia (mujer n.º 195), hija de Apana…») y en la interfaz C (`galsim_world_person_name`). No cambia quién nace ni quién muere (H1.4 sigue cumpliendo). Cómo se elige el nombre de cada niño queda para el diseño de personas.
- **Respuesta del director (9-12, noche) → [ADR 0008](decisiones/0008-ronda-2-prototipo-y-directrices.md).**
  - Ronda 2 aceptada: Castrolandín, 300 a. C., vecinos simplificados, tendencias por sexo y edad, y *Lethes: Terra Castrexa*.
  - Las tasas de natalidad y mortalidad varían por castro según recursos, conflictos y medicina.
  - La aldea puede extinguirse, crecer o dividirse para fundar otro asentamiento.
  - Oficios según capacidad y necesidad, transmitidos por familia o aptitud; una persona especialista en curar en cada castro.
  - Animales con el mismo realismo que las personas, y todas las fuentes de alimento.
  - Reconstrucción precisa de los castros reales.
  - Mijo en mayo–junio; nombres también en Hierro I (como reconstrucción más débil).
  - Dominios en latín permitidos.
  - Ronda 3 planteada en `decisiones/pendientes.md`.
- **Investigación nueva, revisada por `revisor-historico`:**
  - Ficha de Castrolandín (`historia/castros/castrolandin.md`). Lo leído no muestra estructuras anteriores al s. II a. C., así que en el 300 a. C. quizá no existía. Población documentada: ninguna; por analogía, 25–60 personas.
  - Caza, pesca, recolección y fauna (`historia/04-hierro-castreno/caza-pesca-recoleccion-y-fauna.md`). La caza es poca donde hay hueso (≈ 3 % de la carne); la bellota está en todos los yacimientos; las legumbres, confirmadas en As Laias (ss. IV–III a. C.).
  - Corregidas citas de otros documentos (Cantodorxo está en O Grove; Fernández Rodríguez 1996 es de un solo autor).
  - Ronda 4 planteada.
- **Investigación del 10-12, revisada:**
  - Salud, medicina y curación (`historia/04-hierro-castreno/salud-medicina-y-curacion.md`): dolencias por analogía (no hay esqueletos), las fuentes clásicas leídas en el original (Estrabón, Plinio, Floro, Orosio, Silio), las saunas y las divinidades termales (romanas), sin druidas documentados en Hispania, y una propuesta para la persona que cura marcada como equilibrio.
  - Oficios y artesanía (`historia/04-hierro-castreno/oficios-y-artesania.md`): oficios con aprendizaje y tareas domésticas. El oro se desarrolla en los ss. II–I a. C., así que en el 300 a. C. sería raro; solo lana (el lino, sin verificar); la sal llega de la costa.
- Núcleo `galsim` (C++20): azar reproducible, calendario, coma fija Q32.32 (ADR 0005), guardar/cargar (formato v3), interfaz C para Unreal, registro de sucesos, lector JSON propio (ADR 0006), épocas (`load_epochs`) y **registro de personas**. CI en GCC, Clang + detectores y MSVC.
- **Nuevo: demografía de fondo provisional** (ADR 0007): `data/demografia.json` (tabla de vida y fecundidad de la biblia, con fuentes) y `DemographySystem` en el núcleo (muertes, parejas, nacimientos, viudez). `galsim --castro 150 --exportar sim.json` y **informe HTML** `tools/informe_simulacion.py` → `docs/informes/simulacion.html`: con 20 semillas, **20 de 20** partidas dentro de todos los rangos de la biblia (e0 25, 6,3 hijos, +0,47 % anual sin crisis). 100 años en 0,2 s.
- **Nuevo: nombres de persona** documentados (lista A de la biblia) en `data/nombres.json`, con fuentes, validador y cargador `galsim::load_names` (sorteo ponderado y reproducible; solo épocas del Hierro: antes no se conoce ningún nombre). Desde el 10-12 se asignan a las personas (`NamingSystem`).
- **Nuevo: cultivos, ganado, calendario y economía** (H1.2) en `data/cultivos.json`, `data/ganado.json`, `data/calendario.json` y `data/economia.json`, con certeza y fuentes, validador y cargadores `galsim::load_farming` y `galsim::load_economy`. Solo datos; las mecánicas de trabajo y comida esperan a H1.1/H1.5.
- **Prueba de robustez:** 300 partidas guardadas y 900 archivos de datos corrompidos al azar se rechazan limpiamente o siguen funcionando, sin fallos con los detectores de memoria.
- **Calendario con fuentes:** la investigación encontró etnografía gallega (Saavedra 2018, Teira-Brión 2022, Izco et al. 2006, García Ramos 1909, Punta dos Prados) que respalda la práctica de 13 de las 26 tareas, pero ningún mes para la Edad del Hierro; las otras 13 siguen como equilibrio provisional. Las 3300 kcal/kg del grano cuadran con la tabla del USDA. Tres propuestas sobre el calendario (mijo en mayo–junio, doble cosecha, calendario de la escanda) en `pendientes.md` para la ronda de trabajo y alimentación.
- **Revisión histórica de los datos nuevos aplicada:** sin anacronismos ni fallos graves. Salen 3 nombres lusitanos (Avelea, Ullea, Cilea) y 4 pasan a «pendientes de verificar»; quedan 12 nombres (7 de hombre, 5 de mujer), solo en Hierro II y fase final (Hierro I, pendiente del director). La escanda, cereal principal de la Galicia atlántica (el trigo desnudo, del interior). Las tareas del calendario sin fuente pasan a equilibrio provisional. Citas de fuentes corregidas.
- **Prueba de oro ampliada:** un castro de 150 personas con los datos reales de demografía debe dar la misma huella en GCC, Clang y MSVC.
- **Interfaz C para Unreal:** ya puede crear un castro con demografía (`galsim_world_create_castro`) y consultar parejas (`galsim_world_partner`), con prueba de guardar → cargar → continuar idéntico.
- **Comprobación automática del criterio de H1.4** en el informe (`--comprobar`), con el criterio de ADR 0008: con 100 partidas de 50 años, **cumple**. 100 de 100 aldeas ni se extinguen ni se disparan, las 8 medidas del conjunto quedan en los rangos de la biblia y no hay ningún caso absurdo.
- **Rendimiento medido** (compilación optimizada, 100 años): castro de 150 → 0,02 s; oppidum de 1500 → 0,24 s (10 482 personas en total); 5000 → 1,0 s. Muy por debajo del objetivo de H1.7 (< 60 s).
- **Biblia histórica revisada entera** (H0.2): aplicadas las revisiones de 01–05, cronología, paleoambiente, zonas, fuentes clásicas y pueblos (entre otras: centeno no prerromano, molino rotatorio raro en Hierro II, foso del Medulio 15/18 millas, lougeos astures, *Intercatia*). Quedan solo fuentes que la nube no puede abrir (`docs/tareas-pc.md` §4).
- Aviso de la revisión: la e0 ≈ 25 de las analogías ya incluye las crisis; hay que calibrar la demografía de fondo antes de añadir crisis (`sociedad-y-demografia.md`, *Ojo al doble recuento*; añadido a la pregunta de crisis en `pendientes.md`).
- Ronda 1 registrada (ADR 0004). Ronda 2 (prototipo) pendiente del director.
- Tarea programada "Continuar proyecto Lethes" cada 2 h. Nota: los subagentes pueden agotar el límite de uso de 5 h; si uno se corta, reanudarlo con SendMessage cuando se renueve.

## Siguientes objetivos (en orden)

1. **Ronda 3** (necesidades, emociones y personalidad, parejas, intervención en los oficios, fundar otro asentamiento): planteada en `decisiones/pendientes.md`; registrar las respuestas cuando lleguen.
2. **Ronda 4** (Castrolandín en el 300 a. C., población inicial, especies sin restos, peso de la caza, peces que remontan el Umia): planteada en `decisiones/pendientes.md`. Depende de ella la situación de partida del prototipo (`scenario.hpp`).
3. **Datos (H1.2)** cuando responda a la ronda 4: fauna salvaje, alimentos silvestres, legumbres y oficios en `data/`, con validador y cargador. La base ya está investigada y revisada: `caza-pesca-recoleccion-y-fauna.md`, `oficios-y-artesania.md` y `salud-medicina-y-curacion.md`.
4. **H1.1 Documento de diseño de personas** en cuanto llegue la ronda 3.
5. Mejoras técnicas mientras tanto (el director lo autoriza: "seguir mejorando lo que ya existe").

## Bloqueos

- Rondas 3 y 4 del director: `docs/decisiones/pendientes.md`. Bloquean H1.1 y la situación de partida; no bloquean la investigación ni los datos.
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
| H0.4 Entrevistas con el director | Rondas 1 (pilares, nombre, idiomas) y 2 (prototipo) respondidas y en `docs/decisiones/` | ✅ (0004 y 0008) |
| H0.5 Hoja de ruta aprobada | El director da el visto bueno a esta hoja de ruta (o la ajusta) | ⏳ |
| H0.6 Hardware del PC | Especificaciones del PC anotadas y valoradas frente a UE 5.8 (`docs/tareas-pc.md` §1) | ⏳ |

### Fase 1 · Prototipo jugable "vida en el castro"

**1A · Simulación sin gráficos (en la nube)**

| Hito | Criterio de aceptación (medible) |
|---|---|
| H1.1 Diseño de personas y ciclo de vida | `docs/diseno/` con personas, ciclo de vida, oficios, trabajo y alimentación, animales, relaciones y fundación de asentamientos; aprobado por el director |
| H1.2 Datos de la comunidad | `data/` con demografía, cultivos, ganado, fauna salvaje, pesca y recolección, calendario estacional y oficios (con la especialista o el especialista en curar), todo con certeza y fuente; ficha de Castrolandín en `docs/historia/`; `validar_datos.py` en verde |
| H1.3 Personas | Cada persona tiene edad, sexo, salud, necesidades, emociones, personalidad y habilidades que mejoran con la práctica; los oficios se reparten por capacidad y necesidad del castro y se transmiten por familia o aptitud; siempre hay alguien que sabe curar o aprendiendo a hacerlo; pruebas de cada regla y de determinismo |
| H1.4 Ciclo de vida | Parejas, nacimientos, envejecimiento, enfermedad y muerte, con crisis calibradas (ADR 0008). En 100 simulaciones de 50 años **sin crisis**: ≥ 95 % sin extinción y sin bajar de la mitad ni pasar del triple de la población inicial. En el **conjunto** de partidas: crecimiento anual medio, esperanza de vida al nacer y a los 15 años, mortalidad infantil, edad al primer hijo e intervalo entre nacimientos dentro de los rangos de `docs/historia/04-hierro-castreno/sociedad-y-demografia.md`, también con crisis. Las tasas de cada castro varían con sus recursos, conflictos y cuidados. 0 casos absurdos (comprobados automáticamente: padres más jóvenes que sus hijos, parejas con menores, edades imposibles) |
| H1.5 Trabajo, alimentación y animales | Calendario agrícola-ganadero según la biblia; todas las fuentes de alimento (cultivos, ganado, caza, pesca de río, recolección y conservación); ganado como individuos (edad, sexo, salud, heridas, alimentación, crías y muerte) y fauna salvaje por poblaciones; las reservas siguen el ciclo anual; un año de mala cosecha causa escasez y más mortalidad pero no la extinción en ≥ 90 % de las simulaciones; el rebaño no se dispara ni se extingue sin causa en 50 años |
| H1.6 Relaciones, cooperación y conflicto | Parentesco, amistad, rivalidad; ayuda mutua y disputas con causas trazables (cada conflicto se puede explicar desde el registro de sucesos); un grupo puede separarse y fundar otro asentamiento, que pasa a ser un vecino |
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
