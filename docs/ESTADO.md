# Estado del proyecto

_Lo primero que lee cada sesión. Breve y al día._

**Fase actual:** 0 · Cimientos (solo falta H0.6, el PC de trabajo: el del hermano del director, 0040 §7) y Fase 1 en marcha (diseño, datos y núcleo)
**Principio del director (0024 §3):** paso a paso y sin prisa por la demo; ante la duda, lo mejor hecho y más preciso.
**Última actualización:** 2026-12-17 (11:40, hora de Madrid)
**Prioridades del director ([0040](decisiones/0040-mundo-libre-tutorial-prioridades-y-sonido-real.md)):** gráficos, decoración, ambientación, mecánicas y fluidez. La campaña se aparca (contrato listo); al acabar una campaña se sigue en mundo libre; el tutorial se elige; todo el sonido, grabado de verdad y según la distancia de la cámara. El menú dentro del juego, pendiente de las notas del director.
**Encargo de la noche del 16 al 17-12 (director, 0:15):** «a tope equipo»: todos los departamentos que hagan falta a la vez, centrados en lo pedido en 0052 y 0054; **informe del progreso a las 9:30 del 17-12** (recordatorio programado a las 9:05) con las preguntas de la mañana lo más completas posibles (la ronda de guerra de Roi, desde la 23).
**Mañana del 17-12 (director):** ronda 23–28 respondida, «1a, 2c, 3a, 4a, 5b», con matices que añadirá ([0058](decisiones/0058-ronda-23-28-guerra-mando-y-zonas.md)); y directriz de conflictos realistas en los que intervenir y monte que vuelve ([0057](decisiones/0057-conflictos-con-intervencion-y-monte-que-crece.md)). Diseño hecho y revisado por Iria: `diseno/conflictos.md`, `diseno/monte.md`, `guerra.md` al día (P560–P581). **Ronda 25, 29–32 respondida a mediodía, «1a, 2c, 3a, 4a, 5a», todas con la ★** ([0060](decisiones/0060-ronda-25-29-32-incursiones-conflictos-vecinos-y-fuego.md)): incursiones de hombres de 16–45 y defensa de todos, con la excepción de pedir ir; influir siempre en un conflicto y zanjarlo desde «Te siguen» pagando prestigio; violencia rara y con consecuencias; 3–5 vecinos simplificados de la comarca; quemar el monte con riesgo. Ninguna ronda enviada sin responder (la siguiente pregunta nueva, la 33). Sigue: Roi pasa 0060 a los diseños y cierra C1 + G1 y M1 del monte con el fuego; Iria, los vecinos de la comarca y las entradas del códice; Antía lo programa después de 28b, la QA 3 y 27a. ✅ En main (9:25): QA 2 de Una vida con P546–P547 (AY1 3,7 al mes, AY2–AY5 0, CE1–CE3 0), charlas a 0,7 (P582: R2 2,18, CH5 1,31), pruebas de P522 y Novedades, y la prueba lenta repite una vez antes de fallar ([0056](decisiones/0056-pruebas-lentas-repetir-una-vez.md)); retoques de Xoán con el visto bueno de Iria y maqueta actualizada. En marcha (10:30): Antía, 28b (gasto de leña, piedra y bellota, P510–P512; rama `claude/lena-piedra`) y las pruebas P583–P584; Xoán, pantallas que faltan al estilo nuevo (rama `claude/maqueta-pantallas`). QA 3 de Uxía de Una vida en el tablón (8 de 12 arreglados, 3 a medias, 5 nuevos); Roi decidió P585–P591 (charlas sin repetir, la casa junto al fuego sin corte, nueve frases aprobadas por Iria con condiciones, `dormir` y `esperar` de día, «Quédate hoy conmigo» al alba, el parte solo da por dejado lo esperado). Después de 28b, Antía: P585–P591 y los fallos de código de la QA 3 («Has comido poco» con comida para meses en la semilla 7, aviso falso de «otros han hecho lo tuyo», `como-esta` con ausentes, nombres con número en `hablar`, nacimientos sin número ni madre); luego 27a (prestigio y rangos). CI: las 8 pruebas pasan en todo; solo falla a veces `rendimiento_sistemas_6000` por 0,2–1 s sobre su tope de 20 s (ruido de las máquinas de GitHub, también en Linux); lo arregla Antía.
**Oficina del estudio:** https://claude.ai/artifact/GL58YPvQMNtQoYb8RMhz71 (página privada del director; cada sesión se republica en este mismo enlace, ver `estudio.md` § La oficina)
**Continuación automática:** la tarea programada «Estudio: continuar Lethes» escribe a la sesión de Breogán (`claude/vigilant-euler-9wrezh`) cada 2 h, a las 00:05, 02:05… hora de Madrid, y retoma el trabajo cuando se renueva el uso ([0021](decisiones/0021-linea-directa-creditos-y-continuacion.md)).

## Resumen de la última sesión (14-12 y 15-12)

- **15-12 (noche) · Cómo trabaja el estudio desde ahora** ([0021](decisiones/0021-linea-directa-creditos-y-continuacion.md)):
  - **Línea directa:** el director puede hablar con cada departamento («Iria: …»). Cada uno tiene memoria propia en `.claude/agent-memory/`.
  - **Decisiones de detalle:** las toman los departamentos entre ellos, con todo el contexto; si no hay acuerdo, decide Breogán. Quedan como provisionales.
  - **Créditos:** esfuerzo medio por defecto en cada departamento y ajustado a cada tarea (tabla en `estudio.md`); como mucho 2 departamentos a la vez.
  - **Continuación automática:** tarea programada nueva, cada 2 h, que retoma el trabajo al renovarse el uso.
- **15-12 (noche) · La rama de la tarea programada (`claude/nifty-shannon-wtlgv3`) ya está en main:**
  - **Reglas de pareja (0018 §1–3) en la demografía:**
    - nunca tíos con sobrinos ni parientes políticos;
    - primos hermanos solo como último recurso;
    - límite blando de edad (20 años; 23 en segundas uniones).
    - Nacidos de primos a los 100 años: del 12,4 % al 0,4 %; parejas con 20 años o más de diferencia: del 7 % al 1,4 %.
    - H1.4 sigue cumpliendo; CI 4/4. Cifras en 0018.
  - **Nombres reconstruidos (0015 §1):** Camala, Cloutia, Toutona y Medama. La crónica distingue a los homónimos por el padre («Albura, la de Camalus»).
  - **Piedra del cerro:** granitoide migmatítico del Grupo de Lage, comprobado en la hoja MAGNA 152 (`castros/castrolandin.md` §1.3). Material y forma de las piedras de los renders según ella: caras partidas, hiladas desiguales y calzos. Capturas nuevas en `docs/capturas/render/`.
  - `fundacion.html` regenerado y con los textos al día (residencia 60/40 de 0012; tamaños de 0016).
  - La tarea programada «Continuar proyecto Lethes» (cada 2 h, en esa rama) queda **desactivada** al cerrar; desde ahora trabaja el estudio. La propuesta del mapa de habilidades no llegó a escribirse: pasa a Roi (objetivo 3).
- **15-12 · Ronda 8 respondida: «1a, 2b, 3a, 4b, 5c»** → [0020](decisiones/0020-ronda-8-rumbo-del-estudio.md):
  - primero, «Un año en Castrolandín» (objetivo 2);
  - al director solo van las preguntas de rumbo, 5 por ronda como máximo; lo de detalle se aplica como provisional en `decisiones/provisionales.md` (también en `CLAUDE.md`);
  - permitidas en el entorno: Freesound, xeno-canto, Sonniss, Fab y la web de Epic;
  - música «arqueológica»;
  - habla en castellano como licencia creativa: nombres documentados sin traducir, y voces lejanas y cantos sin palabras.
- **15-12 · El estudio por departamentos** ([0019](decisiones/0019-estudio-por-departamentos.md), `docs/estudio.md`), a petición del director:
  - Breogán (la sesión principal) produce y es el único que habla con el director;
  - cinco departamentos en `.claude/agents/`: Antía (programación), Xoán (arte), Uxía (sonido), Roi (jugabilidad) e Iria (historia, con veto);
  - tablón en `docs/tablon.md` y oficina en pixel art en `oficina/`, publicada como página privada (enlace arriba);
  - los agentes por función de la 14-12 quedan archivados en `docs/archivo/agentes-por-funcion/`.
  - **Primera reunión:** los cinco proponen por unanimidad «Un año en Castrolandín» (ronda 8, pregunta 1). Iria vetó la crónica en vídeo: rotula la fundación del 300 a. C. sobre el castro de hacia el 50 a. C.; no se enseña hasta corregirla.
- **15-12 · El director respondió las 33 preguntas** (rondas 5, 6 y 7, nombres, roca, trabajo diario, parejas, cooperación y huérfanos) → [0014](decisiones/0014-ronda-7-produccion-graficos-y-ampliacion-de-la-vision.md) a [0018](decisiones/0018-relaciones-parejas-cooperacion-y-huerfanos.md). La página `docs/informes/preguntas.html` enseña cómo se ha entendido cada respuesta; cuatro puntos interpretados, en verde, para que los confirme. Lo principal:
  - **Visión ampliada** (`vision.md`, «Ampliaciones del director»):
    - gráficos al nivel de *Kingdom Come: Deliverance*;
    - un mundo vivo en el que todo es interactivo y nada está por estar;
    - más adelante, personaje propio en primera o tercera persona, además del gestor;
    - mecánicas y gráficos a la vez;
    - el gestor influye en las situaciones, no decreta.
  - **PC del director:** potente; el juego puede ser muy exigente. Sus cifras las mido yo en ese PC.
  - **Castrolandín** empieza con el relieve real, crece siguiendo la planta excavada y admite construcción libre.
  - **Trabajo:** en horas; tareas combinables con coste según experiencia, materiales y estado; fuerza persona a persona, con la media algo menor en las mujeres.
  - **Crisis:**
    - malas cosechas del tiempo de cada año, más años terribles raros;
    - hambre según lo que come cada persona;
    - epidemias por causas reales y contagio realista (investigación nueva);
    - violencia del sistema de conflictos.
  - **Caza:**
    - todos los métodos;
    - fauna por zonas con ciclo de vida;
    - **maestría en diez niveles con ventajas a elegir** (el estudio propone el mapa);
    - caza según el rastreo, con conflictos por territorio y chozos;
    - las hembras preñadas no se cazan salvo necesidad extrema.
  - **Relaciones:**
    - nada de parejas entre parientes hasta primos hermanos (estos, solo como último recurso) ni entre parientes políticos;
    - límite blando de edad;
    - asamblea con autoridad desigual entre casas;
    - ayuda mutua con turnos de pastoreo;
    - huérfanos por árbol de decisión.
- **15-12 · IGME permitido** en el entorno de la nube (`info.igme.es`, `mapas.igme.es`), como pidió el director.
- **14-12 · Gráficos fuera de Unreal** (ADR 0013, `tools/render/`):
  - renders en Cycles con el relieve y la ortofoto del IGN;
  - planta de Castrolandín digitalizada y cotejada con la excavación;
  - crónica en vídeo de 50 años y vuelo en órbita;
  - personas, vacas y ovejas nuevas: 28 personas por la croa.
  - Todo en `docs/capturas/render/`.
- **14-12 · Investigación:** tiempos y rendimientos del trabajo (dos revisiones), tiempo de cada año, ganado, parentesco, cooperación y conflicto, residencia y herencia (ADR 0012). Detalle en `diario.md`.

## Qué existe ya (resumen; detalle en `diario.md`)

- **Biblia histórica** revisada (H0.2) y fichas de Castrolandín, Alto do Castro, caza y pesca, salud, oficios, crisis, tiempo de cada año y ganado.
- **Núcleo `galsim`** (C++20), con CI en GCC, Clang + detectores y MSVC:
  - base técnica: azar reproducible, coma fija, calendario, guardar y cargar, registro de sucesos, lector JSON;
  - población: personas, asentamientos, demografía de fondo y nombres;
  - datos con cargador: épocas, cultivos, ganado (con su ciclo de vida), calendario, economía, alimentos silvestres y yacimientos;
  - interfaz C para Unreal.
- **Informe HTML** de simulación (`tools/informe_simulacion.py`) con la comprobación de H1.4: cumple.

## Listón activo: hasta el informe del 16-12 a las 8:00 y la jornada siguiente

Lo pidió el director (0021 y [0023](decisiones/0023-instrucciones-del-director-16-12.md)):
- trabajar todo lo posible aunque no esté conectado, ayudándose entre departamentos y adelantando trabajo;
- parar al acercarse al límite de uso (`estudio.md`, «Parada por uso»);
- **informe a las 8:00 del 16-12.**

Va en orden de prioridad. Lo que no dé tiempo pasa a la jornada siguiente.

| # | Quién (esfuerzo) | Qué | Hecho cuando… |
|---|---|---|---|
| 1 | Roi · Iria | ✅ Diseño de «Un año en Castrolandín», preguntas clasificadas, guía de habla y códice v0. Iria dio el visto bueno con cambios (16-12) y está en main | — |
| 2 | Antía (alto) | ✅ Cola de órdenes en el núcleo (ADR 0022): revisión independiente, CI 4/4 y en main desde el 16-12 | — |
| 3 | Xoán (bajo) | ✅ Crónica rehecha con rótulo fijo; Iria levantó el veto el 16-12 | — |
| 4 | Uxía (medio) | ✅ Sonidos ambientales: `docs/diseno/sonido.md`, fuentes con licencia leída (`docs/audio/fuentes.md`) y **tres muestras revisadas por Iria** en `docs/audio/`: otoño con llovizna (80 s), invierno con temporal (75 s) y **siega de verano (80 s)**. **Falta:** la cuenta de Freesound para los originales (tareas-pc §6); la trilla (varas sueltas, Iria 16-12) y los insectos de julio, sin verificar | — |
| 5 | Xoán (alto) · Iria (medio) | ✅ **Biblia visual del mundo vivo** (0023 §3) con láminas `docs/arte/tipos-300ac.jpg`, `paleta-300ac.jpg` y `animales-300ac.jpg`, y ✅ **vista del año 1** (`docs/capturas/render/castrolandin-ano1.jpg` y `-cerca.jpg`), aptas para Iria con cambios. **Siguiente pasada (Xoán):** vacas de castaño a pardo oscuro, hoja nueva en los robles, tocones visibles, banco de tierra irregular con la zanja a la vista, «La Campa Torres (Asturias)» en la lámina, distancia al cauce; después, objetos de la época e interior con humo | — |
| 6 | Antía (alto) · Roi | ✅ **Agenda por franjas** (ADR 0026) **en main**, con la QA (H1–H3, H6, H7), P73–P88 de Roi («casa con apoyo»: quien no tiene en casa quien lleve el hogar o tenga brazos come o recibe el agua de su pariente más cercana) y el calendario de Iria. **Cumple los 10 criterios** de Roi (`galsim_agenda_criteria --comprobar`). Huella de la fundación `0x2B49EE7E40085D55`. Probado en local con GCC (debug y sanitize) y Clang (debug); **Windows sin comprobar**: la CI no arranca (facturación de GitHub, ver Bloqueos) | — |
| 7 | Antía (alto) · Roi (medio) | **Prototipo en texto** de «Un año en Castrolandín» (0023 §4), en main. ✅ **Etapa 1** (ADR 0027): `galsim_texto`, parte diario, órdenes, guion y repetición. ✅ **Etapa 2** (ADR 0028): la asamblea (votación casa por casa, sondeo, insistir, paradas en la víspera; normas aún sin efecto). ✅ **Etapa 3** (ADR 0030, demo `docs/demos/texto-v1.md`): razones agrupadas, rebajas en palabras (revisadas por Iria: lunas y jornadas, sin horas ni semanas), cabeza de casa según 0012 §3 (12,4 % de casas encabezadas por mujeres), sondeo según la confianza, causas de muerte infantil, nombres sin repetir el del progenitor, «lo que cambió» en cada parte. Huellas de oro cambiadas a propósito por los nombres. **Falta:** guardar y cargar desde el juego; variedad (18 de 28 opciones fijas) hasta que llegue la comida mínima, que es lo siguiente que cambia la demo | Se juega un año completo desde la línea de comandos; misma semilla y mismas órdenes ⇒ mismo resultado; demo con pasos para el director |
| 8 | Roi (alto) | ✅ Contrato de las 17 órdenes de la asamblea (§4.1), P37 resuelta y diseño de la primera persona (`docs/diseno/primera-persona.md`, con guion de demo); 3 preguntas de rumbo en `pendientes.md` 10–12. **Falta:** llevar a una persona en el prototipo de texto (con la fila 7) | Iria lo revisa y pasa a main |
| 9 | Roi (alto) · Xoán (bajo) | Mapa de habilidades (objetivo 3); boceto de pantalla | Propuesta en `docs/diseno/` |
| 10 | Antía (medio) | ✅ **Rendimiento** (ADR 0029, en main): 15 000 personas durante 100 años pasan de 42,5 s a 1,4 s en release con las mismas huellas (nombres, colas de vencimientos de la demografía, índice de solteros y muertes sin recorrido); prueba `rendimiento_castro_15000` (`ctest --preset release -L lento`, tope 20 s). **Falta:** añadirla a la CI cuando vuelva; índices por asentamiento antes de un mundo de cientos de miles | 15 000 personas en mucho menos de 42 s |
| 11 | Breogán | ✅ **Informe de las 8:00** (16-12) dado en el chat a las 7:17 (hora de Madrid), con la oficina republicada; 5 preguntas de rumbo esperando respuesta (CI, música, fiesta de primavera, bloque a bloque y webs bloqueadas) | — |
| 12 | Roi (alto) · Iria (medio) | ✅ **Construcción (0024 §1):** `docs/diseno/construccion.md` (construcción libre con libro de planos, ayuda inteligente, cuatro formas de dormir y tres de guardar el primer año; P57–P68) y construir en primera persona con reciprocidad (P67). Pregunta de rumbo «bloque a bloque» en `pendientes.md` 13. Revisado por Iria (§10.1) y en main | — |
| 13 | Iria (alto) | ✅ **Los pueblos (0024 §2):** los *Cileni* (*Aquis Celenis* = Caldas de Reis, a 8 km) son probables en época romana y una reconstrucción antes de Roma; códice `castrenos-galaicos-y-celtas.md` v1 | — |
| 14 | Antía (alto) · Roi (medio) | ✅ **Comida mínima en main** (ADR 0031, 16-12): reserva y simiente por casa, tiempo del año, cosecha, pérdidas, ración, hambre con reparto por edad (Iria) y 8 normas de la asamblea con efecto; comida en semanas en el parte. `galsim_food_criteria --semillas 200 --pares 500 --comprobar` cumple C1–C7 y C9 (año malo +35,9 %, escasez +13,1 %, reserva a fin de año 16,5 semanas). Iria: apta con cambios, aplicados. Huella de la fundación `0x8B1CEEE8A66C0C72`. **Falta:** C8, la variedad de la asamblea (15 de 28 fijas; el cierre pide 14; lo ajusta Roi, y hasta entonces `galsim_assembly_criteria --comprobar` falla); etapa 2 (ánimo, grano húmedo, horas, caza y pesca) | — |
| 15 | Antía (medio) | ✅ **Guardar y cargar en el juego de texto y cierre de la comida, en main** (16-12): `guardar [nombre]`, `cargar [nombre]` y `galsim_texto --cargar` (ADR 0033, P160–P163; guardar a mitad de año y seguir da la misma huella, ctest `texto_guardar`); C8 de Roi en datos (6, 8 y 7 de 28 opciones fijas en tres tandas de 200 semillas), la reserva de año malo aparte (P151), fiesta de los primeros pastos el 20-3 en la agenda y la comida, matanza el 20-11 (ADR 0035, P164–P167). **Falta:** que `World::load` rechace días absurdos (hoy lo frena el sobre del texto); medir la reserva de año malo (106 c) en la trilla del año 2 (pregunta para Roi) | — |
| 16 | Roi · Iria · Uxía | ✅ **Respuestas del director 0032 y 0034** repartidas: gaita e instrumentos gallegos dentro del mundo como licencia (sonido.md §8, códice v0 de la gaita y de la fiesta, fechas cotejadas con Carpintero Arias); **obra completa en primera persona** (`construccion.md` §7, 14 tareas); **mapa de habilidades** con la revisión de Iria y las respuestas 4.1a–4.3a y 15a. **En curso:** Roi y Uxía aplican la última revisión de Iria (`obra-y-sonido-revision-iria.md`). Después, todo a main | Iria sin vetos pendientes; docs en main |
| 17 | Antía (alto) · Roi | ✅ **Habilidades, etapa 1, en main** (ADR 0037, P175–P184): `data/habilidades.json`, `SkillsSystem` que aprende de la agenda (maestro, rutina, edad, talento, olvido), la agenda pesa quién sabe (P136), primer efecto en la siega con lluvia (la caza aún no existe en el núcleo), fundadores con la vida de su edad, `oficios` en `galsim_texto` y `galsim_skill_criteria`; `World::load` rechaza días absurdos. Cumplen M3, M4, M8, M9 y M10. ✅ **Calibración en main** (16-12, P214, P219–P222): M2 19 de 20, M1 madera 6 años, doméstico 2 y 5 años; huella de oro `0x5B26BCECD43FA54E`. **Sigue:** quien aprende a curar (P223), ventajas (etapa 2); Roi decide si la ración de verano debe variar entre casas | `galsim_skill_criteria --comprobar` con código 0 |
| 18 | Roi (alto) · Xoán | **Encargo 0036, parte 1:** ✅ `docs/diseno/menus.md` (pantallas S0–S19; P186–P199). ✅ `docs/diseno/campanas.md` rehecho como **campaña tutorial** de Castrolandín (0039: 4 capítulos, unos 20 años, sin Roma; la versión de 7 capítulos, archivada en `diseno/archivo/`) y ✅ maqueta de los menús v2 ([artefacto](https://claude.ai/artifact/8z5pwnZ2qG75XBvJEzk768), `docs/maquetas/menus/`), las dos revisadas por Iria sin veto (`diseno/campana-tutorial-revision-iria.md`) y en main (16-12). Boceto para el director: [artefacto](https://claude.ai/artifact/AhgQvRS1NVpen47MxotT3x). ✅ Puntos de Iria cerrados (P240–P243). ✅ Sonido de la interfaz (Uxía, `sonido.md` §13, `docs/audio/menus-recorrido-interfaz.ogg`, P250–P254). ✅ **Contrato técnico del sistema de campañas** (`diseno/campanas-contrato.md`, P260–P274; órdenes 300–301), con visto bueno de Iria. Boceto aprobado como tutorial «por ahora» (0040). **Aparcado (0040):** la etapa 1 de la campaña (Antía, rama `claude/campana-etapa1`, archivada). **Sigue:** «Seguir en mundo libre» al final de la campaña y la pregunta de si quieres tutorial (Roi); el menú dentro del juego, con las notas del director; Xoán, render del año 1 sin parapeto ni foso | Boceto aprobado por el director |
| 19 | Iria (alto) | ✅ **Encargo 0036, base histórica, parte 1, en main** (16-12): `05-roma/roma-material-y-cultural.md`, `05-roma/si-gana-roma.md`, `04-hierro-castreno/territorio-del-castro.md` y correcciones de `05-conquista-romana.md` (Medulio, Brigantium). **Sigue:** partes 2 y 3 (ropa civil, Bishop y Coulston, Ripollès; Fábrega y Parcero, bloqueados por la red: tareas-pc §4.9) | `docs/historia/` con certeza y fuentes; puntos de 0036 §3 resueltos |
| 20 | Roi · Xoán · Iria | ✅ **Interfaz cálida (0042), maqueta v3 en main** (16-12): `menus.md` §20 y `objetos-e-inventario.md` (Roi, P330–P352); maqueta v3 de Xoán (estilo castreño en lana, roble, hueso, cuero y piel; 52 iconos; S20 «¿quieres tutorial?»; vista por capas con corte de la cabaña; diálogo; «Tú» en cuadrícula y en lista; mapa de la persona; lámina de la pregunta 15), revisada por Iria **apta con cambios** (cubierta de brezo en el año 1, haz de brezo a la espalda P360, curvas del castro viejo), aplicados. Pesos de los objetos, §2.7 de `decoracion-y-objetos-personales.md`. **Sigue:** el director elige la forma del inventario (A o B) y responde la pregunta 15; Xoán: remate de la cumbrera y haz en la silueta de «Tú» | El director ve la maqueta v3 |
| 21 | Antía (alto) · Roi · Iria | ✅ **Construcción, etapa 1, en main** (ADR 0043, 16-12): `data/construccion.json` (cabaña de 13 tareas, abrigo, reparar cubierta; materiales y herramientas con fuentes revisadas por Iria), `ConstructionSystem` (obras, horas desde la agenda según habilidad y hambre, dónde duerme cada casa, cubiertas y postes que envejecen y temporales, ayuda de parientes, norma 100 con su coste en la siembra), órdenes 400–403, sucesos 18–25, `galsim_build_criteria` (K1–K11 con código 0: 97,4 % bajo techo a 31-X, cabaña mediana el 3 de mayo, 876 h, siembra −17,9 % con «techo primero», cubierta cada 10,8 años) y `obras`/`obra N` en el texto. P367–P369 de Roi. Coste 66–103 ns por persona-día (≤ 150 en 0041). Huella de oro de la fundación `0x53FEBD2F79C6C133`. **Sigue:** etapa 1b (obra común, norma 110); objetos O1 (valoración de Antía en `objetos-e-inventario.md` §17); lista de obras vivas si el coste crece | `galsim_build_criteria --comprobar` con código 0 |
| 22 | Antía (alto) · Breogán | ✅ **Esqueleto de Unreal preparado, en main** (ADR 0045, 16-12, 0046 §1 «como veáis»): `game/Lethes.uproject` con el complemento GalSim (`GalSimCore`, biblioteca estática del núcleo compilada con el preset `unreal`; `GalSimRuntime`, subsistema con hilo propio y un actor de prueba con cilindros por persona y cajas por obra), funciones nuevas de la interfaz C (obras, dónde duerme, casa, tarea del día; `GALSIM_API_VERSION` sigue en 1), `c_frontend.h` y su prueba `c_frontend_sequence`, `tools/validar_unreal.py` en la CI. QA de Breogán sobre la mezcla con main: debug 5/5, datos válidos, `validar_unreal.py` correcto. **No se ha abierto en Unreal:** eso es el sábado 19-12 en el PC del hermano (`tareas-pc.md` §2–§3) | El director abre `Lethes.uproject` y ve las personas moverse |
| 23 | Xoán (alto) · Iria · Roi | ✅🔄 **Maqueta v4 más visual** (0044, `menus.md` §21): primera tanda publicada en el artefacto de la maqueta (16-12, 18:05): barra del gestor con iconos y cifras grandes, retratos (malla base CC0 de MakeHuman) en fichas, sucesos, avisos y panel C, Comea de cuerpo entero en «Tú» con giro y resaltado, techos de tres edades en el año 10–20. **Iria: apta con cambios**, corregidos el pelo (largo recogido), la banda de Deocena y los tintes, y **visto bueno; en main**. Vista nueva del año 1 aprobada (`castrolandin-ano1-propuesta-v4.jpg`, aún sin poner de fondo). Después (todo en main con visto bueno de Iria): vista nueva del año 1 de fondo, caras distintas, mosaico de robledal y brezal con tojo (comparativas en `docs/capturas/render/comparativas/`), alfiler de hueso, fíbula de Burnus, cuerdas del haz; **tres direcciones visuales** (artefacto propio); **el director eligió la d** (0051): cine limpio para jugar y cuaderno pintado para «Tú», el códice y la crónica. ✅ **Maqueta con la dirección 0051 en main** (17-12, Iria apta con cambios, hechos): gestor en cine limpio con avisos como subtítulos, «Tú», códice, historia y crónica en cuaderno pintado con transición del paisaje al papel; cabaña de día y vista de la puerta; **0052:** menús sin teclas con apartado «Controles», franja fina y HUD mínimo de Una vida, «Cómo quieres jugar» (S21) y «¿Quién eres?» (S5), y la comarca (S22, `tools/render/mapa.py`) con el MDT25, niebla en cuatro grados, caminos que nacen de andar, castro viejo con parapeto y foso, capa de caza y pesca, zonas y «mandar a explorar» (capturas 41–51). **Sigue:** mapa de la persona y pantallas S1–S4, S6, S10 y Q15 al estilo nuevo; figuras de retrato dentro de las escenas y llamas reales; el director manda capturas; alfiler más corto en Comea y Anderca; sayo doblado en una escena de trabajo de junio; verde de la hoja de primavera; después variedad de caras, cuerdas del haz, miniaturas de obras, viñetas de la crónica y marcos de inicio y pausa; Iria revisa y a main ✅ **Noche del 17-12** (Xoán; Iria apta con cambios, hechos): mapa ilustrado con nubes grabadas, el parapeto de Alto do Castro al norte (Cobas y Parcero 2006) y el mapa de la persona; zonas de El común (57); inicio, campañas, ajustes, personalizar y pausas en el estilo de 0051; cabaña con Comea tapando las brasas y la hoz colgada junto a la puerta; Burnus y Boutius con caras distintas. ✅ **El Noroeste** (Xoán, 17-12; Iria apta con cambios, hechos): tercera escala del mapa (captura 58, `#S22&escala=noroeste`), relieve IGN MDT200 y Copernicus GLO-90 (licencia por cotejar en el PC, `tareas-pc.md` §7.7), niebla a unas 30 h andando, pueblos de `pueblos-y-onomastica.md` §2 sin fronteras y con «?», ríos de Mela (*Minius*, *Limia*, *Tamaris*, *Ulla*, *Laeros*, *Celadus*), laguna de Antela. | El director ve la v4 y elige la forma del inventario (A o B) |
| 24 | Roi · Iria · Antía (alto) | 🔄 **Necesidades por persona y primera persona en texto** (0046, 0048): contrato `diseno/necesidades-y-persona-contrato.md` (Roi, P370–P419; Iria apta con cambios). ✅ **A1 en main** (ADR 0047): `NeedsSystem` (descanso 0–100 y frío de la noche), dos comidas por persona, efectos en obra, siega y agenda; N1–N12 pasan. ✅ **A2a en main** (ADR 0049, 16-12): tiempo del día antes de la agenda, mojarse y secarse (aguante de 3 h, 0048), catarro con contagio en casa, mal de pecho restado de la mortalidad de fondo por tramos de edad (P403), gancho del humor y partes con causa («se empapó y ya tose»). ✅ **B1 en main** (ADR 0050, 16-12): modo persona en `galsim_texto` (`llevar <persona>`; vives el día franja a franja: mañana, tarde, velada y noche; órdenes 600–604; 0,4 ms por vista). Iria: sin veto (datos de A2a, frases de B1). ✅ **P415–P419 en main** (17-12): S1–S14, N1–N12 y K1–K11 pasan (S8 por edad entre −3,0 % y +0,3 %; K4a 20,0 %; N8 +13 %; V7 57,7 → 21,4 → 9,8 y vuelve a 63,1; K11 sin fallos: una familia sin adultos se une al pariente adulto más cercano); 150–152 ns por persona-día. Huellas de oro: fundación `0xD7B73226686939C3`, sin necesidades `0x871826ED82AE9FD7`. **Roi** valida la complicación subida (madura 2,2, vieja 3,8) | `galsim_needs_criteria --comprobar` con código 0 ✅ |
| 25 | Roi (alto) · Iria · Xoán | 🔄 **Dos modos de juego** (0052): el director pide elegir al empezar entre gestión (otro nombre) y persona, con objetivos, ritmo e interfaz propios; *Manor Lords* como referencia de la gestión (economía, lo militar, orden público) y *Kingdom Come: Deliverance II* de la persona (físicas, combate, conversación según el contexto); tiempo acelerado en tercera persona que vuelve a ×1 ante lo importante; menús sin teclas (apartado de Controles); mapa con niebla, caminos, castros, caza y zonas marcadas. ✅ `diseno/modos-de-juego.md` (Roi; Iria apta con cambios, hechos): «El común» y «Una vida» (P420), pilares comida, defensa y concordia, encargos, ambiciones, tiempo comprimido, niebla como lo que sabe tu gente; P420–P442. **Ronda 18–22 respondida** (0054, 17-12): 18 b; 19, mando mixto que diseña el estudio; 20, El común organiza la guerra y se lucha como persona (lo militar, desde cero, con más preguntas); 21 a con historias y misiones; 22 a con conversación cotidiana e inesperada; mapa ilustrado con personalidad y varias escalas; menú de la persona con iconos. ✅ **Mando mixto, historias, conversación y guerra** (Roi, 17-12; `diseno/modos-de-juego.md` §4.10, §10, §10 bis y `diseno/guerra.md`, P443–P472; Iria apta con cambios, hechos): **ronda 23–27 lista** con las posturas de todo el estudio. ✅ Revisión de M1 por Roi (P500–P506: menos charla y más ayuda, solo la primera charla corta, el hambre cansa despacio, votaciones acotadas por el recuento, quién cuida a los niños, incursiones de voluntarios; Iria apta). ✅ **Ajustes de Una vida y votaciones en main** (Antía, `claude/ajustes-vida`, 17-12; P539 de Roi): R2 2,04 cosas al día y CH5 1,76 cortes al día (antes «R3»); asamblea sale 60,4 · rebaja 22,7 · aplaza 11,0 · no sale 5,9, ninguna contra el recuento, insistir cuesta confianza también a las indecisas; ningún niño de menos de 6 años solo (P505); hambre ×0,9 desde el día 7 y ×0,85 desde el 21; 8 de los 13 puntos de la QA de Uxía en Una vida (faltan el orden de las Novedades y P522). Huellas de oro: fundación `0x1A26C940B4E182EF`, sin necesidades `0xFD923027D353D334`, sin construcción `0x8ADDEF38970DEB08`, sin habilidades `0xD2B3D2C9BEA646CC`. Demo: `docs/demos/una-vida.md`. ✅ **Zonas de trabajo y encargos en main** (Antía, ADR 0055, 17-12): `zona`, `zonas`, `zona sugerir`, `zona ofrecer`, `encargo` en el texto; campo, pasto, leña, caza, pesca, recolección y piedra y barro; mando mixto (lo comunal se manda, el campo se ofrece a una casa, que puede decir que no); encargos con «sí», «sí, pero después» y «no» con su razón; cupos que no agotan el monte ni el río. ✅ **QA de Uxía de las zonas (16 puntos) arreglada y en main** (Antía, `claude/zonas-qa`, 17-12; P542–P545: campos según caben, la ayuda elige el sitio que más rinde a 30 min o menos, cupo por temporada; veda de Iria en los textos y las notas): cada zona dice cuánto ahorra frente a «donde caiga», aviso de leña, validación al escribir. Con las zonas sugeridas (50 partidas): +19 % de comida del monte, +18 % de kcal por hora, −29 % de camino a los campos, +53 % de leña, 966 cargas de piedra; Z1–Z11 cumplen (Z11 70 %, justo). La leña ya se descuenta de la leñera (≈1 900 cargas al año), pero quedarse sin ella no tiene efecto: pregunta 28 para el director. Demo: `docs/demos/zonas.md`. ✅ **Charlas de Una vida** (Roi, `diseno/conversacion.md`, P530–P538; Iria apta con cambios, hechos): nadie se acerca sin un tema; confianza con tope, «lo que sabes» y compromisos; para M2 (faltan las 6 variantes por plantilla, P457). **Sigue:** Xoán, menú de la persona con iconos y mapa ilustrado; ✅ **M1 en main** (Antía, ADR 0053, 17-12): `galsim_texto --modo vida` (tres tarjetas para elegir quién eres, `seguir` con cortes del tiempo, `hasta-que-acabe`, `esperar`, `rutina`, gente que se te acerca y por qué; sin organizador, 18 b) y `seguir hasta aviso` en El común; los 5 fallos de la QA de Uxía arreglados (mojarse, casa, palabras normales, textos de `yo` y de la norma, hambre por grados); R2 = 2,13 cosas al día, 37 ns por persona-día, sin cambio de huellas; P473–P477 (Roi las revisa); Iria apta con dos retoques, hechos. Pendiente: R1 (6 cortes al año, mínimo 8) hasta que haya dilemas y robos. ✅ Maqueta de Xoán con la elección de modo, menús sin teclas y la comarca (fila 23). Uxía suma el papel de calidad (QA). | Documento con resumen de una página y ronda 18–22 enviada al director; maqueta con elección de modo, menús sin teclas y mapa con niebla, con visto bueno de Iria |

**Ayuda entre departamentos.** Quien termine antes coge la tarea de apoyo más útil del listón. Por ejemplo:
- Iria pone la base histórica de Xoán, Uxía y Roi.
- Xoán hace bocetos para Roi.
- Uxía marca el ruido de cada actividad.
- Antía revisa la viabilidad de lo que diseña Roi.

## Siguientes objetivos (en orden)

**Ahora (17-12, tras el informe de las 9:30):** ✅ ronda 23–28 respondida, «1a, 2c, 3a, 4a, 5b» → [0058](decisiones/0058-ronda-23-28-guerra-mando-y-zonas.md): guerra realista sin «Tiempos revueltos», peleas por momentos y en directo lo grande, robos ya, prestigio y rangos, y la leña y la piedra de las zonas se gastan; **el director va a añadir matices** (apuntarlos en 0058). Después de la QA 2: Antía, gasto de leña, piedra y bellota (28b, P510–P512) y prestigio con rangos en el «Mandar» (27a, con herramienta de pruebas). Roi: `guerra.md` con la 23a y G1 (robos, defensa mínima y agravios) junto a los conflictos de 0057. **Nuevo (director, 17-12 por la mañana, [0057](decisiones/0057-conflictos-con-intervencion-y-monte-que-crece.md)):** conflictos realistas entre pueblos, castros y gente de a pie, con desenlaces que el jugador puede cambiar interviniendo (robo de ganado entre castreños, raro), y el monte que vuelve si no se desbroza ni se recoge: Iria investiga lo que falta en la biblia, después Roi diseña y prepara las preguntas de rumbo para la ronda siguiente; Antía lo programa cuando esté el diseño. ✅ Antía: P522, orden de las Novedades, «Nace Sin nombre» y tú en segunda persona, en main (R1 13,2 cortes al año). Antía: la QA 2 de Uxía de Una vida (tablón 17-12: peticiones de ayuda de quien no está contigo y demasiado frecuentes, segundo corte de «Te hemos visto mal», parte tras `--cargar`, `casa` y el abrigo). ✅ Roi: P546 (peticiones de ayuda: una por persona cada 7 días, 2 por semana, solo de quien está contigo, lista de tareas, nunca a enfermos; métricas AY1–AY7) y P547 («¿Cómo estás?» solo enferma o por debajo de 35, rearme de 3 días, un solo corte; CE1–CE4): Antía las programa con la QA 2. ✅ Iria: la leña por casa (1 y 0,4 cargas, unas 5,9 t al año) cae dentro del rango por analogía de trabajo-tiempos §5.1 y se queda; la freza de la trucha, con la ficha del MNCN-CSIC (`evve_trucha_comun`; la del MITECO, bloqueada, en tareas-pc §4.15). Antía (técnico): la prueba lenta de Windows `rendimiento_sistemas_6000` falla por ruido del ejecutor (21–22 s con tope 20; pasa con 8–14 s): medir CPU o repetir una vez. Xoán: menú de la persona con iconos. M2 de las charlas cuando esté P457.

0. **Calidad visual (listón: *Kingdom Come: Deliverance*, 0014), en marcha.** Siguientes pasos:
   - investigación de personas realistas del Noroeste (0014 §4);
   - cabras y cerdos, y gente haciendo tareas (moler, hilar, acarrear);
   - preparar el paso a Unreal en `tareas-pc.md`: licencias de Megascans, Poly Haven y MetaHuman, cadena de importación y porción vertical.
   - La nube LiDAR del CNIG solo se puede descargar a mano (`tareas-pc.md` §5).
   - ✅ Veto de Iria a la crónica, resuelto el 16-12 (rótulo fijo «Imagen: el castro hacia el 50 a. C. (reconstrucción)»). Siguiente: vistas fijas con el parapeto de tierra dominante, croa de tierra pisada, brezal y piedra de varios tamaños (Xoán, con referencias de Iria).
1. ✅ **Reglas de pareja (0018 §1–3) y nombres reconstruidos (0015 §1):** en main desde el 15-12, con las cifras en 0018.
   - Antía, a continuación: una prueba de rendimiento en la CI. El coste crece al cuadrado con la población (`demography.cpp`, búsqueda de pareja; `naming.cpp`): 15 000 personas tardan 42 s. `fundacion.html` ya está corregido.
2. **«Un año en Castrolandín» (0020 §1),** en la rama `claude/un-ano-en-castrolandin`; se enseña al director antes de integrarlo. Son unas 4–6 sesiones.
   - **Qué es:** un prototipo jugable en texto que se detiene en cada estación para influir en la asamblea, con 2 o 3 dilemas que salen de la simulación.
   - **Roi:** documento en `docs/diseno/` y catálogo de actividades y lugares (unas 12 actividades, 6 lugares y 3 franjas al día). Además, clasifica `pendientes.md` en rumbo y detalle (0020 §2).
   - **Antía:** agenda por franjas y cola de órdenes reproducible (en el registro de sucesos y en la partida guardada); las reglas de pareja ya están en main.
   - **Criterio de aceptación:** se juega un año completo de 4 estaciones desde la línea de comandos con la misma semilla, dando el mismo resultado; cada orden queda en el registro de sucesos; guardar → cargar → continuar idéntico.
3. **Mapa de habilidades (0017 §3):** propuesta en `docs/diseno/` con:
   - los diez niveles y su curva de experiencia;
   - las ventajas a elegir, empezando por la caza;
   - quién elige las de las personas que no lleva el jugador.
   - Se le enseña al director para que lo compruebe.
4. **Trabajo diario a `data/` (0015):** esquema de tareas, cargador, validador y pruebas con las cifras revisadas. Después, el diseño de trabajo y alimentación (H1.5), con el coste de combinar tareas.
5. **Investigación:** epidemias con causas y contagio reales (0016 §4) y personas realistas (0014 §4).
   - Iria:
     - guía de habla y entrada del códice sobre el castellano como licencia creativa (0020 §5);
     - códice v0 (qué se sabe, qué se discute y qué se reconstruye, con fuentes);
     - cotejo de los textos clásicos sobre Roma, que es lo más flojo de la biblia junto con el Neolítico y el Bronce.
   - Uxía: fuentes de sonido de Castrolandín por estación, marcadas como reconstrucción, y música «arqueológica» (0020 §4). Ya puede leer las licencias de Freesound, xeno-canto y Sonniss.
6. **Diseño de relaciones y comunidad (H1.6):**
   - asamblea con autoridad desigual entre casas;
   - obras comunes, ayuda mutua y turnos de pastoreo;
   - escala de disputas y banquetes;
   - árbol de decisión de los huérfanos;
   - el gestor que influye (0018).
7. **Siguiente ronda de preguntas (0020 §2):** solo las de rumbo, 5 como máximo, con el mapa de habilidades. Las del tiempo de cada año y del ganado que Roi clasifique como de detalle se aplican como provisionales.

## Bloqueos

- **Del director:**
  - sus notas sobre el menú dentro del juego (gestor y persona), «completo e intuitivo» (0040 §6);
  - cuándo se hace la primera sesión en el PC de trabajo, que es el de su hermano porque el suyo no da la talla (0040 §7), para empezar Unreal (pregunta 14 de `pendientes.md`);
  - opcional: una cuenta de Freesound, si quiere que bajemos sonidos de allí (0020 §3); la clave se pide con el formulario seguro del entorno;
  - visto bueno a `diseno/personas.md` (H1.1);
  - dos frases sin terminar: «… tu familia te ayudará pero eso…» (0024 §1) y «Luego también.» (0025); mientras, se aplica lo decidido;
  - confirmar los cuatro puntos interpretados de `docs/informes/preguntas.html`, si alguno no es lo que quería.
- **CI de GitHub:** estuvo parada el 16-12 desde las 03:19 UTC por la facturación. El director hizo **público el repositorio** el 16-12 hacia las 10:40 UTC (0032 §1), y se relanzó la CI sobre main (5ed9d1d). ✅ La CI tiene un paso propio de rendimiento (Linux y Windows, ADR 0041, 16-12).
- **PC de trabajo (H0.6):** el del hermano del director (0040 §7); el del director no da la talla. Las cifras exactas se miden la primera vez que el estudio trabaje en él (`tareas-pc.md` §1).
- **Red de la nube:** varias revistas y repositorios académicos siguen bloqueados (Redalyc, OpenEdition, PubMed y PMC, nature.com, link.springer.com, *Minius*, MeteoGalicia, AEMET, mapa.gob.es y fao.org, entre otros; la lista de cada tema está en las «Lagunas» de su documento). Habrá que proponer al director permitirlos o leerlos desde el PC (`tareas-pc.md` §4). El IGME ya está permitido (15-12), y también Freesound, xeno-canto, Sonniss, Fab y la web de Epic (0020 §3).

---

## Hoja de ruta

Orden aprobado por el director el 16-12 (0024 §3). Cada hito termina con una demo: qué ha cambiado, cómo probarlo y en qué fijarse.

### Fase 0 · Cimientos

| Hito | Criterio de aceptación (medible) | Estado |
|---|---|---|
| H0.1 Estructura y memoria | Existen todos los archivos de `<memoria>` de `CLAUDE.md`; `vision.md` es copia literal | ✅ |
| H0.2 Biblia histórica inicial | 10 documentos de `docs/historia/README.md` escritos; cada afirmación con etiqueta de certeza; cada fuente citada consultada; revisión del subagente `revisor-historico` sin hallazgos de gravedad alta | ✅ revisión aplicada; fuentes solo legibles desde el PC en `tareas-pc.md` §4 |
| H0.3 Decisión técnica y núcleo | ADR registrados; núcleo compila sin avisos y pasa las pruebas en Linux y Windows (CI verde) | ✅ |
| H0.4 Entrevistas con el director | Rondas 1 (pilares, nombre, idiomas) y 2 (prototipo) respondidas y en `docs/decisiones/` | ✅ (0004 y 0008) |
| H0.5 Hoja de ruta aprobada | El director da el visto bueno a esta hoja de ruta (o la ajusta) | ✅ 16-12 (0024 §3: la comarca antes que toda Galicia) |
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

### Fases siguientes (orden aprobado, 0024 §3)

Listón gráfico de todas las fases: *Kingdom Come: Deliverance II* (0014, 0023 §3). Construcción libre desde la Fase 2, con ayuda inteligente y la planta excavada como patrón de lo que levanta la comunidad sola (0024 §1). Los pueblos documentados (*Cileni*, *Grovii*…) servirán de facciones en las fases 4 y 5 (0024 §2).

| Fase | Objetivo | Criterio orientativo |
|---|---|---|
| 1 bis · Menús y campaña de Castrolandín (0036, 10a) | Menús de inicio, pausa, gestor y persona; campaña de Castrolandín con historia, objetivos y sucesos; primero en el texto, después en Unreal | La campaña se juega de principio a fin en `galsim_texto` con sus objetivos medidos por la simulación |
| 2 · Construcción y herramientas | Construcción bloque a bloque con piedra irregular; herramientas cuya calidad depende de quién las hace | Reproducir en el juego una casa y un tramo de muralla de un yacimiento de referencia con sus medidas y materiales |
| 3 · Economía, recursos y comercio en la comarca | Producción, excedentes e intercambio con muchas variables entre los castros vecinos, sobre el terreno real de Cuntis | Precios e intercambios explicables por las variables; sin bucles de riqueza infinita en 200 años simulados |
| 4 · Mapa real y mundo vivo | Galicia 1:1 con relieve, costa, ríos y vegetación por época, creciendo por zonas desde la comarca; simulación por niveles de detalle | Mapa completo cargable; cambiar el foco entre comunidades sin incoherencias de población ni recursos |
| 5 · Política, alianzas y diplomacia | Relaciones entre comunidades, parentesco y prestigio | Alianzas y rupturas con causas trazables |
| 6 · Guerra | Combate entre Mount & Blade y Total War | Batalla de prueba con bajas, moral y terreno coherentes |
| 7 · Eras, transiciones y Roma | Transiciones graduales y director de eventos histórico | Los sucesos romanos se activan en ventanas coherentes y se puede sobrevivir con estrategias realistas |
| 8 · Dificultad, velocidad y época de inicio | Elección de época, dificultad y velocidad del tiempo | Cada época de inicio jugable 50 años sin anacronismos detectados por el revisor |
| 9 · Pulido | Sonido, interfaz, rendimiento, localización | Objetivos de rendimiento cumplidos en el PC de referencia |
| 10 · Personaje propio (0014) | Crear un personaje y jugar con él en primera o en tercera persona, además de la vista de gestor | El personaje creado vive con las mismas reglas que el resto; cambio de cámara y de modo sin cortes ni pausa |
