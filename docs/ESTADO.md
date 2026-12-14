# Estado del proyecto

_Lo primero que lee cada sesión. Breve y al día._

**Fase actual:** 0 · Cimientos (solo faltan H0.5 y H0.6, del director) y Fase 1 empezada (diseño, datos y núcleo)
**Última actualización:** 2026-12-14

## Resumen de la última sesión (12-12 y 14-12)

- **14-12 · Respuestas del director sobre residencia, casa, herencia y viudez** (ADR 0012): residencia 60/40 hacia la familia del hombre (aplicado: `residencia_con_la_mujer` = 0,4); empezar con los padres y casa propia después; cabeza de casa, el hombre mayor y luego su viuda; herencia variable por familia salvo costumbre del castro; la viuda conserva la casa y lo bien visto es que se vaya a la del nuevo marido; personas con memoria de lo vivido y de lo que pasa entre otros. Huérfanos, pendiente de confirmar.
- **14-12 · Petición del director:** ver simulación con gráficos mucho mejores que la maqueta de three.js, y un castro fiel a los planos de excavación y al relieve real; después, autonomía total para montar un estudio con varios agentes hacia un producto profesional.
- **14-12 · Renders con Blender y datos del IGN** (ADR 0013, `tools/render/`): relieve MDT05/MDT25 y ortofoto PNOA (hosts del IGN ya permitidos), planta de Castrolandín digitalizada de la ortofoto y cotejada con la fig. 25 de Parcero-Oubiña et al. 2009 (croa de 93 × 55 m, 0,41 ha), escena en Cycles con piedra hilada a hilada, paja por haces, robledal con avellano y aliso y fresno en los fondos de valle. Cuatro vistas y una hoja de comparación en `docs/capturas/render/`. La revisión histórica corrigió etiquetas y tres fallos de la escena (atrio, parapeto oeste, abedul). La maqueta de three.js queda archivada.
- **14-12 · Crónica en vídeo** (`tools/render/cronica.py`): 50 años de la partida de la fundación (semilla 42) sobre el render, con cada nacimiento, pareja, muerte y mudanza de Castrolandín con nombres y edades, la población de los dos castros y su gráfica. Es la salida real del núcleo; el render es fijo.
- **14-12 (tarde, tareas programadas) · Vuelo en órbita** (`docs/capturas/render/vuelo-castrolandin.mp4`, 14 s): 240 fotogramas de Cycles alrededor del castro, del oeste-suroeste al foso del este, con rótulo y nota de qué es dato. De paso se arreglaron dos defectos que solo se veían en movimiento: el borde cuadrado de la hierba y el foso que acababa en corte recto. EEVEE por software, probado y descartado (más lento que Cycles con esta escena).
- **14-12 (noche) · Personas, vacas y ovejas nuevas en el render** (`tools/render/creatures.py`, comparación en `docs/capturas/render/figuras-antes-ahora.jpg`): cuerpos con hombros, pelo largo, sayo oscuro abierto por delante en los hombres y vestidos de color en las mujeres (Estrabón III 3, 7), tres posturas, niños y ancianos; vacas de 1,08 m a la cruz con cuernos y papada; ovejas de 0,50 m, mochas las hembras. 28 personas (el grupo fundador) por el suelo pisado de la croa. Siguen siendo figuras sencillas para vistas de conjunto.
- **14-12 · Nombres:** ya no nacen homónimos de edad parecida en el mismo castro (la crónica en vídeo, regenerada). Pregunta «Homónimos» en pendientes.
- **14-12 · Tiempos y rendimientos del trabajo** (`historia/04-hierro-castreno/trabajo-tiempos-y-rendimientos.md`), con dos revisiones aplicadas (24 y 18 hallazgos): no hay medidas del Hierro del noroeste; por analogía, moler a mano lleva de 1,5 a 3 h al día por casa de 5 y una hectárea de cereal de invierno, 25–45 jornadas con bueyes o 40–90 a mano. Parámetros de equilibrio para H1.5 y siete preguntas en «Para rondas siguientes» (E3–E9 en `preguntas.html`). Ya se pueden llevar a `data/` el arado, la siega y los valores de equilibrio que no dependen de las preguntas; lo que depende de ellas espera.
- **14-12 · Estudio:** agentes nuevos en `.claude/agents/` (arte técnico, programador del núcleo, diseñador de sistemas, QA) y reglas de trabajo en `docs/estudio.md`. Ronda 7 (producción y gráficos) en `decisiones/pendientes.md` y todas las preguntas abiertas en `docs/informes/preguntas.html` (hoy 33).
- **El tiempo de cada año y las cosechas** (`historia/04-hierro-castreno/tiempo-anual-y-cosechas.md`), revisado y corregido: análogos de la Galicia moderna (rogativas de Santiago, diezmos), sensibilidad de cada cultivo y un generador de años normales y lluviosos con siete sucesos. Calibrado con 2 millones de años simulados: 1 año de escasez de cada 6 y 1 mala cosecha grave de cada 16. Cinco preguntas en «Para rondas siguientes» de `decisiones/pendientes.md`.
- **Ganado** (`historia/04-hierro-castreno/ganado-rebanos-y-manejo.md`), revisado y corregido: Cantodorxo leído entero, reproducción con Varrón y Columela, rebaño por casa y modelo de crecimiento de cada especie (sin sacrificios, vacas +3 % al año, ovejas +6 %, cabras +20 % y cerdos mucho más). La revisión quitó tres conclusiones sin base (edad fija de sacrificio de los cerdos, menos ovejas en el interior, caballo pequeño como hecho). Cinco preguntas en «Para rondas siguientes».
- **Datos del ganado** (`data/ganado_ciclo.json`, cargador `load_life_history`): gestación, primer parto, partos al año, crías, fin de la cría y, donde hay fuente, destete, edad máxima y mortalidad de las cinco especies de granja, con rango, certeza y fuente; lo que no tiene fuente queda vacío. En `ganado.json`, el perro y la carne de caballo.
- **Página del ganado** (`docs/informes/ganado.html`, `tools/informe_ganado.py`): cuánto crecería cada rebaño sin sacrificios, con los valores propuestos y con los extremos del rango; para cerdas y yeguas, sin mortalidad con fuente, las pérdidas que aguantan sin menguar.
- **Parentesco y parejas** (`historia/04-hierro-castreno/parentesco-y-parejas.md`), revisado y corregido: el ADN antiguo da en torno a un 3 % de hijos de primos o parientes más cercanos (sin verificar); la exogamia entre castros no aparece en la epigrafía; endogamia y distancias de boda en la Galicia del s. XVIII. Medido con la simulación: el tamaño del grupo de candidatos pesa mucho, pero los castros vecinos no bastan sin desfavorecer a los primos. Tres preguntas en «Para rondas siguientes» (parientes de sangre, parientes políticos, diferencia de edad).
- **Cooperación y conflicto** (`historia/04-hierro-castreno/cooperacion-y-conflicto.md`), revisado y corregido: no hay datos directos sobre quién mandaba ni cómo se resolvían las disputas; modelo segmentario de Sastre frente a la «sociedad de casas», ayuda mutua por analogía con las aldeas de los ss. XIX–XX y cálculo propio del parapeto final de Castrolandín (de 2500 a 12 000 jornadas). Cinco preguntas en «Para rondas siguientes».
- **Informe de la fundación:** añade los nacidos según el parentesco de sus padres (5,6 % de padres primos hermanos a 50 años), la cifra que se compara con el ADN antiguo.
- **Residencia, cabeza de casa y herencia** (`historia/04-hierro-castreno/residencia-y-herencia.md`), revisado y corregido: sin datos del Hierro; en la Galicia occidental del s. XVIII, tres de cada cinco parejas empezaban con unos padres, casi a partes iguales con los de él y los de ella, y la viuda solía seguir al frente de la casa; la casa troncal del interior es de los ss. XVI–XIX. Cinco preguntas en «Para rondas siguientes».
- Antes (11-12, noche): caza y pesca (ronda 6), ficha de Alto do Castro, datos y página de yacimientos (`docs/informes/yacimientos.html`), parentesco (`kinship.hpp`, corregido un fallo de parejas abuelo–nieta) y 46 nombres comprobados.

## Qué existe ya (resumen; detalle en `diario.md`)

- **Biblia histórica** revisada (H0.2) y fichas de Castrolandín, Alto do Castro, caza y pesca, salud, oficios, crisis, tiempo de cada año y ganado.
- **Núcleo `galsim`** (C++20), con CI en GCC, Clang + detectores y MSVC:
  - base técnica: azar reproducible, coma fija, calendario, guardar y cargar, registro de sucesos, lector JSON;
  - población: personas, asentamientos, demografía de fondo y nombres;
  - datos con cargador: épocas, cultivos, ganado (con su ciclo de vida), calendario, economía, alimentos silvestres y yacimientos;
  - interfaz C para Unreal.
- **Informe HTML** de simulación (`tools/informe_simulacion.py`) con la comprobación de H1.4: cumple.

## Siguientes objetivos (en orden)

0. **Calidad visual (petición del director, 14-12), en marcha:** hechos los renders con datos reales, la crónica en vídeo, el vuelo en órbita y las personas, vacas y ovejas nuevas. Siguiente: cabras y cerdos, gente haciendo tareas (moler, hilar, acarrear), piedra según la roca real (hoja MAGNA 152), nube LiDAR del CNIG para medir el parapeto y el foso (la de 2024 tiene 5 puntos por m², pero la descarga solo se puede hacer a mano: `tareas-pc.md` §5). Los gráficos del juego siguen dependiendo de Unreal en el PC (H0.6, ronda 7).
0 bis. ~~Nombres repetidos en el mismo castro~~ (hecho el 14-12):
   - `NamingSystem` evita ahora, de forma blanda, el nombre de un vivo del mismo sexo y castro nacido a menos de 15 años. En la semilla 42, las parejas de homónimos de edad parecida bajan de 16 a 4.
   - El resto depende de la lista: con 46 nombres verificados, los repetidos entre generaciones son inevitables.
   - Queda la pregunta de diseño «Homónimos» en pendientes.md (nombre del padre, como en la epigrafía).
1. **Caza, pesca y poblaciones de fauna:** cuando el director responda la ronda 6, diseño de trabajo, alimentación y animales (H1.5) y datos de fauna (H1.2).
2. **Datos (H1.2):** oficios con niveles de maestría en `data/`, en cuanto el director apruebe `diseno/personas.md` (los niveles son diseño).
3. **Informe:** medir las crisis por año-castro (no sumando partidas) cuando existan (dependen de la ronda 5).
4. **Mientras tanto (sin depender del director):** investigación de apoyo para las rondas siguientes (hecho: tiempos de trabajo por sexo y edad para H1.5, con su segunda revisión; quizá Nión-Álvarez 2023 sobre la casa del Hierro final) y herramientas o pruebas del núcleo.

## Bloqueos

- **Del director:**
  - rondas 5, 6 y 7 y las de relaciones (`decisiones/pendientes.md`; todas juntas en `docs/informes/preguntas.html`);
  - visto bueno a `diseno/personas.md` (H1.1) y a la hoja de ruta (H0.5);
  - especificaciones del PC (H0.6, `tareas-pc.md` §1).
- **Red de la nube:** varias revistas y repositorios académicos están bloqueados (Redalyc, OpenEdition, PubMed y PMC, nature.com, link.springer.com, *Minius*, MeteoGalicia, AEMET, mapa.gob.es y fao.org, entre otros; la lista de cada tema está en las «Lagunas» de su documento). Hay que proponer al director permitirlos o leerlos desde el PC (`tareas-pc.md` §4).
  - **IGME** (`info.igme.es` y `mapas.igme.es`, hoja geológica MAGNA 152): sin acceso no se puede comprobar la roca del cerro, y la piedra de los renders sigue siendo granito provisional. Se pidió permitirlos el 14-12 de madrugada, pero la petición quedó interrumpida; se vuelve a plantear al director en el mensaje, sin repetir la petición sola.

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
| H1.2 Datos de la comunidad | `data/` con demografía, cultivos, ganado, fauna salvaje (con sus poblaciones y métodos de caza), pesca del río de casa y del curso bajo, recolección (especies sin restos marcadas como reconstrucción), calendario estacional y oficios con niveles de maestría (con la especialista o el especialista en curar), todo con certeza y fuente; fichas de Castrolandín y Alto do Castro en `docs/historia/`; `validar_datos.py` en verde |
| H1.3 Personas | Cada persona tiene edad, sexo, salud, necesidades (ampliables desde `data/`), emociones, personalidad y habilidades con niveles de maestría que mejoran con la práctica; los oficios se reparten por capacidad y necesidad del castro y se transmiten por familia o aptitud; siempre hay alguien que sabe curar o aprendiendo a hacerlo; pruebas de cada regla y de determinismo |
| H1.4 Ciclo de vida | Parejas, nacimientos, envejecimiento, enfermedad y muerte, con crisis calibradas (ADR 0008). En 100 simulaciones de 50 años **sin crisis**: ≥ 95 % sin extinción y sin bajar de la mitad ni pasar del triple de la población inicial. En el **conjunto** de partidas: crecimiento anual medio, esperanza de vida al nacer y a los 15 años, mortalidad infantil, edad al primer hijo e intervalo entre nacimientos dentro de los rangos de `docs/historia/04-hierro-castreno/sociedad-y-demografia.md`, también con crisis. Las tasas de cada castro varían con sus recursos, conflictos y cuidados. 0 casos absurdos (comprobados automáticamente: padres más jóvenes que sus hijos, parejas con menores, edades imposibles) |
| H1.5 Trabajo, alimentación y animales | Calendario agrícola-ganadero según la biblia; todas las fuentes de alimento (cultivos, ganado, caza con varios métodos y presas, pesca de río y salidas al curso bajo, recolección y conservación); quien tiene más maestría caza más y piezas mayores; las poblaciones salvajes cambian con la caza y el jugador solo ve estimaciones que mejoran con la exploración, la experiencia y las capturas (lo mismo con los demás recursos); ganado como individuos (edad, sexo, salud, heridas, alimentación, crías y muerte) y fauna salvaje por poblaciones; las reservas siguen el ciclo anual; un año de mala cosecha causa escasez y más mortalidad pero no la extinción en ≥ 90 % de las simulaciones; el rebaño no se dispara ni se extingue sin causa en 50 años |
| H1.6 Relaciones, cooperación y conflicto | Alto do Castro simulado en paralelo con las mismas reglas desde la llegada a Castrolandín (ADR 0009), con parentesco, parejas y visitas entre los dos; parentesco, amistad, rivalidad; ayuda mutua y disputas con causas trazables (cada conflicto se puede explicar desde el registro de sucesos); un grupo puede separarse y fundar otro asentamiento, que pasa a ser un vecino |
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
