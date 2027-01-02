# Diario del estudio

Una entrada por sesión: fecha, qué se hizo, qué se decidió y qué sigue. La más reciente, arriba.

---

## 2027-01-02 · Pausa

- **Qué pasó:** el 28-12 por la noche se acabó el uso semanal (se renovó el 1-I) y se pararon las tres Antías a mitad de trabajo. El 2-I, el director pidió: «pausa el desarrollo del juego».
- **Qué se hizo:**
  - lo que quedaba sin guardar de `claude/confianza-prestar` se subió como WIP, y las otras dos ramas ya estaban subidas;
  - no se empieza nada nuevo;
  - ESTADO dice dónde quedó cada cosa.
- **Qué sigue:** nada hasta que el director diga que se retoma.

## 2026-12-28 (día y noche) · De «no se puede hacer nada» a un plan para que sea un juego

- **Qué se hizo:**
  - **Tarjetas:** las de las cinco paradas, en el texto y en Unreal (ADR 0099). La víspera baja de 910 a 256 palabras; el robo, de 172 a una tarjeta de 55.
  - **La escena con su hora:** ya no va un día por delante.
  - **El portátil:** botones (pedir a alguien, quemar, senda, postura, guardar y cargar) y un vídeo jugando en Unreal. Uxía hizo otro del texto.
  - **Auditorías:** el mapa de Roi (`jugable.md`: 33 de 75 acciones con botón y resultado), la prueba de Uxía («hay mundo pero no juego: nada puede salir mal») y la sincronía de Unreal de Antía.
  - **La Crónica nueva** y las escenas de lo que pasa (0102).
  - **La semana 1 del castro:** asamblea en corro, cestos de lo prestado, frío junto al fuego, y fuera las cuatro propuestas que no hacían nada.
  - **La verdad:** que el juego diga lo que de verdad pasa (P1824–P1828).
  - **El peligro de 0016 medido:** no se cumple (+8 % de muertes en la mala cosecha grave; crecimiento del 1,1 %). Roi e Iria calibraron.
  - **Prosperar:** investigación de Iria (23 mejoras) y diseño de Roi.
- **Qué se decidió:**
  - 0098 (tarjetas y pausa de mecánicas);
  - 0100 (68 a, 69 a, 71 a, ritmo 5/20);
  - 0101 (70 a; el castro por dentro primero);
  - 0102 (la Crónica);
  - 0103 (tres sensaciones, *Manor Lords*, primera persona en pausa);
  - 0105 (73 b, 74 b, 75 a, 78 a, 81 a).
- **Qué sigue:** las tres Antías (peligro, pleitos, confianza y prestar); después, prosperar (yunta, guardar mejor, abonar); el portátil compila la Crónica y la semana 1 y graba el vídeo del 4-I «La primavera, primera pasada».

## 2026-12-28 (madrugada) · «No es intuitivo»: decidir con tarjetas (0098), Fab bajado y caras MetaHuman preparadas

- **Qué se hizo**
  - **Arte del portátil:** caras, barbas, peinados, ropa con manto y fíbula, cuchillo, gestos de hilar y recoger, y árboles por estación. Iria lo revisó sin veto y la sesión del portátil aplicó sus cambios. El director bajó con el portátil 20 fichas de Fab (§10.3), y el roble Megaplant abre en la 5.9 (§10.4).
  - **Xoán:**
    - `fab_montar.py`, que monta lo de Fab de una sola orden (§10.7; falta lanzarlo en el portátil tras juntar main);
    - el reparto de las 36 personas MetaHuman, con su guion;
    - peinados, barbas y cintas propios en tarjetas de pelo (54 FBX).
  - **Iria** revisó el reparto: corrigió las estaturas de los jóvenes y las edades de los padres, y vetó las capturas con pelo o ropa de serie (`strip_stock` y `NO_JUZGAR`). Revisó también los peinados (§2.14), y Xoán aplicó los cambios.
  - **Antía** hizo la segunda vuelta y el remate del regalo y las bodas: el lazo a la vista, el tamaño del regalo, quien viene a casarse no encabeza la casa, E-M30-c con Wilson (P1800) y la razón del «nada» con una sola definición. Roi concretó el manto (P1799).
  - **El director:** «no es intuitivo jugar, ves textos larguísimos y parece imposible tomar una decisión». Uxía midió cada momento de decidir (`qa/qa-decidir.md`) y Roi diseñó las tarjetas (`diseno/interfaz-decidir.md`, P1801–P1813). Xoán hizo las maquetas de antes y después y las piezas del kit (`arte/tarjetas-unreal.md`). Antía estimó 15–18 días.
- **Qué se decidió:** **0098 («64a 65a 66a 67a»)**: tarjetas con botones, poco texto sin pedirlo, una guía del primer año que se elige y «Lo que toca», y las mecánicas nuevas en pausa hasta que alguien nuevo juegue el primer año sin escribir. El arte de 0095 sigue.
- **Qué sigue:**
  - Antía: la base de las tarjetas y el día 0 (`claude/tarjetas-base`, ADR 0099).
  - Iria: las frases cortas de las cinco primeras paradas (`claude/iria-tarjetas`).
  - El portátil: juntar main (la ropa) y lanzar §10.7 y §10.6.

## 2026-12-27 · Unreal más rápido (0095), Fab, la CI en trozos y todo en main

- **Director:** «59 a poco a poco» (0093). Preguntó por qué Unreal se ve feo; ronda 60–62 respondida «60a 61a 62a» (0095): la escena entera en el portátil, Megascans y MetaHuman, y más arte.
- **Hecho:**
  - Xoán: 54 fichas de Fab, los pasos del director (`tareas-pc.md` §10), el plan de MetaHuman (36 personas, creadas en el PC del hermano) y la lista de arte de la demo (`docs/arte/`).
  - Iria: sin veto; 32 fichas valen y 22 con cambios. Página de fichas para el director, creada como artefacto.
  - Antía: la cuarta vuelta de la QA de la mesa (P1761: una sola definición de la falta de simiente) y la E4a en tres vueltas (el lazo del regalo, E-M30 −28 %; el convite, −30 %).
  - Antía: los datos nuevos de la comida, otra vez juntados, con P1661–P1666 (QC7: la noche de Una vida nombraba las casas con la agenda del mundo real; arreglado). `galsim_tests` en 48 trozos (ADR 0096).
  - Roi: P1680–P1689, P1700–P1706, P1720–P1738 (CF18), P1740–P1744, P1750–P1752 y P1760–P1763. Iria: frases 31–35, E4a, CF18 y Germania 15 cotejada.
  - En main: 1d632b4, 76cbcdd y 2236130; CI en verde las dos primeras.
- **Incidencias:** el contenedor se reinició de madrugada y se cortó CF18 (retomada); un «se ve» (`mesa_se_dice`) cambió con los datos nuevos (una casa sin decir nada, no dos).
- **Sigue:** CF18 (Antía), AS1 y lo que devuelve Roi, la sesión del portátil y las fichas de Fab del director.

## 2026-12-26 · Unreal en el portátil, colocar en main y la integración de la noche

- **Hecho:** en main, colocar cabañas (núcleo, texto e interfaz C), el duelo, la QA 4 del robo con la QA 5 de la 804 y el modo portátil de `primera.ps1`; CI verde. Arreglado un aviso de MSVC que puso la CI en rojo (ec3d03b). En la rama: DU12a (guardar y cargar), colocar 2 y 3 (13 sitios el año 1, la cabaña empezada que no viaja, «bueno» desde +1, el aviso de la cabaña de otra casa), QA 4 de la comida, QA 6 del robo, el corte de las plantas, la auditoría de LOD de Xoán y la lista visual del PC del hermano. Uxía: el tema de la apertura (caramillo y tarareo sintetizados) y las QA 5 y 6. Iria: la música del Hierro, interiores, piezas (puñal de bronce y hierro), frases del duelo, colocar y robo, «el parapeto».
- **Decidido:** [0089](decisiones/0089-ronda-55-56-aportes-y-musica-de-la-apertura.md) y [0090](decisiones/0090-unreal-en-el-portatil-en-minimo-y-jugar-en-el-pc-del-hermano.md). Provisionales hasta P1624.
- **Incidencias:** el disco de la nube se llenó con 126 worktrees (limpiado; regla en `estudio.md`); dos veces el límite de 5 horas paró a todos (se retomó).
- **Sigue:** la integración (5 casos «se ve») y subirla a main; la sesión del PC en el portátil (compilar y primera apertura en modo portátil); colocar de la QA 6; el duelo de la QA 5.
- **Mañana (nube, el director dormía):** en main la integración 26 (480faf3) y el duelo completo con la QA 6 de colocar y las dos frases de Iria (0d74f15; ctest 134/134, `galsim_tests` 495/495). **La sesión local del portátil trabajó de noche** (`claude/pc-portatil`, juntada): el núcleo compila sin avisos y pasa 114/114 (las tildes de las pruebas fallaban con la consola en CP850: `ENCODING NONE`); **el editor de Unreal 5.9 compila** con el proyecto tras cuatro arreglos de la 5.9; las 187 piezas de las cabañas entran con sus LOD; dos informes de fuentes de §4 con propuestas sin aplicar. En marcha: Antía (P1625–P1627 y retoques de la despensa, `claude/duelo-3`), Iria (aplica las fuentes del PC a la biblia), Xoán (volcados de la despensa con la bellota) y Uxía (QA del duelo, la historia del robo y colocar).
- **Tarde (nube):** en main b4db069 (CI verde: el duelo con lo del portátil, la QA de Uxía del duelo y el robo, volcados con la bellota, el puñal de San Cibrao, las fuentes del PC en la biblia, P1628–P1638) y 8cf64d0 (los arreglos de esa QA, Antía: R6, R7, D1, C10, C12, G1, C13 y P1628–P1631; Iria apta sin veto; Roi P1639–P1641; ctest 138/138 y `galsim_tests` sin fallos). En marcha: Antía ×4 (datos de las fuentes, la mesa del trueque E3c, la gente de fuera, criterios D6–D8b y RH5).
- **Noche (nube):** juntado en la rama del estudio (399d470; ctest 147/147 antes de la última unión):
  - los criterios del duelo D6–D8b y RH5;
  - la hoz más larga de Xoán;
  - la mesa del trueque E3c con su remate (espera de 56 días, «vale solo para hoy», medidas de Iria; E-M27 0,35 al año y 4 el peor);
  - la gente de fuera con su segunda vuelta (H-F1: quien se va se lleva a sus hijos; P1658: la casa que acoge da hasta la siega; GF10 +26,8 %; GF3 2,11 no cumple ≥ 2,5);
  - las Novedades juntadas (NV1 p90 15);
  - P1660.
  
  Pregunta 59 lista con las posturas de los cinco, todos a; la cita de Pereira Menaut queda por comprobar (`tareas-pc.md` §4.31). En marcha: Antía ×2 (juntar los datos de las fuentes, `claude/datos-fuentes-pc-2`; la E4a, `claude/economia-e4a`), Iria (frases de la mesa y de la casa nueva, la fíbula de fuera), Uxía (QA de la mesa y la gente de fuera) y Roi (G7 de las vacas con vecinos 7,8 %, la parida de 6 días, QC7).
- **Más tarde (nube):** en main c6eafe5 (CI verde) y 1d632b4.
  - La primera vuelta de los arreglos de la QA de Uxía: «Sin nombre» el día de la llegada, `aceptar` con una contraoferta vieja y nueve más.
  - La E4a (ADR 0092): ctest 159/159 y 516 casos.
  - El director respondió la 59, «a poco a poco» (0093).
  - Roi decidió la QA de la mesa (P1680–P1689), G7, la parida y QC7 (P1661–P1666) y lo de la E4a (P1700–P1706, el lazo del regalo).
  - Iria: frases 31–34 y E4a, sin veto. La fíbula de quien llega, «vale con cambios».

## 2026-12-25 · La D5 de la despensa, la QA 3 del robo, las huellas y colocar listo para programar

- **En main:** P1469–P1473 (Antía, §21.17; PL1c era un fallo de verdad con dos robos la misma noche, arreglado con prueba; ctest 90/90); la **D5 de la despensa** (la interfaz C para Unreal sin Tratos: cada pantalla es una vista que el texto imprime y la interfaz copia; 110 691 comprobaciones contra la maqueta; ctest 90/90; sin compilar en Unreal, tareas-pc §3.28); la **QA 3 del robo** (Uxía: 11 de 15 arreglados y 0 críticos nuevos; Roi P1474–P1479; Iria §21.19 y §21.21; Antía §21.20: dos robos en una parada con números, los tres caminos, «no se supo quién fue», 10g sin repetir; ctest 97/97). CI en verde en cada subida.
- **Arte (Xoán, revisado por Iria):** las huellas en el barro que borra la lluvia (U3c; zapato [RECONSTRUCCIÓN], zancadas [SIN VERIFICAR]) y el arte de colocar (U3b): estacas, cordel, remates bueno/sirve/malo, cabaña fantasma, iconos de la ayuda y capa de pintar. Iria: el «malo» siempre en aspa, nunca en cruz; sin ortiga; «retama».
- **Colocar, diseñado:** Roi (§5.8, P1480–P1488) e Iria (§5.8.2, P1489; viento de Castrolandín en `paleoambiente.md` §1.3).
- **Director:** «seguid así, a tope» (dos veces). Ninguna pregunta abierta.
- **Sigue:** Antía, P1412 (ir a por el ganado, `claude/robo-804`); después colocar en el núcleo y el texto (§5.8.1), y la E3c.

- **Tarde y noche (decisión [0088](decisiones/0088-aprovechar-el-uso-hasta-el-viernes.md): «dale a tope… llegar al viernes sin créditos»):** hasta ocho encargos a la vez. En main: P1412 (la 804) y la 804b (defienden los que acuden; ceden en el 46 %; ctest 103/103), y una tanda grande de diseño, historia, arte y sonido, todo revisado por Iria: seis entradas del códice; E4 y aportes de cada casa (Roi §19); «¿por qué?» a un clic (§16, con la siega corta y el prestigio gastado); apertura de 60 s y muertes y nacimientos (§17); gente de fuera (`gente-de-fuera.md`); QA 4 de Uxía con decisiones de Roi (P1530–P1544) y frases de Iria; herramientas de mano, interiores de la cabaña, huellas y solares; sonido de U3b, U3c, la apertura y la primera persona; huecos de la biblia para la demo cerrados (caras, ropa, gestos, duelo, llegada, tizón).
- **Preguntas preparadas (no bloquean):** 55 (lo que pone cada casa, ¿en la demo?) y 56 (¿música en la apertura?); falta la postura de Antía.
- **En marcha:** Antía ×4 (colocar, duelo, QA 4 de la comida, QA 4 del robo); Xoán con los cambios de Iria en los interiores. Pendiente: lo que se pierde al cargar una partida (Uxía, DU12a).
## 2026-12-24 · Las QA 1b y 2 del robo en main; decisión 0087 (49 b, 50 a)

- **Director, «1 b) 2a)»** → [0087](decisiones/0087-ronda-49-50-gente-de-fuera-y-castro-sin-jugador.md): la gente de fuera llega rara vez y con causa, y la asamblea decide (después de la demo); el castro sobrevive solo los años normales y el jugador lo lleva más lejos (confirma P1302–P1305 y P1347–P1351). Ninguna pregunta abierta; la siguiente, la 55.
- **QA 1b del robo, en main** (Antía, ADR 0063 §21.10): frases de Iria §21.9, acusar pronto (P1456), `herida_ya` (P1457), la racha de «(aún …)» de la despensa, que era histéresis y se corta a 30 días (P1458), y Wilson en los criterios pequeños (P1459). ctest 76/76 antes de subir; CI en verde.
- **Roi, P1465–P1468** (§21.14): CF3 C era un fallo de código (P1444 se aplicaba a toda prueba, no solo a la res vista); RI4c mide lo vuelto en 30 días; RI5b por vecino; `--perseguir` con 150 semillas.
- **QA 2 del robo, en main** (Antía, §21.13, sobre la QA de Uxía y P1460–P1464): el parte ya no nombra al ladrón cuando la partida llega tarde; `dormir` en Una vida tras «dejar»; el intento del cercado sin caso; pedir ver el ganado con su recelo; la pista fuerte; la charla 10g del robo a otra casa (96 %, sin nombres que no se sepan); 14 casos «se ve». Iria, apta (§21.15; cambié «acabó: se dio por perdido»). ctest 90/90. CF3 C, RI5b y RI5c ya cumplen.
- **Roi, P1469–P1473** (§21.16, medido con `--datos`): RI4c con «ver el ganado», `ver_pedir_recelo` 15 y RI12b, Wilson en W10 y W10b, RI3 sin acusaciones; PL1c (1 de 1 558) es un fallo de código.
- **Xoán:** volcados de la despensa a la versión 5 y láminas con la holgura que ve el jugador (`docs/capturas/interfaz/despensa-v2-comida.jpg`); 0 diferencias con el texto.
- **Orden de la casa:** tablón archivado (55 mensajes del 22-12); el contenedor se reinició una vez sin perder nada.
- **Sigue:** Antía, P1469–P1473 y PL1c (`claude/robo-qa2b`), y después la D5 de la despensa (interfaz C sin Tratos); Uxía, la QA 3 del robo (`claude/uxia-qa3-robo`); P1412 (ir a por el ganado a su castro) y la E3c (la mesa en Una vida) después.

## 2026-12-23 (mañana) · El robo según la situación y el cercado en main; ronda 51, 53 y 54 (0086)

_Encargo del director (decisión [0085](decisiones/0085-ronda-46-48-y-52-aportes-colocar-robo-y-primera-persona.md)): el robo depende de la situación, con pelea en directo si los alcanzan e investigación si no se sabe quién fue; y, de noche, «trabajad toda la noche»._

- **El robo según la situación, en main** (Antía, ADR 0063 §21–§21.2):
  - los alcanzados eligen primero: sueltan el ganado y huyen, o se plantan (P1410);
  - lo que sabe el castro de cada robo, con el rastro del alba que borra la lluvia, pistas, `acusar`, `preguntar`, `ver-ganado` y `dejarlo` (P1413–P1417, P1428–P1433);
  - el cercado: si los oyen, acuden la casa robada y sus parientes, con palos y piedras (P1411);
  - ctest completo 66/66 antes de subir.
- **Las frases y la QA:**
  - Iria, apta sin veto, con 6 frases cambiadas (§21.4);
  - Roi decidió el cercado (P1434–P1440);
  - Antía lo programó todo con `robo-forzado` (el mismo gancho que usará la demo) y la despensa que no se contradice (DV1b): ctest 67/67, en main.
  - Uxía hizo la QA 1 del robo (`docs/qa/qa1-robo-situacion.md`): 2 fallos graves, 9 medios y 3 bajos. Roi decidió P1441–P1453 (§21.5) e Iria escribió unas 45 frases (§21.6). Antía los programa en `claude/robo-qa1`.
- **CI:** Windows se puso en rojo en main por un aviso de MSVC (C4334, `1U << x` con 64 bits) en `test_theft.cpp`. Lo arreglé antes de integrar nada más; volvió a verde.
- **Director, «1 b) 2 a) 3 a)»** → [0086](decisiones/0086-ronda-51-53-54-despensa-calendario-y-pelea.md):
  - la despensa nueva entra en la demo sin la pestaña Tratos;
  - una sola demo con todo lo de 0085, hacia el 26-11-2027;
  - la pelea se ve en el terreno y se decide en el momento (luchar tú llega con la guerra).
- **Una unidad por cosa** (P1315, Antía): las obras y las zonas dicen jornadas con una sola cifra («castro: una jornada y media»). ctest 68/68 en su rama; entra en main en cuanto la CI de la subida anterior acabe en verde.
- **Orden de la casa:** tablón archivado (233 mensajes a `docs/tablon/archivo-2026-12.md`) y 23 carpetas de compilación de ramas ya integradas borradas (de 8 a 28 GB libres).
- **Sigue:**
  - Antía: la QA 1 del robo; después, la interfaz C de la despensa para Unreal (D5, sin Tratos) y P1412 (ir a por el ganado a su castro).
  - Roi: las fechas de la demo en `demo-unreal.md` §15.2.
  - Uxía: la QA 2 del robo con `robo-forzado`, cuando entren los arreglos.
  - Xoán: los volcados de la despensa con el formato nuevo.

## 2026-12-22 (tarde) · La despensa nueva (0084), la E2d en Una vida y la tanda e de calidad

_Encargo del director (decisión [0084](decisiones/0084-despensa-por-estados-categorias-y-graficas.md)): la despensa debe decir el estado de cada cosa con colores (escasez, justo por ahora, suficiente, para un año malo, sobra), bajar a las cantidades y a cada casa, con gráficas de comercio y filtros de tiempo; y estudiar un almacén común en manos del jefe (pregunta 52, sin contestar)._

- **Despensa v2 en main hasta D2:**
  - el volcado para Xoán;
  - los cinco estados con cuatro rayas por cosa;
  - la historia de 35 días y 104 semanas por casa, guardada en la partida;
  - la herramienta `--despensa2`.
  - Roi decidió los criterios de detalle (P1389–P1390, P1400–P1402). Iria revisó las palabras («comida escasa / justa por ahora / de sobra», «no dura ni una luna»).
  - Antía bajó el coste por debajo del de main (la multiplicación y la división de `Fixed`, más rápidas con los mismos bits) y la memoria de 92 a 43 KB. Los 80 ns se confirman en el PC (ADR 0041).
  - Cumplen DV3, DV4, DV5, DV7, DV8 (en instrucciones) y DV9.
- **E2d parte 4 en main:**
  - en Una vida, las peticiones de comida entre parientes se deciden en persona (905, 903, 904 y 906);
  - el parto con la acompañante en casa de la madre.
  - Iria quitó tres marcas «[→ IRIA]» que se veían en pantalla. Desde entonces las marcas solo van en la nota final del departamento.
- **Tanda e de calidad en main** (salvo la charla):
  - metas del año con +8 % de ganado y +3 de confianza (P1399);
  - nadie empieza la partida siguiéndote (techo de 60);
  - concordia, la matanza contada y el porqué de cada voto;
  - el acopio que para cuando sobra (P1352, con la raya por material de P1403 aún por aplicar);
  - la duda con «pero» y los oficios sin cifras.
  - Iria cambió dos frases y no vetó ninguna.
- **Pruebas:** ctest completo 49/49 (despensa) y 60/60 (con la tanda e) antes de cada subida a main.
- **Sigue:**
  - Antía (una): P1402, P1403, D3 (el mes que viene) y D4 (gráficas en el texto).
  - Antía (otra): la obra parada (P1353) y la charla (P1354–P1355).
  - Xoán: la maqueta de la despensa con los volcados; está esperando el permiso del director en una ventana.
  - Pendiente: la pregunta 52 (almacén común) y la ronda 46–51.

## 2026-12-22 (madrugada) · Informe para el director (mañana del 22-12)

_Encargo de la noche del 21-12 ([0082](decisiones/0082-a-tope-calidad-profesional-y-unreal-rapido.md)): adelantar todo lo posible para Unreal, arreglar lo que no parece profesional y acercarse a las referencias. Para la persona, *Kingdom Come: Deliverance II*, como confirmaste._

- **Unreal desde la nube, en main.** Nada se ha compilado aún en Unreal. Cada pieza tiene sus pasos para el portátil en `tareas-pc.md` §3.18–§3.23.
  - **La conexión con el juego está completa** (bloques 4 y 5): Unreal juega la misma partida que el texto, en El común y en Una vida, y sale idéntica letra a letra en los guiones de prueba.
  - **Capa de juego U1–U2:**
    - cámara del gestor;
    - cabañas que se levantan pieza a pieza según la obra, con la puerta al sureste (Iria);
    - gente que anda a su sitio en cada franja;
    - ganado que pasta y se tumba;
    - tabla de gestos por tarea, sitio y edad;
    - velocidades: pausa, ×1–×3 y «hasta el próximo aviso».
  - **Ritmo** (Roi, P1318–P1324): a ×1, un día son 2 minutos. Se ve salir y llegar a la gente; el camino de en medio se acorta solo lejos de la cámara. Un año a ×3 sigue durando unos 18 minutos.
  - **Arte propio para importar:**
    - ganado (vaca, oveja, carnero, cabra y cerdo) con esqueleto y 6 movimientos, en una segunda pasada que mejoró mucho el modelado;
    - 13 objetos de casa;
    - campos de los 7 cultivos en cada fase;
    - montones por tamaños.

    Todo, con el visto bueno de Iria tras sus cambios. Los campos aún están en rama.
- **Más arte en main, con el visto bueno de Iria:**
  - cabañas rehechas: cubierta de brezo con hiladas, alero grueso y remate atado; barro desigual; tres variantes;
  - campos de los siete cultivos en cada fase y montones;
  - **kit de la interfaz** (barra de piedra, paneles, fichas, avisos, rueda de Una vida, iconos con motivos castreños), con dos pantallas de muestra en `docs/capturas/interfaz/`. El icono del códice era una pluma medieval y ahora es una laja grabada.
- **Calidad, primera tanda en main:**
  - en Una vida, la criatura que prometes cuidar está contigo;
  - `dia` y `semana` paran antes de cada asamblea;
  - sin números internos ni jerga a la vista;
  - cifras que cuadran entre pantallas;
  - tope de 60 al prestigio que llega solo;
  - menos catarros en verano;
  - guardias desde los 14.
- **Economía en main:** la ayuda entre parientes ya tiene órdenes. Pedir que una casa preste a otra solo vale entre parientes; también se puede perdonar y abrir lo apartado a una casa (palabra de Iria: el grano se guarda en cada casa, y un granero común se discute).
- **Calidad** (0082):
  - Uxía jugó dos años y dos vidas: ningún cuelgue en 6 000 órdenes, y 17 cosas que no parecen profesionales (`docs/qa/qa-calidad-0082.md`).
  - Roi decidió las de diseño (`docs/diseno/calidad-0082.md`): despensa con una sola cuenta, embarazo y parto visibles en Una vida, respuestas que casan con la frase, Novedades con lo grave arriba, y un tope al prestigio que llega solo, con metas del año y concordia.
  - Iria revisó las frases y las palabras.
  - Antía está arreglando todo eso.
- **Referencias** (Roi, `docs/diseno/referencias-distancias.md`): estamos cerca de *Manor Lords* en lo que no se ve (asamblea, razones, cuentas de la guerra) y lejos en lo que se ve (colocar, la economía a hombros y el cuerpo de la persona).
- **Más en main por la tarde:**
  - **la interfaz de la demo escrita en C++** con el kit de Xoán: barra, avisos, fichas, despensa, asamblea, zonas, crónica, selección con el ratón y la rueda de Una vida; sin compilar aún en Unreal (tareas-pc §3.27);
  - la E2e de la economía: partida de prueba de los préstamos y prestigio explicado por causas.
- **Incidencias de la noche:** la máquina de la nube se reinició una vez (nada perdido, todo estaba subido) y se llenó el disco con 54 carpetas de trabajo viejas de los departamentos; se borraron solo las que tenían todo subido (41 GB libres).
- **Preguntas (ronda de 5, la 46–50 de `pendientes.md`, con la postura de cada departamento):** colocar cabañas y campos; el robo en la demo; primera o tercera persona; gente que llega de fuera; y si un castro sin jugador debe ir bien.

## 2026-12-20 (noche) · Informe para el director (mañana del 21-12)

- **Cómo va:** el juego en texto ya tiene la despensa por clases de comida con la previsión de la cosecha, las charlas sobre la vida de las otras casas (M2b) y las visitas pulidas. Desde esta noche se prepara Unreal en la nube (0081) sin parar el resto.
- **En main hoy:** la E2 hasta la E2c-5, con **la ayuda entre parientes ya encendida** y la queja por un préstamo no devuelto; las miradas al campo; la QA 3 y la QA 4 de las visitas arregladas; M2b con su QA arreglada y sus retoques; Xinzo, «los de la otra ladera». Al final de cada integración, ctest debug 20–22/22.
- **Lo bueno:**
  - la familia te presta cuando entras en rojo y casi siempre se devuelve a tiempo (Roi, Antía);
  - las charlas dicen quién habla y desde qué lado, y los rumores tardan (Roi, Iria);
  - Iria no ha vetado nada.
- **Lo malo o riesgos:**
  - la ayuda entre parientes no baja el hambre de un mal año: solo evita tocar fondo (Roi, P1247; pregunta preparada para la demo de la E2);
  - lo de Unreal escrito en la nube no se puede compilar hasta el portátil (Antía);
  - no sabemos si la gráfica del portátil da para calidad alta.
- **En marcha esta noche:**
  - Antía, la simiente prestada y que pagar el pleito salde la deuda (P1267);
  - otra Antía, la interfaz C de la demo y el instalador del portátil;
  - Xoán: las cabañas listas para juego (24 piezas), los lugares sobre el terreno, las reglas de suelo y vegetación, las matas de reserva (tojo, xesta, brezo) y **la silueta de Alto do Castro** (parapeto, fosos y terrazas tallados en el relieve, casas de paja y humo), **en main** con Iria apta.
  - Antía (Unreal): la interfaz de los bloques 1–3 (el mundo del día, las personas y **los mismos textos que el juego en texto**, comprobado byte a byte), el instalador del portátil y el terreno colocado en el editor, **en main** (sin probar en el PC); ahora, el bloque 4 (El común desde Unreal: asamblea, despensa, zonas, encargos, prestigio y órdenes).
  - Antía (economía): la simiente prestada, la deuda que se salda al pagar el pleito y el texto de los préstamos (el parte, `deudas`, la ficha de cada casa), **en main** con Iria apta; ahora, las órdenes de los préstamos (pedir que una casa preste a otra, solo entre parientes por la 0080, y perdonar), los nombres repetidos con el patronímico y Una vida.
- **Preguntas:** ninguna que bloquee.
- **Parada:** a mediodía del 21-12 se acabó el uso semanal (se renueva el 25-12 a las 12:00). Se para sin créditos de pago. Quedan dos ramas a medias (la E2d-3 y el bloque 4 de Unreal), apuntadas en ESTADO.

## 2026-12-20 (madrugada) · «A tope»: la 4b cerrada, las visitas, la roga, el trueque y la pregunta 44

- **Director:** «a tope» (tres Antías a la vez, excepción al máximo de dos) y **«44a parientes y trueque»** ([0080](decisiones/0080-pregunta-44-prestamo-entre-parientes-y-trueque.md)): dentro del castro prestan los parientes y las demás casas cambian.
- **En main:**
  - las visitas de Una vida (562ec74) y la QA 3 de Uxía (7d89a9a), con las respuestas de Roi (§12.16) y las frases de Iria (banco §19);
  - los encargos de la roga (`construccion.md` §14) y del trueque (`economia.md` §17), y M2b lista para programar (§13.5);
  - la QA 1 de la 4b en tres tandas (e88f9c3 y la de hoy, ctest debug 19/19): Q1 era del núcleo (`System::after_load`); PR2 y PR2b miden ahora lo que cuesta perseguir enseguida (volver sin ganado); W10 ≥ 75 y W10b; en Una vida decide quien encabeza (P1100, demo `robo_vida.txt`); 8 cambios de Iria en las frases.
- **Decisión de producción (provisional, P1186):** Roi e Iria no coincidían en `dias` la noche de un robo; `dias` no para esa noche y al alba sale el texto de Iria («se oyó de noche»).
- **QA 2 de la 4b (Uxía):** 17 hallazgos, 2 críticos (guardar tras perseguir no cargaba; la muerte de tu persona atascaba el juego). Roi decidió P1188–P1193 (§20.17) e Iria redactó todo; Antía los arregló (§20.18) y quedó en main con ctest 19/19. Al morir tu persona, la vida sigue en un hijo, alguien de la casa o el pariente más cercano (P439 aplicado por fin).
- **E2 de la economía:** E2a, E2b y E2s hechas (ADR 0079). Iria pidió la simiente de escanda en grano limpio (110 kg/ha, P1198); Roi respondió con P1194–P1199 (miradas al campo, la leche del día sin racionar, grano y habas a partes). Con la escanda a 110, C1a 1,014 y C1b 17,9 (a 0,1 del tope; no hubo que parar). **En main** con ctest 19/19 pasado por Breogán; E-M17 (anchura de la previsión a 7 días) no cumple hasta las miradas al campo.
- **QA de la E2 (Uxía):** 0 críticos, 5 medios (la Comida no suma su «de qué», las habas a 0 casi todo el año, cargar cambia la ficha, «entre 200 y 200 kg», avisos de simiente por medio kilo). Roi decidió P1200–P1206 (§16.16) e Iria dio por apto comer grano y habas a partes (legumbre ~4 % de la dieta).
- **P1194, las miradas al campo, en main:** la previsión se afina a 45, 21 y 7 días de la siega; E-M17 cumple (anchura 37 %).
- **QA 3 de las visitas, en main:** en balde al alba con su motivo, el corte antes de salir, la visita rota y la visita que viene (P1175, aún rara: VV3 no llega). Roi amplió los motivos (convalecencia y puerperio, P1207) e Iria escribió la noticia de la muerte de una criatura cuando quien la lee es de su familia («tu pequeña»).
- **Arreglos de la QA de la E2, en main:** habas en la comida todo el año (6 % de lo comido, dentro del rango de Iria), la Comida suma lo que se ve, ninguna horquilla «entre N y N» ni avisos de simiente por gramos. M3 (la memoria de la despensa al guardar) va aparte, con la partida del texto en versión 4.
- **P1207–P1210, en main:** la persona que llevas, en cama, ya recibe visitas (no contaba: era un fallo); las visitas que vienen casi se triplican sin llenar de más los días. Iria escribió cómo te hablan a ti cuando vienen a verte. M2b, solo el paso 0.
- **QA 4 de las visitas (Uxía):** 1 crítico (con fiebre y obra prometida, el texto decía lo contrario de lo que pasaba), 9 medios y 8 bajos. Roi decidió P1219–P1226 (lo en balde no cuesta, no se ofrece una segunda visita para la misma velada, vienen vecinas a la recién parida) e Iria escribió las frases de la familia («Se nos ha ido», «He tenido una niña»).
- **E2c-1, en main:** la simiente sale de su cultivo, la leche del día no se tira y la ficha de la despensa va entera en kilos de verdad.
- **E2c-2 y M2b, en main:** la ayuda entre parientes está hecha pero apagada, porque casi nunca presta nadie (a los parientes tampoco les sobra); Roi decide la regla. Las charlas de la vida de las otras casas (M2b) ya cuentan pleitos, robos, matanzas y herencias; se entera de demasiados pleitos (CB4), y Roi decide.
- **La ayuda entre parientes, tres vueltas:** casi nadie prestaba porque a los parientes tampoco les sobra. Roi cambió el objetivo (la ayuda evita tocar fondo, no baja el hambre de un mal año) y la regla (se pide en cuanto se está en rojo); Breogán puso una espera de 28 días entre peticiones a la misma casa y dejó el peor año de E-M21 para la E2d. La ayuda se enciende.
- **QA 4 de las visitas y QA de M2b:** los arreglos de la QA 4, en main (con fiebre ya no sales, y el texto dice lo que pasó). La QA de M2b (0 críticos, 6 medios) tiene sus decisiones (Roi §12.21–§12.22, Iria) y espera a Antía.
- **Sigue:** encender la ayuda, simiente prestada y E-M20 (Antía); los arreglos de la QA de M2b (otra Antía). Después, la E2d, M3, el trueque (E3) y la roga (RGa, RGb).

## 2026-12-19 (noche) · Del PC del hermano al portátil; Unreal, aparcado; la 4b en el texto y el encargo de la E2

- **Director:**
  - deja el PC de su hermano (limpio: Unreal, Visual Studio, Python, Git, Claude y la carpeta, fuera; se quedan Epic y sus juegos) y sigue en **su portátil** (i7, gráfica floja);
  - quiere autonomía total. La sesión de la nube no llega al portátil (quedó atada al PC del hermano), así que abrió una sesión local en el portátil en modo **Auto** (el «Bypass» no sale en su plan), con el arranque del punto 000 de ESTADO;
  - pide archivar las sesiones que sobran: 4 archivadas desde aquí; 2 («Instalar Lethes en el portátil…» y «sesión del PC (reintentos)») solo puede archivarlas él;
  - **«seguid trabajando en el proyecto, luego vemos lo del Unreal»**: no se le pide nada más de instalación ni de Unreal hasta que lo saque él.
- **Técnico:** `PowerShell` en los permisos del repositorio (`.claude/settings.json`), con las mismas prohibiciones de forzar subidas.
- **Iria:** cotejó Tereso et al. 2016 (leído entero por la sesión del PC) y corrigió la biblia del Bronce (deforestación desde 2000–1500 cal BC; mijo en Galicia solo al final del Bronce; ni espelta ni avena cultivada en el Bronce); en main (2d3de96).
- **Roi:** cultivos tras Tereso (P1057–P1059) y el **encargo de la E2** de la economía (`economia.md` §16, P1060–P1079: ocho clases de comida, previsión de la cosecha en horquilla, ayuda y deuda entre casas, órdenes 900–906, sucesos 90–95, E-M4a y E-M15–E-M21), sin preguntas de rumbo. Respondió las cinco dudas de Antía de la 4b (§19.3, P1080–P1084).
- **Antía:** la 4b en el texto terminada (df8cc9b): W12, W15 y W16 cumplen; CF24-4 y CF12 a 50 años no (vienen de P1041; se enseñan con aviso, P1083); ctest debug 16/16, lentas 3/3, sanitize de lo tocado sin fallos.
- **Sigue:** Iria revisa las frases de la 4b (§19.4) y la E2 (§16.12); Antía aplica §19.3 y §19.4; ctest y a main. Después, las visitas de Una vida (P971–P978) y la E2.

## 2026-12-19 (tarde-noche) · Sesión con el PC conectado: licencias, especies de Fab y primeras fuentes

- **Qué pasó:** el director abrió el encargo del PC (`tareas-pc.md` §0) en una sesión de la nube; la nube se conectó a la carpeta Lethes del PC. Leer y escribir archivos allí no pide permiso, pero cada orden sí («Permitir una vez», §3.8), y el director no quiere aprobar nada: se juntó todo en un solo script y se le dejó propuesta una sesión local de Claude Code en el PC para lo que queda.
- **§7.1 Licencias** (`licencias.md`): EULA de Unreal, actualización 23 (10-12-2026): regalías del 5 % por encima de 1 M$, asientos por encima de 10 M$; MetaHuman incluido en Unreal desde la 5.6; Fab EULA (1-10-2024): nada suelto en el GitHub público; Megascans a 0 $ el 19-12.
- **§7.3 Especies** (`informes/fab-especies-2026-12-19.md`): 7 de 12 gratis en Quixel; **no hay tojo** en Fab; xesta, *Erica* y silva, de pago.
- **§7.7 Copernicus:** licencia leída; el pie del mapa del Noroeste debe usar la frase de «datos modificados».
- **§4 Fuentes** (`informes/pc-fuentes-2026-12-19.md`): comprobados Orosio V 5, 12 y VI 21, Mela III 11, Carrera y Fábregas 2008 (marcada `verificada`), McConnell 2020, IDSA 2008, Mytum y Meek 2020, AEMET Santiago, Vega 2024 y *Remote Sensing* 2022 y el tablero de Viladonga. Correcciones para Iria: el frío del Okmok (hasta 7 °C, no 1–4), la vida de las casas experimentales (35 y 30 años en Castell Henllys) y tres matices del Neolítico.
- **Sigue:** Iria integra las correcciones; Xoán cambia la frase de Copernicus del mapa y decide qué hacer con el tojo; la sesión local del PC reintenta las fuentes que no abrieron.

## 2026-12-19 (tarde) · La demo bonita en Unreal, decidida; secuelas de las heridas

- **Director:**
  - prefiere esperar a jugar en Unreal y quiere «una demo bonita»;
  - decide que la demo y el proyecto completo avancen a la vez ([0077](decisiones/0077-demo-de-unreal-y-proyecto-completo-en-paralelo.md));
  - responde la ronda de la demo, «6a, 40a, 41b, 42a» ([0078](decisiones/0078-ronda-demo-unreal-ritmo-alcance-presupuesto-y-pc.md)): el tiempo corre; primer año en El común con Una vida ligera; hasta 300 € de arte; PC de noche y fines de semana.
  - Se intentó quitar los avisos del PC: el archivo de permisos, «Aceptar ediciones» y `claude apply-project-settings`. Siguen saliendo, y se queda así (`tareas-pc.md` §3.8).
- **Roi:** plan de la demo (`diseno/demo-unreal.md`, P1028–P1040).
- **Antía:** estima 25 semanas de Unreal (§13).
- **Xoán:** la comarca hasta el horizonte (60 km, 178 000 triángulos) y el relieve del año 1, sin defensas de hoy ni pistas, sin zanja tras la revisión de Iria.
- **Iria:** apta con cambios. Encuentra en Ayán 2002 (p. 75) que el corte sur del parapeto es de la pista moderna.
- **Uxía:** el sonido de la demo por hitos (§4.7), sin compras.
- **En main:** los arreglos de la QA 2 de las charlas (2cf09b6) y la 4b de los conflictos, primera entrega: secuelas, orden 801 y pedir ir (487caaa; W12 no cumple, Roi decide el umbral). ctest dio 14/14 las dos veces.
- **PC:** el núcleo se recompiló para Unreal (0,9 min) y el relieve del año 1 se importó bien. La comarca falló: el importador la partió en dos mallas y los rayos chocan con una malla más baja. Antía lo arregla en `claude/unreal-comarca-arreglo`.
- **Sigue:**
  - Roi: el umbral de W12 y el calendario U1–U5.
  - Antía: la comarca y, después, la 4b en el texto.
  - Una nueva sesión en el PC con una sola orden.

## 2026-12-19 (mañana) · La despensa a la vista y el monte revisado

- **Director:** duerme; el PC del hermano sigue apagado.
- **Uxía:** QA 1 del monte (`docs/informes/qa-monte-1.md`): 23 puntos (1 crítico: se podía requemar el mismo trozo).
- **Roi:** respuesta a la QA (P1000–P1013, §10.17), a E1 (P1014–P1023, `economia.md` §15.15) y a los arreglos (P1024–P1026, §10.18). Ninguna pregunta de rumbo.
- **Iria:** frases de la QA, de E1 (§15.14), de E1c (§15.16) y de los arreglos (§10.19). Sin vetos. «Echado a perder» en lugar de «perdido en el almacén» (el almacén común no está documentado). Los vecinos se nombran con su castro del mapa la primera vez.
- **Antía:**
  - **E1, la despensa a la vista** (ADR 0076): colores por casa, avisos, `despensa`, `despensa <casa>`, `despensa castro`. Ninguna huella cambia; 48–51 ns por persona-día. E-M3 y E-M13 no cumplían por diseño; Roi los rehízo.
  - **Arreglos de la QA 1 del monte:** lo negro no se quema, una quema pendiente por sitio, trozos por nombre, el fuego corta el tiempo, la cuadrilla pisa la senda, el monte se cierra escalonado. MV20 cumple; CM1 (0,35 cortes al año) queda para el remate. El hambre de la semilla 7 no es del monte.
- **Breogán:** E1 (203a17f) y los arreglos del monte (ca61351) en main, con ctest 13/13 y 14/14; `validar_datos` (27) y `validar_unreal` correctos.
- **Mediodía:**
  - E1c y el remate del monte ya están en main (2009b8f y 9a90702), con las decisiones de Roi (P1027) y las frases de Iria. ctest dio 14/14 las dos veces.
  - El agente de la QA 2 de M2 seguía parado: el director no podía aprobar el permiso que pedía. Lo paré, guardé su trabajo en `claude/m2-qa2-fallos` (4379d10) y lo relancé.
- **Unreal en el PC (con el director):** el nivel `Primera` con el relieve real da `PRIMERA: OK`. La croa sale a 92 cm del MDT05. El fotograma medio es de 4,40 ms (≈ 227 FPS), con 33 ms de objetivo. El director lo vio en su PC. `primera.ps1` compila ya el material. En main desde ad810ba.
- **Sigue:**
  - Xoán prepara el relieve lejano (`claude/relieve-lejano`), porque ahora el horizonte se ve azul.
  - Antía termina la QA 2 de M2.
  - Después vienen P971–P980, la 4b, M2b y la roga.

## 2026-12-19 (madrugada) · El monte entero: vuelve, se quema y el fuego se escapa

- **Director:** duerme; dejó permiso para seguir toda la noche. El PC del hermano está apagado.
- **Antía:**
  - **M1b, la quema** (ADR 0075): quemas de la costumbre, órdenes 720–722, propuesta 114, viento del día, suelo que se pierde.
  - **M1c, el fuego que se escapa:**
    - Lindes y escape con viento, sequía y cuadrilla. Puede alcanzar monte, bosque, siembra, cubiertas o el monte del vecino.
    - Suceso 81, conflicto de la causa 7, y −5 de prestigio si la quema era mandada.
    - Cifras: MV10 1,2 %, MV10b 8,4 %, MV11 31 % (con viento), MV15 0,009 conflictos al año, MV16 +1,9 µs.
    - Todo cumple: ctest 12/12 y `-L lento` 3/3.
- **Roi:** M1b (P988–P993) y M1c (P994–P999, `monte.md` §10.16). M1c se integra tal cual, salvo la cuadrilla de la quema del campo de una casa: ahora casi nunca se junta. La regla nueva es casa, parientes y brazos libres (P998); MV12 se mide en la tanda «cada año» y entra el criterio nuevo MV19.
- **Iria:** M1b apta y M1c apta con un cambio, «se salió de vuestro monte».
- **Breogán:** M1b (922d5e4) y M1c (8564ecd) en main; `validar_datos` (26 archivos) y `validar_unreal` correctos.
- **Sigue:**
  - Antía, P998 (`claude/monte-m1c-cuadrilla`).
  - Arreglos de la QA 2 de M2 (`claude/m2-qa2-fallos`), parados hasta que el director acepte un permiso.
  - Por la mañana, el nivel `Primera` en el PC (`claude/unreal-primera`).

## 2026-12-18 (tarde y noche) · Unreal funciona en el PC del hermano; mapa, portada y ronda 5/7/8

- **Director:**
  - responde la ronda 5/7/8 → [0073](decisiones/0073-ronda-5-7-8-arco-roma-y-fechas-de-inicio.md): 1a, 2c (independencia frente a Roma como un final más, **licencia creativa** con su página del códice, confirmada), 3a, 4b, 5a;
  - notas del mapa y los menús → [0072](decisiones/0072-notas-del-mapa-y-menus-con-su-estilo.md): nombres bajo cada castro, botón «Capas», fuera la cabecera; menús con el estilo del mapa y motivos castreños (licencia de la piedra y el oro aprobada); portada a sangre sin cinta;
  - compra un SSD NVMe para el PC del hermano; da permiso para quitar la tarea programada (bloqueaba conectar el PC; copia en `docs/estudio/tarea-programada.md`) y para todo lo del proyecto hasta la mañana del 19.
- **Unreal en el PC del hermano** (Breogán, conectado por Remote Control): Git, Python, Visual Studio 2026 con MSVC 14.50; núcleo compilado (2,7 min) y probado (ctest 10/10; 1 569 ns por persona-día); Unreal 5.9 instalado por el director; `LethesEditor` compilado a la primera; **primera escena en marcha** («se ven cilindros»; fundación en 344 ms dentro de Unreal; 5,1 ms por fotograma, ≈ 196 FPS sin arte).
- **Núcleo en main:** la marcha de una casa con aviso (P942–P946, P963–P964), el ritmo de Una vida (§12.9–§12.11, P947–P968) con la QA 1 de M2 arreglada (partidas que no cargaban), la CI de Windows reparada (`class AgendaData`).
- **Arte:** maqueta v11–v13 (mapa, capas, portada); relieve real de Castrolandín para Unreal (MDT05, 1009², 2 m).
- **Historia:** códice «Roma y el final libre» (Iria levanta su veto), «Los adornos de la interfaz» y revisiones de frases.
- **Sigue:** nivel `Primera` con el relieve (Antía, `claude/unreal-primera`); T-P970, CT24 y `charla.json` (Antía); QA 2 de M2 (Uxía); rehacer la tarea programada al soltar el PC.

## 2026-12-17 (noche) · Economía a la vista, oro y trueque, y vecinos que roban ganado

- **Director:**
  - pide un apartado económico del prestigio («Economía completa») y una economía visible: cantidades por casa, producción diaria, reservas, comercio, umbrales y márgenes; trueque por oferta y demanda en el que se negocia; oro y orfebrería como oficio, con investigación;
  - responde 33–36 → 0064: sin medida única del trueque, comercio con otro castro por la asamblea (34a, 35a, 36a);
  - «seguid trabajando ignorad el limite» → 0065: se sigue con el aviso, nunca con créditos extra de pago.
- **Roi:** diseño de la economía a la vista (`diseno/economia.md`, P672–P680, etapas E1–E5), matices de 0058 en los diseños (P666–P671), cifras de C1 (P665) y pregunta 37; después, tope de W1 a 0,30 antes de estación y hambre, CF20 ≤ 15 ns, parentesco de pares y W17 (P681–P684).
- **Iria:**
  - oro y orfebrería, intercambio y trueque en la biblia, y códice «El oro castreño»: antes de Roma, bateo de río; ningún río con oro comprobado cerca de Castrolandín; sin moneda, ferias ni equivalencias documentadas → preguntas 38 y 39;
  - economía de Roi apta con cambios hechos; `vecinos.json` apto;
  - maqueta v7 apta con cambios (hoz «el hierro viene de fuera», «escanda», Toutonus sin kilos, ganado en la proporción de los datos).
- **Xoán:** maqueta v7, seis pantallas de la economía (capturas 69–75), y el ganado en la proporción del núcleo (14 · 34 · 21 · 11).
- **Antía:** C1 etapa 2 (ADR 0063 §10): `NeighbourSystem`, robo nocturno por cabezas, «Atentos» de prueba, robos entre vecinos como noticia, secuelas en los datos; 8–9 ns por persona-día; W1 de los cuatro cercanos 0,50 (lo arregla P681). Hallazgo: **el ganado de la comida se acaba solo** (48 → 7 ovejas y cabras en 20 años; choca con H1.5).
- **Breogán:** en main la economía de Roi e Iria, el oro, la maqueta v7 (actualizada), C1 etapas 1 y 2 y P681–P684; ctest debug 10/10; CI gcc, Windows y datos en verde.
- **Más tarde (22:00–23:15):**
  - Director: «37 cifras redondas en kilos o gramos, 38 b) igual un poquit mas que la reconstruccion de iria. 39 b)» → 0066. Iria fija el bateo en 0,3 g por jornada (0,2–0,5), aún [RECONSTRUCCIÓN]; la escanda del juego es la espelta, con la escaña de Alto do Castro explicada.
  - Uxía: QA 1 del mando (11 puntos; prestigio y rango no se entienden, el tirano no paga, arriba aburre) → Roi P685–P691 (R17, R18).
  - Antía: el ganado se perdía por un fallo de 0031 (quedaba 1 − s² cada año) → ADR 0067, reposición estacionaria, 90 % a 20 años y 72 % a 50; huella de oro 0x241475C8A87710B4; P681–P682 (los cuatro cercanos 0,378). Roi: herencia, dote y rehacer el rebaño (P692–P694); Iria apta (sin datos del Hierro: reconstrucción).
  - Xoán: aro del rango y cierre de estación en la maqueta (76–77), con Iria. Iria: banco de frases de M2 (330 frases, 62 condiciones); Roi P695–P701.
- **Más tarde (23:15–0:10):**
  - Antía: arreglos de la QA 1 del mando en main (P685–P691): el tirano de tres años ya no ve ningún «hoy no es posible» (antes 262), R17 cumple (17b justo, 17d en el límite), R11 100 de 100. Iria cambia «votaron en contra» por «las casas que se opusieron».
  - ctest 10/10; la CI de Linux, Windows y datos en verde.
- **Madrugada del 18 (0:10–3:15):**
  - **Uxía, QA 2 del mando:** 10 de 11 arreglados y 6 fallos nuevos de texto. Antía los arregla y Breogán decide P702–P703. Iria: apto («llevas una»).
  - **CI de Windows:** la rompía un aviso C4018 de MSVC en una prueba; arreglado en d538f83.
  - **Ganado:**
    - Antía programa P692–P694. El rebaño crecía sin freno (134 % por boca), así que Roi pone el techo del castro (P704–P705), mide especie a especie (P706), deja la dote (P707) y limita el rehacerse al nivel (P708).
    - Iria corrige la concordancia («su ganado (…) pasa a»).
    - Cumplen G1–G6, G8 y G9. Hallazgo: con vecinos, las vacas acaban al 30 % por boca.
  - **Roi prepara la etapa 3 de C1** (P709–P721) y la mide con un parche de prueba: las vacas pasan al 68 %.
  - **Iria:** la cabeza menor «por la ofensa» queda como reconstrucción por analogía con Tácito (*Germ.* 12), siempre una sola cabeza y nunca un múltiplo de lo robado. También reescribe las frases.
  - Todo en main (27a8ab8, ctest 10/10).
- **Mañana temprano del 18 (3:15–6:10):**
  - **Antía, etapa 3a de C1, en main:** las vacas con vecinos pasan del 30 % al 59 % por boca. Roi ajusta la venganza (P750: 2 cabezas menores, nunca una vaca), CF23, la mediación y G9 (P750–P753). Iria corrige tres concordancias.
  - **Uxía, QA 1 del ganado:** «el ganado habla sin enseñar nada». Roi decide P740–P747 y Antía lo programa (orden `ganado`, parte que cuadra con la norma 109, herencia con número).
  - **Iria:** el ganado es de la casa (P747); nueve correcciones de texto, «cerdas jóvenes» en lugar de «lechonas».
  - **Roi:** «al límite» para G10 (P754) y menor = menos de 18 años (P756).
  - **Roi prepara la 3b** (P722–P733), revisada por Iria.
- **Mañana del 18 (6:10–8:40):**
  - **Arreglos del ganado (QA 1) cerrados en main:** P757, «al límite» con un margen de 1 punto (G10 97,5 %); P758, objetivo de herencias de CF2 entre el 2 y el 8 %; P759, umbral de G7-3 provisional hasta la etapa 4.
  - **Antía, la 3b juntada con main** (las seis causas de dentro, encendidas en el texto normal): debug y sanitize completos 10/10 y criterios de conflictos en verde. La CI de Windows falló por una comparación con signo (C4018) en una prueba; Breogán lo arregla y vuelve a verde.
  - **Disco lleno** por las carpetas `build/` de los worktrees: Breogán las borra (de 11 MB a 40 GB libres).
  - **Antía, bisección de G7-3 con vecinos** (vacas por debajo del 25 % en 6 de cada 100): no es un error. Unos 3 puntos vienen de la 3b y unos 2 de P747, porque la dote se calcula sobre la parte del progenitor más la de sus hijos. Cada semilla se mueve ±11 puntos, así que el criterio está en el borde del ruido. Pasa a Roi.
- **Mañana del 18 (8:40–10:40):**
  - **Director:** «seguid hasta el 99–100 %» (0065, confirmado) y «organizaos para llegar a las 12 sin créditos»; cuatro departamentos a la vez hasta las 12 (excepción a «2 a la vez», por su orden de aprovechar el uso). Nueva directriz: tumbas, megalitos y monolitos, «lo más lógico y realista» → 0068.
  - **Ganado:** P760 (la dote sin las partes de los menores; apenas actúa) y P761 (G7-3 con 300 partidas: vacas 61,9 · 15,2 · 13 de 300, cumple); ctest debug 10/10; en main.
  - **Etapa 4 de C1:** encargo de Roi, revisión de Iria sin veto y respuesta de Roi (P762–P784); Antía la programa.
  - **QA 1 de los conflictos de dentro** (Uxía): 2 fallos altos (nada en Una vida; una casa se va a los 66 días) y 6 medios; Roi decide (P800–P809) e Iria escribe los textos.
  - **M2** (umbrales, encargo, 115 frases y revisión cruzada) y **M1** (encargo, revisión y respuesta) listos para programar; duelo de 3 días (P854–P856).
  - **0068:** Iria encuentra 25–30 mámoas a 3–5 km, petroglifos a 1 y 2 km y un menhir a 8 km; reutilización en el Hierro [DEBATIDO]; Roi diseña siete señales en el mapa y el «no» de «Eso es de los antiguos»; Iria apta con cambios.
  - **Sonido** de la etapa 4 y del monte, con dos muestras enviadas al director; **maqueta v8 y v9**, artefacto actualizado.
- **Mediodía y primera tarde del 18 (10:40–14:30):**
  - **Director:** pregunta si se puede tirar de Fable sin créditos normales → 0069 (sí, solo si no cuesta dinero; la tarea programada lo aplica). Pide las preguntas que tengamos → ronda 5/7/8 enviada, abierta. Anuncia que hoy empieza Unreal y pide una guía muy detallada; un pendrive no sirve en lugar del SSD.
  - **Etapa 4a de C1 en main** (el robo se persigue): CF27 0,85 heridos por choque, W10 80,4 %, W4 0 de 200 partidas con 5 o más muertes, G7 de las cuatro especies; ctest debug 10/10 dos veces.
  - **M2, charlas con tema de Una vida, en main** (ADR 0070, renumerada desde la 0069 de Antía): la primera mezcla empeoraba R2 y CH5 y no entró; la segunda cumple `--comprobar` y `--charla` (R2 1,65, CH5 0,73, CH1 89,3 %, QC7 73 de 73). La vida cuesta unos 205 ns por persona-día, anotado como excepción en 0041.
  - **CI solo en main** (ADR 0071): la cola tenía 20 trabajos corriendo y 34 esperando; se cancelan 48.
  - **Arreglos de la QA 1 de la 3b en main**; la escalera de «se va» como hecho (P934–P939) programada por Antía, pero QC2 sigue corto (0,10–0,20 casas por siglo; pide 0,3–2): vuelve a Roi.
  - **Monumentos:** Iria revisa el mapa (§14) y P941; Xoán mueve el collado al ENE (P940) y pone la nota de Novedades; maqueta v10 actualizada.
  - **Xoán:** `docs/guia-unreal-paso-a-paso.md` (458 líneas) y 12 términos nuevos en el glosario; enviada al director.
  - **Breogán:** archiva el tablón (253 mensajes a `docs/tablon/archivo-2026-12.md`).
- **Sigue:** QC2 (Roi, luego Antía) y la 4b; QA de M2 (Uxía) y M2b; monte M1; monumentos; E1. Abiertas al director: la ronda 5/7/8 y el arranque de Unreal en su PC.

## 2026-12-17 (tarde) · Mando de El común, maqueta de conflictos y veto al torques

- **Director:** «prestigio y conflictos primero» (0060, orden de programación); pregunta si le necesitamos: nada bloquea, se le deja la opción de decidir ya qué va tras los conflictos (temas de las charlas ★ o monte y quema).
- **Xoán:** maqueta v6 de 0060 (capturas 59–68): rango en la cabecera, pleito con «Zanjar · 15» y sin prestigio, el «no» de un encargo con Mandar, vecinos en el mapa (Sebil en ruina) y robo de ganado en cuatro momentos; contraste sin elementos nuevos bajo el mínimo.
- **Iria:**
  - maqueta v6 apta con cuatro textos corregidos («hace siete días», «Hubo bodas»…) y **veto al torques** como icono del prestigio (orfebrería de los ss. II–I a. C.) → Xoán lo cambia por una **fíbula de bronce**;
  - textos del mando aptos con cambios: «Tu palabra pesa más: podrás zanjar… salvo que una no se fíe de ti»; sin «semana» en la ayuda; «Encaje histórico» con certezas en la ADR 0062.
- **Antía:** mando de El común (27a, ADR 0062): prestigio 0–100 con cierre por estación, cuatro rangos por la confianza media, Mandar (750) e Imponer (751), voz rival; 10,4 ns por persona y día; ninguna huella de oro cambia (apagado salvo en el texto). R9a 5,3, R9c 0, R11 72 %, sin castros extinguidos; R9b (2,9) y R9d (1 de 20) fallaban.
- **Roi:** P656, «Te siguen» a 65 y «Mandas» a 85 → R9d 16 de 20 (año medio 3,6), la asamblea no cambia; P657, casa cargada = ≥ 2 encargos y por encima de la media (R9b 1,2 con parche); P658, prueba y criterio R9e para «Mandas» e Imponer.
- **Breogán:** maqueta v6 y mando (con Iria y Roi) en main; ctest debug 10/10; maqueta de menús actualizada.
- **Más tarde (15:00–16:10):**
  - Antía: P657 (R9b 1,1, cumple) y P658 (prueba de Imponer y R9e); R9e no cumple porque con «Mandas» las casas lo aprueban todo; borrador 0063 de C1 + G1 en siete etapas.
  - Roi: Imponer vive en la propuesta 113, donde las partes del pleito votan por su interés (P659, respeta 27a); revisión del plan (P660–P664). Pregunta al director preparada solo si R9e sigue en 0 en la etapa 5.
  - Iria: códice «¿Quién mandaba en un castro?» y rumbos de los vecinos (Sebil SSE, Castroloureiro NNE, Meira SSO); maqueta actualizada.
  - Antía: C1 etapa 1 (datos y cargadores de vecinos, conflictos y guerra) en `claude/conflictos` (b087fe0), sin integrar.
  - **Parada por uso** a las 16:10 (aviso del límite semanal; se renueva el 18-12 a las 12:00).
- **Sigue:** Iria revisa los datos de los vecinos y Roi las cifras provisionales de Antía; integrar `claude/conflictos`; Antía, etapa 2 (vecinos y robo).

## 2026-12-17 (mediodía) · Ronda 0060, vecinos, leña que se gasta, cabecera de granito y QA 3

- **Director:**
  - ronda 25, 29–32, «1a, 2c, 3a, 4a, 5a», todas ★ → [0060](decisiones/0060-ronda-25-29-32-incursiones-conflictos-vecinos-y-fuego.md);
  - pide que la cabecera de piedra de El común se lea bien y tenga personalidad (petroglifo o fósil); tras explicarle que el granito no tiene fósiles: «pon el fósil solo en la de pizarra» → [0061](decisiones/0061-piedra-de-la-interfaz-fosil-solo-en-pizarra.md).
- **Iria:**
  - vecinos de Castrolandín: Castrovite está a 21 km (lejano); vecinos cercanos Meira, Xinzo, Montesandeu y Castroloureiro; Sebil, ruina;
  - cinco entradas del códice;
  - revisiones aptas de los diseños, la cabecera y los textos de la QA 3.
- **Roi:**
  - 0060 en conflictos, guerra, monte y modos (P596–P608);
  - cortafuegos solo del lado de riesgo;
  - umbrales Z10d ≤ 2 (P609), C3c partido en C3c y C3d (P610), y CH5 y CH8 sin temas (P611).
- **Antía:**
  - 28b en main (ADR 0059): con zonas, 0 noches de fuego pobre y 5 h al año a por leña (sin zonas, 9,3 y 154);
  - segunda línea en paralelo: QA 3 de Una vida y P585–P591 en main.
- **Xoán:** cabecera de granito con petroglifo, cazoletas, veta y líquenes; contraste medido en toda la maqueta (335 → 28 elementos bajo el mínimo); maqueta actualizada.
- **Breogán:**
  - la CI falló por tiempo en `rendimiento_sistemas_6000` (20,12 y 20,15 s); medido antes y después de la 28b (14,6 s los dos): sin regresión, tope a 25 s (revisión de 0056);
  - umbrales de P611 en `galsim_life_criteria` (cumple todo).
- **Sigue:**
  - Uxía, QA 4 de Una vida;
  - Antía, según responda el director: prestigio y rangos (27a) y conflictos con robos, o el monte y la quema;
  - aparte, la deriva de C3c.

## 2026-12-17 (mañana) · Ronda 23–28 respondida, conflictos y monte, mapa de la persona

- **Director:** pidió conflictos realistas entre pueblos, castros y gente de a pie, en los que pueda intervenir y cambiar el desenlace, con el robo de ganado entre castreños raro, y que el monte vuelva si no se desbroza ni se recoge → 0057. Respondió la ronda «1a, 2c, 3a, 4a, 5b» (23a sin «Tiempos revueltos», 24c, 26a, 27a, 28b) con matices por llegar → 0058.
- **Roi:** P546 (peticiones de ayuda en Una vida) y P547 («¿Cómo estás?»), con métricas AY y CE; después `diseno/conflictos.md`, `diseno/monte.md`, `guerra.md` con 0058, P560–P581 y preguntas 29–32.
- **Iria:** leña por casa acotada por analogía (se queda en 1 y 0,4 cargas), freza de la trucha con la ficha del MNCN-CSIC; investigación de conflictos (`cooperacion-y-conflicto.md` §9) y del monte (`paleoambiente.md` §2.5); revisiones: maqueta de la persona (apto) y conflictos y monte (apto con cambios hechos: tojo y retama, granero, Tácito *Germ.* 22).
- **Xoán:** terrazas de Alto do Castro, mapa de la persona a su escala (34) y cabaña con gente (25–27); integrado y maqueta actualizada en el artefacto. Siguen cinco retoques de dibujo.
- **Antía:** QA 2 de Una vida con P546–P547, pruebas de P522 y Novedades y la prueba lenta de Windows y Linux (ADR 0056), en `claude/vida-qa2`.
- **Breogán:** fila de P546 despegada de la de P522 (el archivo no acababa en salto de línea); registro de decisiones con 0053, 0055, 0057 y 0058; notas de leña y trucha en `zonas.json`.
- **Sigue:** ronda 25, 29–32 en cuanto estén las posturas de Antía y Xoán; matices del director en 0058; Antía, gasto de leña, piedra y bellota (28b) y prestigio con rangos (27a); Roi e Iria, C1 de los conflictos con G1.

## 2026-12-17 (madrugada) · Noche «a tope»: M1, QA de Uxía, zonas y ronda de guerra

- **M1 en main** (Antía, ADR 0053): modo de la partida en el núcleo (`LifeSystem`: quién se te acerca, cortes del tiempo, rutinas) y «Una vida» en el texto (`--modo vida`); en El común, `seguir hasta aviso`. Los cinco puntos de la QA de Uxía, con el antes y el después en el informe de Antía. Pruebas: ctest debug 6/6 y sanitize 6/6, CI verde en sus cuatro trabajos; tras unirlo a main, debug 6/6 otra vez y validadores bien. Las provisionales de Antía se renumeran P473–P477 al integrar (P443–P472 son de Roi). Iria: apta con dos retoques de texto («se juntan las casas», «el trabajo fino»), aplicados.
- **Ronda 23–27 (guerra y mando)** con las posturas de todo el estudio (Roi, Iria, Xoán y Antía); en la oficina.
- **Diseño revisado en main:** guerra y mando (ronda 23–27 con todo el estudio); revisión de Roi de M1 (P500–P506) con visto bueno de Iria; la 25 espera y entra la 28 (zonas) en la ronda de la mañana.
- **Zonas en main** (Antía, ADR 0055): Iria apta con cambios (topónimos de hoy fuera de la boca de nadie, «agra» y «xestas» fuera, pesca de río solo con trucha y anguila según 0009 §5, vistas por estación); Roi: el jugador no notaba las zonas, y P519 (recolección protegida de agosto a noviembre) arregla la comida del monte (+22 %); al medir R6 en la pesca salió un fallo (la pesca libre vaciaba el tramo) y quedó arreglado. Pruebas: debug y sanitize 8/8 y CI verde en la rama; tras unir con main, debug otra vez.
- **QA de Uxía** de Una vida en main: 13 puntos, pasados a Antía (`claude/ajustes-vida`).
- **Iria** revisa el arte nuevo de Xoán: el parapeto de Alto do Castro estaba en el lado contrario (error de la biblia, corregido); Xoán lo rehace con otros cuatro cambios.
- **Arte de Xoán en main** con los cinco obligatorios de Iria (parapeto al norte, textos de la 57, brasas tapadas, hoz en la pared, bellota guardada: ninguna) y los recomendados; artefacto de la maqueta actualizado.
- **Segunda mitad de la noche (17-12, 4:15–7:05):**
  - **QA de Uxía de las zonas** (16 puntos) arreglada por Antía en `claude/zonas-qa`, con la veda de Iria (la pesca no para en verano; la caza, de abril a agosto, por las crías y el campo) y P545 de Roi (la ayuda elige el sitio que más rinde a 30 min o menos). Al repartir bien los campos, el ahorro de camino baja de −68 % a −29 %; leña +53 %, comida del monte +19 %. Z1–Z11 cumplen. En main.
  - **La leña ya se descontaba** de la leñera en las partidas con zonas (≈1 900 cargas al año), aunque quedarse sin ella no tiene efecto: corregidas la pregunta 28, la demo y el ADR 0055.
  - **Ajustes de Una vida y votaciones** (Antía, `claude/ajustes-vida`) con P539 de Roi (asamblea con inercia 0 y banda 0,15: sale 60 %, no sale 6 %): en main. Arreglos míos de texto: insistir (también las indecisas), «tarea del abrigo», punto doble.
  - **Charlas de Una vida** (Roi, `diseno/conversacion.md`, P530–P538; Iria apta con cambios) y **mapa de El Noroeste** (Xoán, captura 58; Iria apta con cambios: Cileni con mancha, ríos de Mela, Antela, mar azul): en main; maqueta actualizada.
  - **Límite de uso de 5 h** agotado hacia las 4:50; los agentes se pararon y se retomaron a las 6:05 (≈1 h perdida).
  - Numeración: P539 y P545 de Roi; P542–P544 de Antía (renumeradas al integrar).
- **Sigue:** informe al director a las 9:30; P522 y Novedades (Antía); próxima QA de Una vida (Uxía); M2 de las charlas cuando esté P457.

## 2026-12-16 (mañana) · Informe de las 8, comida mínima en main, respuestas del director (0032, 0034)

- **Informe de las 8** dado a las 7:17 (hora de Madrid).
- **Comida mínima (ADR 0031) en main** tras la QA propia en una copia limpia: reserva por casa, cosecha según el tiempo del año, ración, hambre con reparto por edad (Iria) y 8 normas de la asamblea con efecto. Criterios de Roi C1–C9: cumplen todos menos C8 (variedad de la asamblea, 15 de 28 fijas). Roi propone un ajuste que la deja en 6; lo aplica Antía en `claude/comida-cierre`.
- **Año 1 (Xoán):**
  - banco de tierra irregular con zanja, tocones y distancia al cauce;
  - Iria pidió quitar los tocones de la tierra cavada y bajar el banco a 1 m para cuadrar con la tierra de la zanja;
  - en main.
- **Respuestas del director: 1c → público, 2b, 3b, 4a con matices y 5a** (0032).
  - **CI:** primero eligió subir el límite de gasto; luego pidió hacer público el repositorio. Se añadió `LICENSE.md` y se comprobó que no hay datos personales en el historial, pero el proxy no deja cambiar la visibilidad: lo hace él.
  - **Música:** la gaita y los demás instrumentos gallegos dentro del mundo, como licencia creativa. Uxía reglas y paleta; Iria códice y fechas cotejadas con Carpintero Arias.
  - **Fiesta de los primeros pastos** (20-3).
  - **Obra:** el jugador diseña y trabaja en la obra. Construcción completa: 14 tareas, no solo poner piedras.
  - **Webs abiertas:** cinco, y después consellodacultura.gal.
  - **Formato:** preguntas «más completas» (`estudio.md`).
- **Mapa de habilidades (Roi):** propuesta, revisión de Iria y respuestas del director **4.1a, 4.2a, 4.3a y 15a** (0034).
- **Errores y correcciones:**
  - escribí «colmo» en 0032 (es paja de centeno, sin centeno antes de Roma); corregido;
  - Roi pasó de P149 y chocó con la numeración reservada a Antía; renumerada (Antía, P160–P169; música, P170–P174).
- **Siguiente:**
  - Antía: guardar y cargar, el cierre de la comida y las habilidades en el núcleo;
  - Roi y Uxía cierran la última revisión de Iria;
  - todo a main;
  - oficina al día.

### Añadido (16-12, primera tarde) · Campaña tutorial, maqueta de los menús y Roma, en main

- **El director (0039):** se podrán gobernar varios castros y formar una dinastía, con una diplomacia muy elaborada (fase 5, con la cautela de Iria: el mando hereditario se discute). Cada campaña se diseña por separado. Castrolandín será una **campaña tutorial** de unos 20 años, sin Roma. Pidió un boceto y dijo del menú de inicio: «muy chulo».
- **Roi** rehízo `campanas.md` como tutorial (4 capítulos; la versión de 7, archivada en `diseno/archivo/`) y ajustó las habilidades para Antía (P210–P223). **Boceto para el director:** [artefacto](https://claude.ai/artifact/AhgQvRS1NVpen47MxotT3x).
- **Xoán:** maqueta de los menús v2, que se puede pulsar ([artefacto](https://claude.ai/artifact/8z5pwnZ2qG75XBvJEzk768)), con la piedra del castro viejo más fiel y los textos de certeza corregidos.
- **Iria:**
  - base histórica de Roma (cultura material, si gana Roma) y el territorio de un castro;
  - revisión con veto de la campaña tutorial y de la maqueta v2: apta, sin veto; estampas 2–4 escritas, recinto corregido (el parapeto falta al oeste y el foso está al este);
  - la imagen del año 1 enseñaba el recinto ya hecho: su pie dice ahora «hacia el año 10–20».
- **Uxía:** sonidos de interfaz de materia sintetizados por ella (madera, paño, piedra, cuero, caja con tapa), el cuerno de la asamblea dentro del mundo (reconstrucción; la señal de dos llamadas largas y una corta la ha inventado el estudio) y la muestra `docs/audio/menus-recorrido-interfaz.ogg` (42 s); P250–P254. Iria, visto bueno sin veto. En main (a0da2ca).
- **Roi:** contrato técnico del sistema de campañas (`diseno/campanas-contrato.md`, P260–P274): campaña en `data/campanas/<id>.json`, condiciones cerradas en el núcleo, respuestas como órdenes 300–301, cuatro etapas para Antía. Riesgo: sin techo medible, el obligatorio del capítulo 1 puede cumplirse casi sin jugar (se mide con 200 semillas). Iria puso las fuentes del ejemplo y dio el visto bueno.
- **Antía, calibración de habilidades en main** (69df10b) tras la QA en una copia limpia (GCC debug 4/4, `validar_datos.py` correcto) y su CI 4/4: M2 19 de 20, M1 madera 6 años, doméstico 2 y 5 años, ración también en la asamblea de verano. Huella de oro nueva.
- **El director (0040):** al acabar una campaña se sigue en mundo libre, con sucesos que llegan siempre a su año (Roma); el tutorial se elige; la campaña se aparca; prioridades: gráficos, decoración, ambientación, mecánicas y fluidez; todo el sonido, grabado, y lo que se oye según la cámara; el menú dentro del juego no le convence (lo mirará en casa). Pregunta 14: Unreal en su PC.
- **Xoán:** vista del año 1 sin recinto y vista del año 10–20; Iria vetó solo los rótulos, que ya dicen lo que se ve. En main y en la maqueta v2.2.
- **Uxía:** interfaz y cuerno con grabaciones CC0 de Freesound (la síntesis, archivada en `docs/audio/archivo-sintesis/`), `sonido.md` §14 (cuatro franjas de cámara: comarca, castro, calle y primera persona) y la muestra `docs/audio/castrolandin-camara-niveles.ogg` (56 s); P290–P296. Iria: sin veto; el cuerno de 70 cm vale de marcador, el final será uno de 30–45 cm grabado al aire libre.
- **Antía, fluidez en main** (ADR 0041) tras la QA en una copia limpia (GCC debug 4/4, `validar_datos.py` correcto) y su CI 4/4: paso propio de rendimiento en la CI, `galsim_bench --perfil`, presupuesto ≤ 2,5 µs por persona-día y tres costes al cuadrado fuera (6 000 personas: de 51,6 s a 4,4 s por año, mismas huellas). Un año del juego de texto: 22 ms.
- **El director (0040 §7 y 0042):** el PC de trabajo es el de su hermano; pide iconos, interfaz cálida «rollo celta», mapa de la persona, inventario con espacio real, interacción física con todo y vista por capas. Pregunta 15: estilo de los marcos (los entrelazados son arte insular de los ss. VII–IX d. C.). Iria: base de decoración y objetos personales; Roi: `menus.md` §20 y `objetos-e-inventario.md` (P330–P352); Xoán, maqueta v3 en curso.
- **Maqueta v3 (Xoán, 0042):** interfaz cálida castreña, 52 iconos, tutorial S20, vista por capas con corte de la cabaña, diálogo, «Tú» en dos formas, mapa de la persona y lámina de la pregunta 15 (postura de Xoán: a). **Iria, apta con cambios:** cubierta de brezo en el año 1 (también en las vistas del año 1, que ella había aprobado con paja), Alluquius junto al fuego, la carga de brezo como haz atado (P360, provisional de Breogán) y las curvas del castro viejo; Xoán los aplicó y todo pasó a main. Antía empieza la construcción, etapa 1, en `claude/construccion-etapa1`.
- **El director (0044):** menú más visual con *Anno 1800* y *Total War* como referencia de acabado; marcos castreños (15a); que se reconozca dónde duerme la gente; Unreal el fin de semana en el PC del hermano (14b, guía en `tareas-pc.md` §2); en «Tú», la persona renderizada. Roi: `menus.md` §21 (P361–P366). Xoán: abrigos reconocibles y ambientación (en curso, sin revisar).
- **Construcción, etapa 1, en main** (Antía, ADR 0043): K1–K11 con código 0 tras P367–P369 de Roi y la revisión de Iria (apta con cambios: fuentes y certezas de herramientas y materiales, textos). QA de Breogán sobre la punta de la rama: GCC debug 4/4, `validar_datos.py` correcto y un año jugado con el guion, con «dónde duerme» en el parte. Prueba nueva del traspaso de una cabaña a la casa pariente.
- **Esqueleto de Unreal en main** (Antía, ADR 0045): el director dijo «como veáis» (0046 §1), así que Antía adelantó el proyecto `game/` con el complemento GalSim, las funciones nuevas de la interfaz C y `validar_unreal.py`. La CI con clang y ASan falló por un `memcmp` sobre una estructura con relleno; Antía la dejó sin relleno. QA de Breogán sobre la mezcla con main: debug 5/5, datos válidos y `validar_unreal.py` correcto. Se abre por primera vez el sábado en el PC del hermano.
- **Necesidades (0046):** contrato de Roi (P370–P392) con la revisión de Iria (apto con cambios: escardar la escanda y no el mijo en mayo; corrección preindustrial −0,2 °C; molino de vaivén; sayo; lecho de helecho o brezo el primer año), en main. Antía lo implementa en `claude/necesidades`. Pregunta 16 al director (catarro sencillo, ★ b; Roi b, Iria b con condiciones).
- **Maqueta v4, primera tanda (Xoán):** publicada en el artefacto con el aviso de Iria (apta con cambios: pelo rapado de Comea y Anderca, banda de Deocena, colores saturados; en corrección).
- **El director (0048):** responde a la 16 ampliándola: si llueve se mojan y quieren secarse; más de 3 horas mojados, riesgo de enfermar; enfermedad realista y jugable; el clima afecta a salud, rendimiento y humor con probabilidades del estudio; menús «más agradables», Xoán «más creativo». Roi escribe la parte C (Iria: apta con cambios; sayo con el que se duerme, invierno y no frío como causa, P403 por tramos). Xoán hace tres direcciones (a diegética, b cuaderno pintado, c cine limpio; Iria sin veto, «almas» → «personas»): pregunta 17, ★ d mezcla c + b (Xoán, Iria y Roi).
- **Necesidades A1 en main** (Antía, ADR 0047): N1–N12 pasan y la CI está verde. Iria: sin veto (completa la cita de AEMET). Roi: P408–P410 (N7 por franja; tras un día agotado, sin horas de más en la norma 104). QA de Breogán sobre la mezcla con main: debug 5/5, datos válidos, `validar_unreal.py` correcto y un año con el guion. Huella de oro de la fundación: `0xA92DBCF74804E1A1`.
- **Necesidades A2a y modo persona B1 en main** (Antía, ADR 0049 y 0050): llueve y se mojan, quieren secarse, el catarro se pega en casa y el mal de pecho sale de la mortalidad de fondo sin subir la infantil (0,319 frente a 0,320); en el texto, `llevar <persona>` para vivir el día franja a franja. QA de Breogán sobre la mezcla con main: debug 5/5, datos válidos, `validar_unreal.py` correcto, un año con el guion y una partida en modo persona sin fallos. Iria: sin veto (corrige una frase solo en femenino). Quedan abiertos S8, K4a, N8, V7 y K11: Antía los ajusta con P415–P419 de Roi. Huella de oro: `0x55A69332AFCCB040`.
- **El director (0051):** responde «1d» a la pregunta 17: menús en cine limpio para jugar y en cuaderno pintado para «Tú», el códice y la crónica. Xoán rehace la maqueta con esa dirección.
- **El director (0052):** pide dos modos de juego elegidos al empezar (gestión y persona), con *Manor Lords* y *Kingdom Come: Deliverance II* como referencias de mecánicas, ritmo con tiempo acelerado, menús sin teclas, mapa con niebla y zonas, Uxía también en calidad y más preguntas para asegurar que lo entendemos. Pregunta cuánto se tardará y qué hace falta. Roi prepara la propuesta y la ronda 18–22; Xoán, los menús y el mapa.
- **Antía, P415–P419 en main** (17-12): los criterios abiertos de las necesidades pasan (S8, K4a, N8, V7, K11) con la CI verde; QA de Breogán: debug 5/5, datos válidos y un año con el guion. Huella de oro de la fundación: `0xD7B73226686939C3`.
- **Dos modos (0052):** Roi propone «El común» y «Una vida» (`modos-de-juego.md`), Iria apta con cambios (territorio conocido, «el escudo», competiciones de Estrabón, juicio en la asamblea como reconstrucción); ronda 18–22 al director con la ★ de todo el estudio. **Xoán:** maqueta con la dirección 0051, menús sin teclas con «Controles», elegir modo y persona y la comarca con niebla (Iria: «monte» y no «coto», parapeto y foso del castro viejo, crédito del MDT25), en main. **Director:** pregunta si su PC sirve para Unreal y si con presupuesto se va más rápido (tareas-pc §2.6).
- **El director (0054):** responde a la ronda 18–22 (18 b; mando mixto; guerra organizada en El común y luchar como persona, lo militar desde cero; historias y misiones; conversación cotidiana), pide un mapa ilustrado con personalidad al estilo del de *Kingdom Come* con varias escalas y el menú de la persona con iconos (saquito, cinco caritas, árbol, diario).
- **Breogán:** correcciones de Iria en el boceto y en la maqueta (Castrovite sin rumbo, Boutius sin «croa»), capturas rehechas, los dos artefactos republicados y todo a main por avance rápido (b5167a8).
- **Siguiente:**
  - Roi, los 4 puntos de diseño de Iria (P240 en adelante);
  - Antía, la calibración de las habilidades (rama `claude/habilidades-calibracion`);
  - Xoán, render del año 1 sin recinto;
  - esperar la opinión del director sobre el boceto.

### Añadido (16-12, mediodía) · Guardar y cargar, y cierre de la comida, en main

- **Antía, dos ramas integradas en main** tras compilar y probar la mezcla en una copia limpia (GCC debug 4/4, `validar_datos.py` correcto):
  - **guardar y cargar** en el juego de texto (`guardar`, `cargar`, `--cargar`; ADR 0033, P160–P163): guardar a mitad de año y seguir da la misma huella que jugar de corrido;
  - **cierre de la comida** (ADR 0035, P164–P167): ajuste C8 de Roi (6, 8 y 7 de 28 opciones fijas en tres tandas de 200 semillas), reserva de año malo aparte, fiesta de los primeros pastos el 20-3 en la agenda y en la comida, matanza el 20-11.
- **Conflictos de la mezcla:** solo en `provisionales.md` (se quedan los dos bloques) y en una línea de `tecnico.md`.
- **Detectores:** la mezcla pasa también con ASan y UBSan (4/4).
- **Pendiente:** `World::load` debe rechazar días absurdos; Roi decide cómo medir la reserva de año malo (¿en la trilla del año 2?); el director hace público el repositorio para recuperar la CI.
- **Encargo nuevo del director (0036):** menús, campañas (la de Castrolandín primero), mapa grande, facciones, paisaje, Roma y zonas de control. Roi empieza por los menús y la campaña; Iria, por Roma y el territorio de un castro. El director eligió el orden **10a**: menús y campaña de Castrolandín ahora; lo demás se diseña ya y se construye en el orden aprobado (0036 §4).
- **Informe de mediodía:** `docs/informes/informe-2026-12-16.md`.
- **Repositorio público** (el director, hacia las 10:40 UTC) y **licencia reforzada** (`LICENSE.md` y aviso en el README). La CI vuelve; en Windows fallaba `texto_guardar` porque partía las rutas por «:» (letra de unidad), arreglado en `claude/ci-texto-guardar-windows`.
- **Menús y campaña de Castrolandín (Roi), revisados por Iria sin veto:** seis cambios aplicados («bajar al llano» solo como noticia, dificultad «Realista», certeza «Se sabe · Se discute · Reconstruido · Licencia creativa»…). Preguntas 11–13 al director, respondidas: 11 con una d cambiada (capítulos que acaban por objetivos, obligatorios y de influencia, primer tramo de unos 20 años y, si gana Roma, objetivos nuevos como negociar las condiciones), 12b y 13c (0038).
- **Habilidades, etapa 1 (Antía, ADR 0037) en main** tras la QA en una copia limpia (GCC debug 4/4) y la CI; en Windows hubo que quitar un `getenv` de diagnóstico de `galsim_skill_criteria` (MSVC lo trata como error). Fallan M2 (caza) y M1 de madera: es equilibrio de la agenda, para Roi.
- **Siguiente:** Roi (caza en la agenda, P175, y rehacer la campaña con 0038), Iria (Roma tras la conquista y el territorio), Xoán (maqueta de los menús).

## 2026-12-16 (madrugada) · Jornada nocturna del estudio: respuestas del director, construcción, primera persona, biblia visual y sonido (acta)

_Sesión de Breogán (`claude/vigilant-euler-9wrezh`), con el listón de 16 horas de ESTADO. El director contestó en directo hasta que se fue a dormir («buenas noches equipo, a tope!»)._

**Decidido por el director**
- **[0024](decisiones/0024-construccion-nombre-y-orden-de-fases.md):**
  - 1a: construcción libre, con ayuda inteligente, refugios mientras no hay castro y, en primera persona, sin mando sobre la construcción;
  - 2a: «castreños» y «galaicos», nunca «celta», con los pueblos como facciones futuras;
  - 3b: la comarca antes que toda Galicia; paso a paso y sin prisa por la demo;
  - H0.5 aprobada.
- **[0025](decisiones/0025-primera-persona-respuestas.md):**
  - 10a: personaje propio y personalizable;
  - 11: mezcla de habilidad y destreza;
  - 12a: diálogo con opciones de respuesta, más adelante.
- Dejó dos frases a medias: «… tu familia te ayudará pero eso…» y «Luego también.». Se le preguntan a las 8.

**Hecho (todo en main salvo lo que se indica)**
- **Antía:**
  - cola de órdenes (ADR 0022), con QA independiente, hallazgos arreglados y CI 4/4;
  - agenda por franjas (ADR 0026), en la rama `claude/un-ano-en-castrolandin`, con CI verde, pendiente de QA y de la revisión de Roi.
- **Roi:**
  - contrato de las 17 órdenes de la asamblea (`un-ano-en-castrolandin.md` §4.1);
  - `primera-persona.md`, con la v0 y el guion de una demo de 10 minutos;
  - `construccion.md`: libro de planos, ayuda inteligente, dormir y guardar el primer año;
  - provisionales P45–P71.
- **Iria:**
  - visto bueno, sin veto, a todo lo de la noche;
  - veto de la crónica levantado;
  - `indumentaria-y-aspecto.md` (11 tipos de persona, anacronismos visuales);
  - los *Cileni* (Caldas de Reis, a 8 km; reconstrucción antes de Roma);
  - códice `castrenos-galaicos-y-celtas.md` v1;
  - revisión independiente de la biblia visual. La corrección más útil: el «manto largo» no está en el griego de Estrabón III 3, 7.
- **Xoán:**
  - crónica con rótulo fijo (11 MB);
  - `docs/arte/biblia-visual.md`;
  - láminas `tipos-300ac.jpg` y `paleta-300ac.jpg`, rehechas con la revisión de Iria.
- **Uxía:**
  - `docs/diseno/sonido.md`;
  - 60 fuentes con la licencia leída;
  - muestras de otoño (80 s) e invierno (75 s) en `docs/audio/`, revisadas por Iria.

**Decidido por el estudio (técnico u organización)**
- Lo de detalle va como provisional (P45–P72). P72: sin oro ni torques en el año 1.
- Pasa a `pendientes.md` la pregunta 13: qué es «bloque a bloque» para el jugador.
- El vídeo de la crónica se recomprime a crf 30 (de 29 a 11 MB) para no inflar el repositorio.

**Sigue**
- Agenda: QA y revisión de Roi; después, a main.
- Informe al director a las 8:00. A las 7:15 lo prepara una tarea programada.

---

### Añadido (16-12, 00:20–01:00 UTC) · Agenda en main, ajuste de Roi y muestra de verano
- **Agenda por franjas en main** tras la QA de Antía (huella de la mañana, matrimonios mayores, hijos de él, validador, huérfanos con su pariente: P82), los cambios P73–P81 de Roi y el calendario de Iria (convención gregoriana actual; abril con arado, escarda y siembra de haba y guisante; «fiesta de la matanza»). Huella de la fundación `0x3CB4B2452B1F7007`.
- **Roi ajustó los 5 criterios que fallaban** (P83–P87): la «casa con apoyo» y un criterio suyo corregido (el agua y la leña llevan horas: se mide la siega de julio). Antía lo implementa en su rama.
- **Tercera muestra de Uxía** (siega de verano, 80 s), apta según Iria sin cambios de audio; en main. Iria: hoz de hierro de Torroso (s. VII a. C.); trilla con varas sueltas, sin mayal; insectos sin verificar.
- **Pregunta 14 al director:** fiesta de primavera («primeros pastos», hacia el 20-3).
- **Parada por uso** (aviso del sistema hacia las 00:50 UTC): Antía cierra en su rama; nada nuevo hasta que se renueve.

### Añadido (16-12, 03:05–05:05 UTC) · Tras renovarse el uso: agenda cerrada, prototipo en texto con asamblea, año 1 en imagen y rendimiento
- **Agenda (ADR 0026) cerrada en main:** la «casa con apoyo» (P83) y P84–P88; cumple los 10 criterios de Roi (`galsim_agenda_criteria --comprobar`). Huella de la fundación `0x2B49EE7E40085D55`.
- **CI de GitHub parada desde las 03:19 UTC** por la facturación de la cuenta (minutos del mes del repositorio privado, probablemente). Se prueba en local con GCC (debug y sanitize) y Clang (debug); Windows queda sin comprobar. Pregunta para el director en el informe de las 8.
- **Prototipo en texto:** etapa 1 (ADR 0027: `galsim_texto`, parte diario, órdenes, guion y repetición) y etapa 2 (ADR 0028: la asamblea con `asamblea.json` de Roi, frases revisadas por Iria, votación casa por casa, sondeo, insistir con coste de confianza, paradas en la víspera; normas aprobadas aún sin efecto). Roi la jugó y midió (P97–P104): las cifras cuadran; falta variedad hasta que llegue la comida. Cabeza de casa según 0012 §3 (viuda antes que hijo). Iria: causas de muerte infantil como «lo que diría la gente» y nunca el nombre del progenitor del mismo sexo. **Etapa 3 en marcha** (Antía).
- **Vista del año 1** (Xoán) con el visto bueno de Iria y una segunda pasada (vacas castañas, robles de primavera, tocones). Queda el terraplén, que aún se lee liso.
- **Rendimiento (ADR 0029):** 15 000 personas durante 100 años, de 42,5 s a 1,4 s con las mismas huellas.
- **Error de Breogán:** una copia a medias del arte de Xoán entró en main antes de la revisión de Iria; Iria la revisó después sin vetar nada. Desde entonces, las copias de seguridad de trabajo ajeno no van a main hasta su revisión.

## 2026-12-15 (noche) · Cierre de la rama de la tarea programada: reglas de pareja, roca y piedra, en main

_Trabajo de la sesión de la tarea programada (rama `claude/nifty-shannon-wtlgv3`), en paralelo a la del estudio. El director pidió cerrarla e integrarla en main para que el estudio tenga acceso a todo._

**Hecho**
- **Roca del cerro** (E2, IGME permitido): en la hoja MAGNA 152, consultada en una malla de 600 m alrededor de la croa, Castrolandín y Alto do Castro están sobre el granitoide migmatítico del Grupo de Lage; los esquistos empiezan a unos 300 m al noreste. Con la memoria de la hoja (§4.1.2) se describe la roca en `castros/castrolandin.md` §1.3. Que se construyera con ella es una reconstrucción.
- **Piedra de los renders** según esa roca:
  - un granitoide gris claro de dos micas, con motas de biotita, bandeado, óxido, líquenes y suciedad;
  - piedras con caras partidas en vez de cantos redondeados;
  - hiladas de altura desigual, calzos en las juntas y piedras de remate.
  - El primer intento salió casi blanco por un fallo de mezcla en el bandeado; corregido. Capturas de suelo y aérea nuevas.
  - No resuelve lo que señalaron Xoán e Iria en la reunión (parapeto de tierra dominante, brezal, tierra pisada); sigue pendiente.
- **Crónica:** los homónimos vivos del mismo castro se distinguen por el padre o la madre («Albura (22), la de Camalus»), como pidió el director (E1); los recién nacidos, sin filiación. El veto de Iria al rótulo sigue en pie.
- **Reglas de pareja (0018 §1–3) y nombres reconstruidos (0015 §1)**, por el programador del núcleo:
  - parentesco con `kin_pairing`;
  - historial de uniones para los parientes políticos (partida guardada en formato 5);
  - límite de edad como filtro;
  - pruebas construidas a mano para cada caso;
  - huellas de oro actualizadas a propósito.
  - Con la primera versión, el límite de edad empujaba hacia los primos (2,9 % de nacidos a los 100 años). Se integró la variante que aplica el texto de 0018 («espera un año»): 0,4 %.
  - Antes → después, a los 100 años: primos 12,4 % → 0,4 %; tíos con sobrinos 2,9 % → 0; parejas con 20 años o más de diferencia 7 % → 1,4 %.
  - Pruebas en verde con GCC, con detectores y en Clang; CI 4/4 (también MSVC); H1.4 cumple (100 de 100).
- **Informes:** `simulacion.html` y `fundacion.html` regenerados. La fundación ya no dice «sin decidir» de los tamaños ni que la residencia sea 50/50 (es 60/40 desde 0012; el parámetro ya lo era, solo fallaba el texto).
- **`tareas-pc.md` §1:** el estudio mide el hardware del PC con PowerShell en la primera sesión allí, sin pedírselo al director.
- Las 33 respuestas del director están todas en 0014–0018 (comprobado una a una).
- Main se unió en la rama sin conflictos y la rama se integró en main.

**Decidido (técnico)**
- Lectura conjunta de 0018 §1 y §3: si hay algún candidato sin parentesco y todos están fuera del límite de edad, se espera un año antes de recurrir a un primo. Está anotado en 0018.

**Sigue** (para el estudio)
- Xoán: el rótulo vetado de la crónica y las vistas con parapeto de tierra y brezal.
- Antía: «Un año en Castrolandín» (ya puede empezar: las reglas de pareja están en main) y la prueba de rendimiento.
- Roi: el mapa de habilidades (0017 §3), junto con «Un año en Castrolandín».
- Trabajo diario a `data/`, e investigación de epidemias y de personas realistas.

---

## 2026-12-15 · Nace el estudio y primera reunión (acta)

**Hecho**
- El director pidió organizar el trabajo como un pequeño estudio ([0019](decisiones/0019-estudio-por-departamentos.md)):
  - sección `<estudio>` en `CLAUDE.md`;
  - fichas de los cinco departamentos en `.claude/agents/`: Antía (programación), Xoán (arte), Uxía (sonido), Roi (jugabilidad) e Iria (historia, con veto);
  - los seis agentes por función de la 14-12 se archivan en `docs/archivo/agentes-por-funcion/`, con su correspondencia;
  - manual en `docs/estudio.md`, tablón en `docs/tablon.md`;
  - oficina en pixel art (`oficina/`, `tools/oficina.py`), probada en claro, oscuro y móvil, y publicada como página privada (enlace en `ESTADO.md`).
- **Primera reunión.** Asistentes: Breogán (modera), Antía, Xoán, Uxía, Roi e Iria. Cada uno se presentó en el tablón, revisó el proyecto desde su oficio y propuso una idea; después hubo una ronda de respuestas cruzadas (15 mensajes).
  - **Antía:** compiló desde cero (109 casos de prueba, CI en verde, 100 años de un castro de 150 personas en 0,02 s). El coste crece al cuadrado con la población (15 000 personas, 42 s) y aún no hay órdenes del jugador ni agenda de cada persona. Propone la agenda por franjas y una cola de órdenes reproducible.
  - **Xoán:** la base es de verdad (relieve del IGN, planta medida), pero los renders muestran una muralla de piedra donde dominaba el parapeto de tierra, césped y árboles de dehesa. Propone un kit de mampostería con piedra de varios tamaños.
  - **Uxía:** la biblia da casi todo el ambiente sonoro; la «música celta» actual es anacrónica y no se pueden leer las licencias de audio desde la nube. Hizo una prueba sintetizada de lluvia, viento y hogar.
  - **Roi:** aún no hay bucle de juego («un acuario que se mira»). Propone «Un año en Castrolandín»: un prototipo en texto que se para en cada estación.
  - **Iria:** el Hierro está muy bien cubierto; el Neolítico, el Bronce y Roma, flojos, y el códice sin empezar. Cotejó Estrabón III 3, 7 en LacusCurtius. **Veto** a la crónica en vídeo: rotula la fundación del 300 a. C. sobre el castro de hacia el 50 a. C.
- Mientras se reunía el estudio, el director respondió las 33 preguntas (0014–0018, entrada de abajo); el cierre las tuvo en cuenta.
- Ajustes menores: guía de la biblia (revisión por Iria), `tareas-pc.md` §4 (LacusCurtius, Perseus, The Latin Library y Wikisource ya se leen desde la nube), aviso del veto en `capturas/render/README.md`, glosario y `tecnico.md`.

**Decidido**
- **Técnico (Breogán):**
  - se aplica el veto de Iria: la crónica no se enseña hasta llevar el rótulo «Imagen: el castro hacia el 50 a. C. (reconstrucción)»;
  - quien compile en paralelo usa su propia carpeta (`cmake --preset debug -B build/<nombre>`);
  - el estudio queda en la ADR 0019.
- **Al director (ronda 8 en `pendientes.md` y en la oficina):**
  1. qué hacemos primero (★ «Un año en Castrolandín», por unanimidad);
  2. cómo preguntar lo de detalle (★ solo lo que bloquea o cambia el rumbo);
  3. webs nuevas para sonido y licencias (★ sí);
  4. música (★ «arqueológica»);
  5. habla (★ sin palabras inteligibles).
- Desacuerdos: ninguno de rumbo. Sobre el kit de piedra de Xoán, Antía lo ve barato en Unreal (piezas repetidas); el presupuesto de piezas se fija al medir el PC.

**Sigue**
- Lo que ya estaba en curso (reglas de pareja y nombres).
- Encargos que no dependen del director:
  - Xoán: rótulo de la crónica y vistas con brezal y piedra de varios tamaños;
  - Iria: códice v0 y cotejo de Roma;
  - Uxía: fuentes de sonido marcadas como reconstrucción;
  - Antía: rehacer `fundacion.html` y la prueba de rendimiento;
  - Roi: catálogo de actividades y lugares.
- Con la respuesta del director a la ronda 8, repartir las decisiones en el tablón y registrarlas en `decisiones/`.

---

## 2026-12-15 · Las 33 respuestas del director, al registro

**Hecho**
- La sesión se reinició y acumuló las tareas programadas del 15-12; se retomó el turno a medias: pasar al registro las respuestas que el director dio a las 33 preguntas de `preguntas.html`.
- Cinco decisiones nuevas: 0014 (producción, gráficos y ampliación de la visión), 0015 (nombres, roca y trabajo diario), 0016 (Alto do Castro y crisis), 0017 (caza y maestría) y 0018 (relaciones y huérfanos). 0012 remite a 0018 para los huérfanos.
- `vision.md` conserva la copia literal y añade «Ampliaciones del director»: listón gráfico de *Kingdom Come: Deliverance*, mundo en el que nada está por estar, personaje propio en primera o tercera persona más adelante, mecánicas y gráficos a la vez, y el gestor que influye sin decretar.
- `pendientes.md` sin las preguntas respondidas; con el mapa de habilidades (lo prepara el estudio) y el tiempo de cada año, ya listo para plantear.
- `preguntas.html` pasa a ser «Tus respuestas, tal como las he entendido», con los cuatro puntos interpretados en verde (A2, C3, C4 y D1).
- IGME permitido en el entorno (`info.igme.es`, `mapas.igme.es`), como pidió el director (E2).
- Glosario: porción vertical, MetaHuman, Megascans y Poly Haven, mapa de habilidades, modelo SEIR, zoonosis, regla de Chayanov y homónimos.
- `ESTADO.md`: objetivos reordenados (calidad visual, reglas de pareja, mapa de habilidades, trabajo a `data/`, investigación de epidemias y de personas, diseño de relaciones) y fase 10 «Personaje propio» en la hoja de ruta.
- En marcha, con el programador del núcleo: reglas de pareja D1–D3 y los cuatro nombres femeninos reconstruidos (E1).

**Decidido**
- Interpretaciones del estudio, pendientes de que el director las confirme:
  - **A2:** mecánicas y gráficos a la vez.
  - **C3:** el sistema de diez niveles se propondrá para todos los oficios.
  - **C4:** lo que ve el jugador sale del rastreo, en palabras o como estimación.
  - **D1:** primos hermanos solo como último recurso.

**Sigue**
- Revisar e integrar las reglas de pareja y los nombres (con prueba de oro y CI).
- Roca real del cerro (MAGNA 152).
- Propuesta del mapa de habilidades.
- Trabajo diario a `data/`.
- Investigación de epidemias y de personas realistas.

---

## 2026-12-14 · Residencia decidida, renders con datos del IGN y crónica en vídeo

**Hecho**
- El director pidió parar el 12-12 para no gastar uso: se desactivó la tarea programada y se reactiva hoy, a petición suya.
- Respuestas de residencia y herencia pasadas al registro (ADR 0012) y quitadas de pendientes. `residencia_con_la_mujer` pasa a 0,4 (con fuentes `decision_residencia` y `fernandez_cortizo_2015`); cambia a propósito la huella de oro de los dos asentamientos. `diseno/personas.md` recoge las decisiones y la directriz de memoria y autonomía.

**Decidido**
- 0012: residencia 60/40 hacia la familia del hombre; casa con los padres según la investigación; cabeza de casa, el hombre mayor y luego su viuda; herencia variable por familia salvo costumbre del castro; viudas que se van a la casa del nuevo marido (lo contrario, mal visto y sin más autoridad que ella o un pariente de sangre); bienes que se juntan si quieren.

**Hecho (tarde)**
- **Renders con datos reales** (ADR 0013): el director permitió los servidores del IGN. Relieve MDT05/MDT25 y ortofoto PNOA de máxima actualidad, en la que se ven con claridad las estructuras consolidadas. Planta digitalizada (`tools/render/planta.py`) y comprobada con la fig. 25 de Parcero-Oubiña et al. 2009: croa de 93 × 55 m, 0,41 ha y 243 m de borde, y posición con ± 10 m (antes ± 200 m). Escena en Blender (`bpy` 5.3, Cycles en CPU): piedra hilada a hilada, paja por haces (unos 29 000), hierba, robledal en manchas, matorral, gente y vacas.
- **Fallos vistos al mirar los renders y corregidos:** muralla con esquinas rectas (ahora una curva suave), escalones del MDT en metros enteros en las laderas (más suavizado), tejados que desde el suelo parecían pirámides de madera (ahora paja por haces con el borde deshilachado) y árboles que de cerca parecían cubos (ahora ramilletes de hojas).
- **Revisión histórica** (20 puntos, aplicada): etiquetas de las medidas propias («[CONSENSO sobre lo visible]» no existía), la muralla no la menciona Ayán, el foso en V no viene de Punta dos Prados, la puerta no tiene posición conocida, las fases de la fig. 25 se habían leído mal y la casa con atrio es identificación propia. En la escena: el muro del atrio estaba al sur de la casa y pasa al norte, con la puerta hacia él; el parapeto ya no rodea el tramo oeste; el foso estaba mal situado por un índice del anillo; vegetación de los carbones del yacimiento (avellano en vez de abedul, aliso y fresno solo en los fondos de valle). Hoja MAGNA del castro: la 152. Las UTM de Ayán quedan a 24–39 m del punto medido según la transformación.
- **Crónica en vídeo** (`tools/render/cronica.py`): 50 años de la partida de la fundación (semilla 42) sobre el render aéreo, con el registro de sucesos del núcleo tal cual.
- **Estudio:** cuatro agentes nuevos en `.claude/agents/` y reglas en `docs/estudio.md`. Ronda 7 (PC, orden de trabajo, recursos gráficos, MetaHuman, castro al empezar) y una página con las 24 preguntas abiertas (`docs/informes/preguntas.html`).

**Hecho (madrugada, tarea programada)**
- **Nombres repetidos** (objetivo 0 bis): en la crónica nacían tres Albura en un año. `NamingSystem` evita ahora, además del nombre de un hermano vivo, el de cualquier vivo del mismo sexo y castro nacido a menos de 15 años, mientras quede algún nombre libre. Es una regla blanda, con prueba nueva en `test_naming.cpp`.
- Cambian a propósito las huellas de oro del castro y de la fundación; la de dos asentamientos no cambia, porque no usa nombres. Pruebas en verde, también con los detectores.
- En la semilla 42, las parejas de homónimos de edad parecida bajan de 16 a 4. Las repeticiones restantes son entre generaciones, porque solo hay 46 nombres verificados. Pregunta de diseño «Homónimos» en pendientes.md: distinguirlos por el nombre del padre, como las inscripciones.

**Hecho (mañana, tareas programadas)**
- **Vuelo en órbita del castro** (`docs/capturas/render/vuelo-castrolandin.mp4`): vista `orbit` en `build.py`, con fotogramas numerados que se reanudan si se corta el proceso, y `montar_vuelo.py` para el rótulo y la nota final. Son 240 fotogramas de 1280×720 con 16 muestras, a unos 30 s cada uno.
  - La primera prueba miraba a contraluz en la segunda mitad. Se cambió a un sol de media tarde del sur-suroeste y a un arco que acaba al este.
  - Al moverse la cámara se veían dos defectos: el cuadrado de la hierba, ahora con borde difuminado, y el foso cortado en seco, que ahora se cierra en los últimos 9 m.
  - Entre fotogramas no hay saltos: la diferencia sigue la curva de la cámara.
- **EEVEE**: funciona sin tarjeta gráfica tras instalar Mesa (EGL), pero con esta escena tarda más de 10 min por imagen pequeña. Descartado en la nube.
- **Crónica en vídeo regenerada** con la regla nueva de nombres.
- **Tiempos y rendimientos del trabajo** (H1.5): investigación con agente, revisión histórica (24 hallazgos; los graves eran una cuenta de días por adulto mal hecha y un 0,5 de Sahlins que es una convención contable, no una medida) y corrección. Cinco preguntas de diseño en pendientes.md. Las cifras no pasan a `data/` sin una segunda revisión.
- **Red:** la petición de permitir el IGME (hoja MAGNA, para la roca del cerro) quedó interrumpida; anotada en los bloqueos de ESTADO.
- **GitHub:** a media mañana la subida falló porque había que reconectar la cuenta de GitHub. Los commits se quedan en local hasta que se pueda subir.

**Hecho (08:05, tarea programada)**
- GitHub sigue devolviendo 403 en la subida y la descarga, y pide reconectar la cuenta.
- **LiDAR de Castrolandín:** el Centro de Descargas del CNIG tiene la tercera cobertura del PNOA (2024, 5 puntos por m²) en la hoja `PNOA-2024-GAL-536-4721-H29-NPC01.LAZ`, que contiene el castro. Su descarga directa lleva una protección contra programas automáticos (un campo trampa y una firma de navegador), que no se salta. La descarga queda como tarea manual en `tareas-pc.md` §5. El servicio WCS del IGN llega solo a 5 m.
- Se para pronto, para no acumular trabajo sin copia en GitHub.

**Hecho (noche, a petición del director: «continúa»)**
- GitHub estuvo sin cuenta vinculada (403 en git y en la API) desde media mañana. Por la noche el director lo reconectó: se subieron los 8 avances pendientes, la CI salió verde (4/4) y `main` se integró por avance rápido.
- **Personas y vacas nuevas en el render** (`tools/render/creatures.py`): cuerpos hechos con secciones encadenadas en lugar de cilindros sueltos.
  - Personas con hombros caídos, cinturón, pliegues en la falda de la túnica y mangas que salen del torso.
  - Ropa según Estrabón III 3, 7: los hombres, casi todos con sayo oscuro abierto por delante y prendido al hombro; las mujeres, con vestido largo de color, cenefa en el bajo y a veces manto. Pelo largo pintado sobre la cabeza con línea de nacimiento, trenza en algunas mujeres y barba en algunos hombres.
  - Tres posturas (de pie, andando y con un cesto a la cadera), niños con la cabeza proporcionalmente mayor y ancianos algo encorvados y con canas.
  - Vacas de 1,08 m a la cruz de media (dato de la biblia), con cuello y papada, cabeza que pace o mira al frente, cuernos en lira, patas con corvejón y rabo con borla. La forma y el color son elección estética, sin estándar de raza.
  - Lámina de revisión `figuras.py` (con `--old` para comparar con las figuras anteriores). Las anteriores siguen en `assets.py` como `person_old` y `cow_old`.
  - Rebaño de 14 ovejas junto a las vacas: 0,50 m a la cruz (dato de la biblia), hembras sin cuernos (como las de La Campa Torres) y carneros con cuernos enroscados; lana parda oscura como la Soay (reconstrucción).
  - En la escena hay ahora 28 personas, el tamaño del grupo fundador, y van por el suelo pisado de la croa en vez de pegadas a las casas, donde las tapaban los muros. Rehechas las vistas a ras de suelo y aérea.
- **Segunda revisión histórica** de `trabajo-tiempos-y-rendimientos.md`: 18 hallazgos (uno alto), sin anacronismos, todos aplicados (el de la pregunta del sexo, completado aquí).
  - Las filas sin fuente comprobada (trilla, molienda, hilado y tela) quedan como valores de equilibrio, sin citar su origen sin verificar.
  - La escarda se cuenta por pasada, con dos pasadas. Los totales por hectárea ya casan con sus horquillas: 28 jornadas con bueyes y 40 a mano.
  - La mampostería de la muralla baja de 0,5 a 0,3 m³ por persona y día, para casar con la piedra de una casa; el aviso de `cooperacion-y-conflicto.md` §1.3 cambia con ella.
  - La cabaña perecedera pasa de 60 a 90 jornadas.
  - La trilla se hace con varas o con la pisada del ganado (Plinio dice *perticis*); el mayal articulado queda sin verificar.
  - Pastoreo: un pastor por 80–100 ovejas, pero por unas 50 cabras.
  - Preguntas: la de la molienda dice ahora 1,5–3 h por casa de 5; «cuánto trabaja cada casa» y «esfuerzo extra» van por separado, y hay una nueva sobre el sexo y la fuerza. Son 7 preguntas (E3–E9 en `preguntas.html`, que suma 33).

**Sigue**
- Que el director conteste `preguntas.html` (sobre todo A1, su PC).
- Más calidad visual: roca real del cerro (IGME), LiDAR del CNIG para el parapeto, gente en las vistas del castro y ovejas, cabras y cerdos.
- Confirmar con el director qué pasa con los huérfanos.

---

## 2026-12-12 · El tiempo de cada año y el ganado

**Hecho**
- **El tiempo de cada año y las cosechas** (`historia/04-hierro-castreno/tiempo-anual-y-cosechas.md`), para la ronda 5, pregunta 2. Cada año agrícola es normal o lluvioso, con rachas, y hay siete sucesos por ventana del calendario con su efecto en cada cultivo. La cuenta, comprobada con un guion de 2 millones de años, da 1 año de escasez de cada 6 y 1 de mala cosecha grave de cada 16, con el doble de riesgo tras otro año grave. Mezclar cultivos protege de la catástrofe, no de la escasez.
- **Revisión histórica aplicada.** El revisor comprobó en los PDF las heladas de Lugo, las rogativas de Santiago y la tabla de 1677–1711, y encontró un error grave: las lluvias de mayo impedían sembrar el **maíz** y el lino, no el mijo (en el s. XVII el maíz se llamaba «millo»). También corrigió las rogativas de julio–septiembre (mitad por lluvia, mitad por sequía), los recuentos de diezmos (son mínimos) y varias etiquetas. Probé la mezcla con menos mijo: los años graves pasan a 1 de cada 14.
- **Cinco preguntas del tiempo** en «Para rondas siguientes», entre ellas qué cuenta como «mala cosecha grave», que decide cuándo sube la mortalidad por hambre.
- **Ganado** (`historia/04-hierro-castreno/ganado-rebanos-y-manejo.md`): reproducción, alimentación, productos, pérdidas y rebaño por casa, con Cantodorxo leído entero (casi un 60 % de ovicaprinos, vacas de unos 108 cm a la cruz). Recalculé su tabla de crecimiento con un modelo por edades: el vacuno crece del 0 al 5 % al año según el forraje, y ovejas, cabras y cerdos se disparan si nada los frena.
- **Revisión histórica del ganado aplicada.** El revisor confirmó las fuentes principales, pero quitó tres conclusiones sin base: la edad de 1,5–2 años para los cerdos sale de un solo animal (en Asturias y Burgos se sacrificaban a todas las edades); no hay ningún yacimiento de interior con fauna, así que no se puede decir que allí hubiera menos ovejas; y el número de caballos por castro es reconstrucción (además, en La Ulaña se comían). También corrigió el «establo» de los recintos con patio, que es una interpretación (cambiado también en `arquitectura-y-yacimientos.md`), y cuatro números de pasaje de Columela y Varrón.
- **Cinco preguntas del ganado** en «Para rondas siguientes» (escala, qué frena el rebaño, quién decide el sacrificio, qué ve el jugador y robo), con dos ajustes del calendario.
- **Datos del ganado** (`data/ganado_ciclo.json`): un registro por especie y parámetro (gestación, primer parto, partos al año, crías por parto, fin de la cría, destete, edad máxima y mortalidad), con rango, certeza y fuente. El cerdo y el caballo no tienen mortalidad ni edad máxima porque no hay fuente: quedan vacíos, no inventados. El núcleo los carga (`load_life_history`) y comprueba la biología (el primer parto antes del fin de la cría, los partos que caben en un año según la gestación). En `ganado.json`, el perro, la carne de caballo y las fuentes de fauna ya leídas; ocho fuentes nuevas.
- **Página del ganado** (`tools/informe_ganado.py` → `docs/informes/ganado.html`): con esos datos y un modelo por edades, sin sacrificios las vacas crecen un 3 % al año, las ovejas un 6 % y las cabras un 20 %; con todos los valores del rango en contra, las tres menguan, y con todos a favor, se disparan. Una piara aguanta perder un 63 % de sus hembras al año sin menguar y las yeguas solo un 12 %. Corregida la tabla §7.1 del documento, que usaba supuestos algo distintos de sus propias tablas (daba un 10 % a la oveja y un 15 % a la cabra).

- **Parentesco y parejas** (`historia/04-hierro-castreno/parentesco-y-parejas.md`): ADN antiguo, epigrafía de los *castella*, endogamia y distancias de boda en Terra de Montes (s. XVIII), diferencia de edad, tabúes comparados y clásicos. El revisor confirmó las cifras en los escaneos y pidió medir la causa de tantos primos en vez de suponerla: con un castro de 1000 personas los primos hermanos bajan al 0,4 % de las parejas (12 % en la partida de la fundación a 100 años), pero si la mitad de las parejas sigue saliendo del propio castro, los vecinos no bastan. Corregidas las etiquetas (el ADN pasa a sin verificar; lecturas de un autor sin [CONSENSO]), la inscripción de Fabia ya no se usa como prueba, y se añaden los parientes políticos y la endogamia de aldea.
- **Preguntas de parejas** en «Para rondas siguientes»: tres en vez de dos (parientes de sangre, parientes políticos y criados en la misma casa, diferencia de edad).

- **Informe de la fundación:** nueva columna de nacidos según el parentesco de sus padres, que es lo comparable con el ADN antiguo: en 50 partidas de 50 años, el 5,6 % de los nacidos tiene padres primos hermanos y el 1,7 % tío o tía con sobrina o sobrino.
- **Cooperación y conflicto** (`historia/04-hierro-castreno/cooperacion-y-conflicto.md`): trabajo comunal, casa y comunidad, ayuda mutua, banquetes, disputas, violencia, prestigio y la relación entre los dos castros. Base: Sastre 2004 leído entero, Estrabón y Diodoro en la Loeb, y García Ramos 1909 y Dias 1948 (Vilarinho da Furna) como analogías. El revisor confirmó las citas de Sastre, pero encontró una cita de Dias recortada (en Vilarinho solo votaban las mujeres viudas o con el marido emigrado, justo lo contrario de lo que parecía), tamaños de población distintos de los de la partida, un cálculo del parapeto que no avisaba de que mide el parapeto final (el rango pasa a 2500–12 000 jornadas) y la *timé* y los banquetes de rango, que Sastre atribuye a los grandes castros. Las *esfolladas* son del maíz. De paso, la exogamia de los castros pequeños ya tiene autor: es un argumento demográfico de Sastre, no epigráfico (añadido a `parentesco-y-parejas.md`).
- **Cinco preguntas de cooperación y conflicto** en «Para rondas siguientes» (quién decide, obras comunes, ayuda mutua, disputas, banquetes).

- **Residencia, cabeza de casa y herencia** (`historia/04-hierro-castreno/residencia-y-herencia.md`), con Sobrado Correa (2001, interior de Lugo) y Fernández Cortizo (2015, Cotobade, a 20 km de Cuntis) leídos enteros. El revisor confirmó casi todas las cifras, pero corrigió tres cosas: la «presumible patrilinealidad» de Sastre es de los grandes castros y habla de descendencia, no de residencia; en Cotobade unas tres de cada cinco parejas empezaban con al menos uno de los padres (no «casi la mitad»), casi a partes iguales con los del marido y los de la mujer; y la tendencia hacia la familia del hombre es débil, así que la pregunta parte de lo decidido en 0009 («donde convenga, con una tendencia») y la recomendación va «por poco». No pudo cotejar Rial García y Rey Castelao (2008) porque Dialnet fallaba.
- **Cinco preguntas de residencia y herencia** en «Para rondas siguientes»; glosario con patrilocalidad, matrilocalidad, familia troncal, mejora, *petrucio* y «casa y compañía».

**Incidencias**
- El límite de uso cortó el 11-12 por la noche la revisión y la investigación del ganado; se reanudaron al día siguiente desde donde estaban. Los borradores se guardaron antes en la rama.
- El 12-12, hacia las 10:40 UTC, el límite de uso cortó la revisión de residencia y herencia; se reanudó tras la renovación sin perder trabajo.

**Sigue**
- Todo lo pendiente de diseño depende del director (rondas 5 y 6, `personas.md`, hoja de ruta y PC). Mientras tanto, investigación de apoyo (residencia y herencia; trabajo diario por sexo y edad) y herramientas del núcleo.

---

## 2026-12-11 (noche) · Caza revisada, Alto do Castro, nombres ampliados y yacimientos

**Hecho**
- **Caza y pesca** (`historia/04-hierro-castreno/caza-pesca-metodos-y-poblaciones.md`): aplicadas todas las correcciones del revisor. Modelo de poblaciones nuevo (crece hasta un techo sin pasarse), densidades y cupos sostenibles rehechos (ciervo 11 %, corzo 15 %, jabalí 20 % al año), pesca de río recalculada (0,2–0,8 % de la energía) y etiquetas y fuentes corregidas. Comprobé con un guion las cifras del modelo; corregí una (el ciervo se agota en unos 12 años, no 10–11).
- **Ronda 6** en `decisiones/pendientes.md`: las cinco preguntas de caza que bloquean los datos (métodos, escala de las poblaciones, maestría con la edad, cómo ve el jugador la caza que queda, vedas). Las otras siete, anotadas para después.
- **Ficha de Alto do Castro** (`historia/castros/alto-do-castro.md`), con las dos memorias de excavación leídas enteras en Digital.CSIC (*TAPA* 37 y 29): tres fases fechadas por carbono 14 (hasta finales del s. V a. C.; ss. IV–III; ss. II–I hasta el cambio de era), defensas, metalurgia del bronce en la fase 2, molinos de vaivén, escanda menor y cebada desnuda, bellotas, importaciones, población de 60–70 y la ocupación «claramente sucesiva» de Castrolandín según sus excavadores.
- **Castrolandín:** coordenadas, croa de unos 100 × 60 m y parapeto de unos 7 m según la descripción académica de 2002; Alto do Castro a 0,8 km; inventario de 14 castros de Cuntis con distancias (vecinos posibles, sin fechar); corregida la fecha de la reforma de Alto do Castro (comienzos del s. IV a. C.).
- **Nombres:** `data/nombres.json` pasa de 12 a 46 (24 de hombre y 22 de mujer), comprobados en el diccionario de Albertos Firmat y, en tres casos, en las transcripciones de Pereira Menaut 1982. Comprobé al azar 8 entradas en el texto del diccionario. Boutius baja a peso 2 y Boutia a 1 porque casi no aparecen en *Gallaecia*. Prueba de oro actualizada a propósito.

**Decidido (técnico)**
- Pesos de los nombres según los testimonios vistos en el Noroeste (3 si hay cuatro o más, 2 si dos o tres, 1 si uno).
- Prohibir las parejas en línea directa (abuelos, bisabuelos) es la corrección de un fallo, no una decisión de diseño: la regla ya impedía padres e hijos.

**Incidencias**
- La base epigráfica de Heidelberg (EDH) bloquea las descargas automáticas con una protección contra robots, así que no hay números EDH; se usó el diccionario de Albertos en archive.org.
- Un commit de la ficha arrastró sin querer el documento de nombres antes de revisarlo; lo revisé después y no hubo que cambiar nada salvo la decisión de Boutius/Boutia.

- **Rendimiento:** el informe de la simulación mide el tiempo de cada partida. En la versión optimizada, 100 años de un castro de 150 personas tardan unos 0,02 s y 50 años unos 0,01 s, de sobra para simular siglos en minutos.
- **Yacimientos en datos** (`data/yacimientos.json`): Alto do Castro, Castrolandín y los otros 11 castros de Cuntis con coordenadas UTM, altitud y, en los dos excavados, fases fechadas con su certeza. El núcleo los carga (`load_sites`), mide distancias en metros enteros y dice qué castros estaban ocupados un año dado. Tiene pruebas propias y de robustez, y reglas en el validador.
- **Página de yacimientos** (`tools/informe_yacimientos.py` → `docs/informes/yacimientos.html`): mapa de los castros alrededor de Castrolandín y cronología de las fases con el relleno según la certeza.
- **Glosario:** croa, carbono 14, fase de ocupación, memoria de excavación, molino de vaivén, UTM y datum.
- **Parentesco** (`sim/include/galsim/kinship.hpp`): el núcleo calcula el antepasado común más cercano de dos personas (hermanos, tío y sobrina, primos…). Al medir las parejas salió un fallo: el reparto permitía abuelo y nieta (2 casos en 3364 parejas de 40 partidas). Ahora nunca une ascendiente y descendiente ni hermanos, y el informe lo comprueba como caso absurdo. La prueba de oro no cambia.
- **Dos preguntas nuevas** en «Para rondas siguientes»: qué otros parientes pueden emparejarse (hoy, un 12 % de primos hermanos y un 3 % de tío o tía con sobrina o sobrino) y la diferencia de edad en las parejas (un 8 % con el hombre 20 años mayor o más). El informe de la fundación tiene una tabla nueva con el parentesco de las parejas.

**Sigue**
- Integrar la investigación del ganado (H1.5) y la del tiempo año a año (ronda 5, pregunta 2), que están en marcha.
- Biografías en el informe (H1.7).
- Esperar las rondas 5 y 6.

---

## 2026-12-11 (tarde) · Situación de partida, regla de solo adultos, nombres y alimentos silvestres

**Hecho**
- **Situación de partida** (`create_founding` en `scenario.hpp`): se simulan 30 años de historia de Alto do Castro (empieza con unas 61 personas y llega a unas 70), y en la primavera del 300 a. C. sale un grupo de unas 28 personas, siempre por familias enteras, que funda Castrolandín. Se repite de forma reproducible hasta acercarse a los tamaños pedidos (±10 %; 20 de 20 semillas cumplen). En la línea de comandos: `--alto`, `--grupo` y `--historia`. En la interfaz C: `galsim_world_create_founding`. Hay prueba de oro nueva.
- **Informe de la fundación** (`tools/informe_fundacion.py` → `docs/informes/fundacion.html`): quién sale y quién se queda, las familias del grupo con nombres y edades, la población de los dos castros en 50 partidas y las parejas entre castros. Con la semilla 42 salen 26 personas en 11 familias; Castrolandín tiene una mediana de 36 personas a los 50 años y no se extingue en ninguna de las 50 partidas.
- **Regla de contenido «solo adultos»** ([ADR 0011](decisiones/0011-regla-de-contenido-solo-adultos.md)). El informe de la fundación destapó que algunas mujeres formaban pareja y tenían hijos con 16 o 17 años (la edad se sorteaba entre 16 y 20). Ahora:
  - hay una edad mínima de 18 años para los dos sexos, que el núcleo y el validador imponen;
  - la edad media de la mujer al emparejarse pasa a 19 ± 1, como licencia creativa documentada en la biblia;
  - el primer hijo de las parejas iniciales nunca se concibe antes de los 18;
  - hay una prueba nueva y un caso absurdo nuevo en el informe.
  - Efecto: 6,1 hijos por mujer (antes 6,3) y +0,23 % anual sin crisis (antes +0,36 %). H1.4 sigue cumpliendo.
- **Nombres:** dos hermanos vivos ya no comparten nombre; el sorteo deja fuera los de los hermanos. Padres e hijos sí pueden coincidir, como en las filiaciones atestiguadas.
- **Datos H1.2:**
  - `data/silvestres.json`: 14 alimentos silvestres con su temporada, sus restos en castros (los que no tienen entran como reconstrucción, por la ronda 4) y su energía donde hay fuente. Cargador `load_wild_foods`, validador, pruebas y robustez.
  - Haba y guisante entran en `cultivos.json` por los contenedores de As Laias.
- **Caza y pesca:** la investigación (`historia/04-hierro-castreno/caza-pesca-metodos-y-poblaciones.md`) recibió la revisión histórica. Fallos graves:
  - el modelo de poblaciones no daba sus propias cifras;
  - las puntas de flecha estaban mal atribuidas;
  - había decisiones de diseño presentadas como tomadas.
  Un subagente está aplicando las correcciones. Otro verifica en la base epigráfica de Heidelberg (EDH, ya accesible) nombres nuevos para ampliar la lista, que solo tiene 12.

**Decidido**
- 0011 (contenido y técnica): parejas e hijos solo entre adultos; edad de emparejamiento de la mujer 19 ± 1 como licencia creativa.

**Sigue**
- Integrar la caza y pesca corregida y pasar sus preguntas a `pendientes.md`.
- Integrar los nombres verificados en `data/nombres.json`.
- Ficha de Alto do Castro; datos de oficios con maestría cuando se apruebe `personas.md`.

---

## 2026-12-10 (tarde) y 2026-12-11 · Rondas 3 y 4, maqueta, crisis y varios asentamientos

**Hecho**
- **Respuesta del director a las rondas 3 y 4** registrada en [ADR 0009](decisiones/0009-rondas-3-y-4-personas-castrolandin-y-alimentos.md):
  - la partida empieza con la llegada a Castrolandín de un grupo de unas 40 personas de Alto do Castro, que existe, es el socio principal y se simula entero en paralelo;
  - oficios con niveles de maestría;
  - caza con varios métodos y presas, maestría y poblaciones que el jugador solo estima;
  - especies sin restos como reconstrucción; pesca en el río de casa y salidas al curso bajo.
- **Ronda 5** planteada (tamaño de Alto do Castro y cuatro preguntas de diseño de las crisis).
- **Maqueta visual** pedida por el director: tres capturas del castro sobre el relieve real (teselas de elevación de AWS) con personas y nombres de la simulación (`tools/maqueta/`, `docs/capturas/maqueta/`). Avisado de que es técnica, no el aspecto del juego.
- **Diseño de personas (H1.1):** borrador en `diseno/personas.md` con lo decidido, lo propuesto y lo pendiente, para el visto bueno del director.
- **Biblia: crisis demográficas** (`historia/04-hierro-castreno/crisis-demograficas.md`):
  - revisión de `revisor-historico` aplicada: Estrabón III 3, 5 sí cubre el sur de Gallaecia; la gravedad de las epidemias pasa a ser un valor de equilibrio; frecuencias marginales con probabilidades de base de 1/16 y 1/34, que comprobé; etiquetas de la peste y de las destrucciones corregidas;
  - calibración comprobada con `tools/demografia.py`: fondo con los riesgos × 0,90 (e0 = 27,7, +0,35 % anual con 5,5 hijos) y, con crisis, e0 = 24,6 y −0,07 % anual.
- **Núcleo:**
  - prueba de la interfaz C desde C puro (`c_api_smoke`), compilada como C11 en CI;
  - **varios asentamientos** ([ADR 0010](decisiones/0010-varios-asentamientos.md)): registro de asentamientos, residencia de cada persona, sucesos `kUnion`, `kSettlementFounded` y `kMove`, partida guardada v4, interfaz C y exportación con asentamientos;
  - la demografía prefiere pareja del propio asentamiento (un hombre de otro cuenta como 2 años más lejos de la edad ideal); la pareja vive en uno de los dos al 50 %; los hijos menores de 14 años se mudan con su padre o madre. Con 42 y 28 personas, en 40 años, 16 de 50 uniones fueron entre los dos castros.
  - Nueva prueba de oro con dos asentamientos (CI verde en GCC, Clang + detectores y MSVC). Las huellas de oro anteriores cambian a propósito; la población del castro de oro es idéntica (312 personas, 142 vivas). H1.4 sigue cumpliendo: 100 de 100.
- El informe lee las columnas de la exportación por nombre, para que los campos nuevos no lo rompan.

**Decidido**
- 0009 (director): rondas 3 y 4.
- 0010 (técnico): varios asentamientos en el núcleo, con dos reglas provisionales (pareja de otro asentamiento y residencia) en `data/demografia.json`.

**Incidencias**
- Límite semanal de uso: los subagentes se pararon el 10-12 a las 10:00 UTC y se reanudaron el 11-12 tras la renovación (11:00 UTC), sin perder trabajo.
- Muchas revistas académicas siguen bloqueadas por la red de la nube (anotado en Bloqueos de ESTADO).

**Sigue**
- Situación de partida: historia previa de Alto do Castro y salida del grupo por familias.
- Integrar la investigación de caza, pesca y poblaciones de fauna (en marcha) y su revisión.
- Esperar la ronda 5 y el visto bueno de `personas.md`.

---

## 2026-12-10 (mañana) · Continuación automática · Nombres en la simulación

**Hecho**
- Sin respuestas nuevas del director (rondas 3 y 4 abiertas).
- Mejora técnica (autorizada en ADR 0008): cada persona simulada recibe un nombre de `data/nombres.json`, de su sexo y válido en la época del año en curso (en el Neolítico, ninguno).
  - `NamingSystem` en el núcleo, con su propio flujo de azar: no cambia nacimientos ni muertes (prueba que compara el castro con y sin nombres).
  - Partida guardada con la huella de la lista de nombres: una lista distinta o un índice imposible se rechazan.
  - Exportación con el campo `nombre`; biografías del informe con nombres y una nota de que darlos en el Hierro es reconstrucción.
  - Interfaz C: `galsim_world_person_name` (aditiva, la versión sigue en 1).
  - Huella de oro actualizada a propósito (añadir el sistema cambia la huella; la población es idéntica: 312 personas, 142 vivas).
- El cargador y el validador limitan la lista a 65 534 nombres y el peso a 65 535.
- Comprobado: compilación debug y con detectores, todas las pruebas, validador de datos e informe (H1.4 cumple: 100 de 100).

**Sigue**
- Esperar las rondas 3 y 4.
- Si siguen sin respuesta: más mejoras que no dependan de ellas.

---

## 2026-12-10 (madrugada) · Continuación automática · Salud, medicina y oficios

**Hecho**
- Sin respuestas nuevas del director (rondas 3 y 4 abiertas).
- Dos investigaciones nuevas, revisadas por `revisor-historico` y corregidas:
  - **Salud, medicina y curación** (`historia/04-hierro-castreno/salud-medicina-y-curacion.md`). Ningún hallazgo grave. Se corrigen el contagio (la tuberculosis no es solo zoonosis), el efecto de las termas (solo bienestar) y varias citas de Plinio, Silio, Catulo y Díez de Velasco. Orosio VI 21 queda cotejado en el original (`fuentes-clasicas.md` y `05-conquista-romana.md`).
  - **Oficios y artesanía** (`historia/04-hierro-castreno/oficios-y-artesania.md`). El oro del s. IV pasa a debatido (desarrollo en los ss. II–I a. C.); solo lana; la sal, desde la costa; los estilos cerámicos sin verificar para el 300 a. C.; la construcción, un solo oficio. La cita de Nión-Álvarez 2022 se corrige también en la biblia de economía.
- Las preguntas de salud y oficios quedan en `pendientes.md` para la ronda en que se diseñen esos sistemas.
- Incidencia: a las 2–4 h UTC se agotó el límite de uso de 5 horas y los agentes se pararon; se reanudaron a las 4:05 sin perder trabajo.

**Sigue**
- Esperar las rondas 3 y 4.
- Datos de fauna salvaje, alimentos silvestres, legumbres y oficios en `data/` cuando se responda la ronda 4.

---

## 2026-12-09 (noche) · Respuesta del director: ronda 2 y directrices

**Hecho**
- Registrada la respuesta del director en [ADR 0008](decisiones/0008-ronda-2-prototipo-y-directrices.md).
  - Ronda 2 con las recomendaciones: Castrolandín, 300 a. C., vecinos simplificados, tendencias por sexo y edad, y *Lethes: Terra Castrexa*.
  - Tasas que varían por castro; la aldea puede extinguirse, crecer o dividirse.
  - Oficios por capacidad y necesidad, transmitidos; una persona especialista en curar en cada castro.
  - Animales con el mismo realismo que las personas; todas las fuentes de alimento; reconstrucción precisa de los castros reales.
- Datos: el mijo se siembra en mayo–junio; los nombres también se usan en Hierro I, como reconstrucción más débil. Pruebas actualizadas.
- Entorno de la nube: permitidos los dominios de textos e inscripciones en latín (aprobado por el director).
- Criterio de H1.4 según 0008: por partida, ni extinción ni disparo (entre la mitad y el triple); los rangos de la biblia, en el conjunto. Con 100 partidas de 50 años **cumple**: 100 de 100, 8 de 8 medidas y 0 casos absurdos.
- Ronda 3 planteada en `pendientes.md`: necesidades, emociones y personalidad, parejas, intervención en los oficios y fundar otro asentamiento. `personas-opciones.md` marca lo ya decidido.
- Hoja de ruta de la Fase 1 ajustada: animales, alimentos, oficios, especialista en curar y segregación.
- Investigación terminada y revisada (`revisor-historico`), con las correcciones aplicadas:
  - **Ficha de Castrolandín.** Lo leído (Parcero-Oubiña et al. 2009) data la fase más antigua conocida "probablemente" en el s. II a. C., y la fundación en el s. IV solo consta en un resumen y en la Deputación. Población: sin estimación académica; por analogía, 25–60 personas.
  - **Caza, pesca, recolección y fauna.** Caza ≈ 3 % de la carne (Cellagú, con la mitad, está discutido); bellota en todos los yacimientos; legumbres en As Laias; trucha y anguila en el Umia; el salmón y la lamprea, según el salto de Segade.
- Fuentes corregidas: `fernandez_rodriguez_1996` (antes `ramil_fernandez_1996`, autoría errónea), Cantodorxo en O Grove (*Gallaecia* 17) y el enlace de Punta dos Prados en `paleoambiente.md`.
- Ronda 4 planteada: qué Castrolandín hay en el 300 a. C., población inicial, especies sin restos, peso de la caza y peces que remontan el río.

**Sigue**
- Esperar las rondas 3 y 4.
- Investigación: medicina natural y especialistas en curar; oficios del castro.
- Datos de fauna salvaje, alimentos silvestres y legumbres en `data/`, según lo que decida la ronda 4.

---

## 2026-12-09 (16 h) · Continuación automática · Fauna de castros (sin éxito)

**Hecho**
- Sin respuestas nuevas del director; `main` y CI en verde.
- Búsqueda breve de etnografía ganadera y fauna de castros gallegos para los meses del ganado: las fuentes buenas están en webs bloqueadas (revpubli y portalcientifico de la Universidad de León) o caídas (Dialnet, 503); el PDF de Zephyrus que sí se abrió es el de los mariscos de Punta dos Prados, ya citado. Queda una pista sin verificar (ovicaprinos ≈ 60 % de los restos en castros costeros, estudio de Cantodorxo), anotada en la biblia y en `tareas-pc.md` §4, paso 5.

**Sigue**
- Esperar la ronda 2 y las demás preguntas de `pendientes.md`; no insistir en la fauna desde la nube.

---

## 2026-12-09 (tarde) · Continuación automática · Fuentes del calendario y robustez

**Hecho**
- Investigación (subagente `investigador-historico`) de fuentes para el calendario agrario y la energía del grano, escrita en `economia-dieta-y-calendario.md` («Respaldo documental de cada tarea», §4.1, marisqueo de Punta dos Prados). Ninguna fuente da meses para la Edad del Hierro; la etnografía de los ss. XVI–XX respalda la práctica de 13 tareas, que pasan a reconstrucción con 7 fuentes nuevas; las otras 13 siguen como equilibrio provisional.
- La etnografía siembra el mijo en mayo–junio, no en abril: no se cambia el dato sin el director (propuesta en `pendientes.md`). Se retira la fuente de la Xunta, que trataba una faena del maíz.
- Las 3300 kcal/kg del grano cuadran con el USDA (espelta ≈ 3380, trigo ≈ 3270); el rendimiento 1:5 cuadra con la Galicia moderna (semilla, 20–25 % de la cosecha).
- CI: prueba de humo del informe de simulación en Linux GCC.
- Prueba de robustez (`test_robustness.cpp`): 300 partidas guardadas corrompidas (236 rechazadas, 64 cargadas que siguen simulando) y 900 archivos de datos corrompidos, sin fallos con ASan/UBSan.

**Pendiente del director**
- Propuestas del calendario agrario (para la ronda de trabajo y alimentación).
- Opcional: más dominios bloqueados para leer fuentes (`tareas-pc.md` §4).

**Sigue**
- Esperar la ronda 2.

---

## 2026-12-09 (mediodía) · Continuación automática · Nombres, criterio de H1.4 y datos agrarios

**Hecho**
- Nombres de persona: `data/nombres.json` con los 19 nombres atestiguados de la lista A (11 de hombre y 8 de mujer), con zona, peso de frecuencia, épocas de uso (solo Hierro) y 11 fuentes nuevas en `fuentes.json`, todas sin verificar y con nota de qué cotejar. Validador (`check_names`) y cargador `galsim::load_names` con sorteo ponderado reproducible y pruebas.
- Rendimiento medido: un oppidum de 1500 personas durante 100 años tarda 0,24 s; 5000 personas, 1 s.
- Cultivos, ganado y calendario (H1.2): `data/cultivos.json` (escanda, trigo desnudo, cebada, mijo y panizo), `data/ganado.json` (vacuno, oveja, cabra, cerdo y caballo) y `data/calendario.json` (25 tareas por meses, reconstruidas), con 9 fuentes nuevas, validador y cargador `galsim::load_farming` con pruebas. Fuera hasta verificarlos: lino, habas, avena, castaño y fiestas de invierno; el centeno, fuera por no ser prerromano.
- Parámetros económicos (H1.2): `data/economia.json` con los 12 valores de la biblia y su rango (energía, parte del cereal y la bellota, cosecha, rendimientos, superficie, pérdidas en almacén y rebaños); las pérdidas y los rebaños, como equilibrio por no tener fuente. Cargador `galsim::load_economy` con una prueba que comprueba que los cálculos de la biblia cuadran entre sí.
- Revisión histórica (subagente `revisor-historico`) de los datos nuevos, aplicada: sin anacronismos. Nombres: fuera Avelea, Ullea y Cilea (lusitanas, Gallego Franco 2024); Arceltius, Latronius, Rotamus y Caturo, a la lista B; recuentos de Vallejo 2021 corregidos (son de Lusitania y con los femeninos); nombres solo en Hierro II y fase final. Cultivos: tendencia oeste–este (escanda al oeste, trigo desnudo al interior). Calendario: solo 4 tareas tienen fuente que las respalde; el resto, equilibrio provisional. Rendimiento por hectárea, a equilibrio. Diez citas de `fuentes.json` corregidas.
- Prueba de oro con un castro real (150 personas, 30 años, `data/demografia.json`): misma huella exigida en las tres plataformas de la CI.
- Interfaz C (base de H1.8): `galsim_world_create_castro` y `galsim_world_partner`, sobre un nuevo `setup_castro` del núcleo que también usa la línea de comandos.
- Criterio de H1.4 comprobado automáticamente en el informe (`--comprobar`): medidas del conjunto 8 de 8 en rango y 0 casos absurdos, pero 93 de 100 partidas con el crecimiento en rango (se pide 95). La causa es el azar de una aldea pequeña, no un fallo de reglas: con 300 personas salen 98. Informe regenerado con 100 partidas de 50 años.

**Decidido (técnico)**
- Solo la lista A entra en los datos. Las listas B (sin verificar) y C (reconstruidas) esperan a que el director decida cómo se nombra a la gente (H1.1/H1.3).

**Pendiente del director**
- Nueva pregunta menor: cómo medir el crecimiento por partida en el criterio de H1.4 (`pendientes.md`; va con la hoja de ruta).
- Nombres en Hierro I (añadido a la pregunta de nombres por época en `pendientes.md`).

**Sigue**
- Esperar la ronda 2; mientras, buscar fuentes etnográficas para el calendario.

---

## 2026-12-09 (mañana) · Continuación automática · Biblia revisada y demografía de fondo

**Hecho**
- Revisión histórica terminada: Hierro (04) y conquista romana, fuentes clásicas y pueblos. Lo más importante:
  - El centeno no es un cultivo prerromano: como mucho, una mala hierba entre la espelta.
  - El molino rotatorio es raro y local en Hierro II.
  - El foso del Medulio tiene 15 millas según Orosio y 18 según Floro.
  - Los lougeos eran astures.
  - El castillo de la estela de Bonn es *Intercatia*.
  - Se corrigen las cronologías de las campañas augusteas y de Paulo Fabio Máximo.
  - Se añade Silio Itálico.
  - Muchos pasajes de Estrabón, Plinio, Floro, Dión, Apiano y Ovidio quedan cotejados.
  - El revisor de Roma se cortó por el límite de uso de 5 horas y se reanudó al renovarse.
- Demografía de fondo en el núcleo (ADR 0007):
  - Datos con fuentes en `data/demografia.json` y sistema `DemographySystem`, con pruebas de reglas, de casos absurdos, de determinismo y de guardar y cargar.
  - Exportación JSON en `galsim` e informe HTML `docs/informes/simulacion.html`.
  - Con 20 semillas, 20 de 20 partidas quedan dentro de los rangos de la biblia.
- CI: dos avisos tratados como errores (GCC -O3 en el cargador y `fopen` en MSVC), corregidos.

**Decidido (técnico)**
- ADR 0007: demografía de fondo provisional, con la regla de parejas mínima compatible con la biblia. Las reglas definitivas de parejas, familia, residencia y crisis se deciden en H1.1.

**Pendiente del director**
- Ronda 2, y la pregunta de las crisis con el aviso del doble recuento (`pendientes.md`).
- Opcional: permitir en el entorno de la nube los dominios de textos clásicos y epigrafía que la revisión encontró bloqueados (`tareas-pc.md` §4).

**Sigue**
- Borrador de opciones de diseño de personas (H1.1) y datos de onomástica.

---

## 2026-12-09 · Continuación automática · Registro de sucesos, JSON, demografía y biblia completa

**Hecho**
- Registro de sucesos en el núcleo (`EventLog`): sucesos con día, tipo, sujeto, objeto y valor; entran en la huella del estado y en la partida guardada (formato v2); expuestos en la interfaz C. Prueba de oro recalculada e idéntica en Windows.
- Lector JSON propio (ADR 0006): estricto, con línea y columna en los errores y decimales convertidos a coma fija sin pasar por `double`. Fallo de compilación en MSVC (faltaba `<ostream>` en una prueba) corregido; CI en verde en las tres plataformas.
- Demografía: `tools/demografia.py` comprobó que la biblia daba unos 9 hijos por mujer. Se adoptó un conjunto coherente (18 años, 42/30 meses → 6,3 hijos, +0,44 % anual sin crisis) y se documentó en `sociedad-y-demografia.md`. Nuevo informe HTML con gráficas (`docs/informes/demografia.html`) y módulo reutilizable `tools/html_report.py` (base de H1.7).
- Biblia: Neolítico, Calcolítico, Bronce, paleoambiente y zonas y geología escritos por subagentes de investigación (fuentes revisadas antes de subirlas); `cronologia.md` escrita a partir de ellos; cronología del mijo armonizada entre el Bronce y el Hierro.

**Decidido (técnico)**
- ADR 0006: lector JSON propio en vez de una biblioteca externa.
- La verificación de fuentes se hará desde el terminal con `curl`, porque el WebFetch de los subagentes falla.

**Pendiente del director**
- Ronda 2 (prototipo) y nueva pregunta sobre crisis demográficas para H1.1 (`pendientes.md`).

**Más tarde, el mismo día**
- `data/epocas.json` y `data/fuentes.json`, con reglas de validación y cargador en el núcleo (`load_epochs`).
- Registro de personas (`People`) integrado en el mundo, con sucesos de nacimiento y muerte, formato de partida v3 y prueba de oro con personas (idéntica en Windows).
- Revisión histórica de 01–03, cronología, paleoambiente y zonas: aplicadas todas las correcciones; pasajes de Estrabón cotejados en la traducción de Loeb.
- Desde la nube, Dialnet, CSIC, CORE y otros cortan las descargas automáticas: lista para el PC en `docs/tareas-pc.md` §4.

**Sigue**
- Aplicar la revisión del Hierro (04) y de 05, fuentes clásicas y pueblos; preparar las opciones de diseño de H1.1 para la ronda 2.

---

## 2026-12-08 · Sesión 1 (continuación) · Determinismo, ronda 1 y trabajo autónomo

**Hecho**
- Coma fija Q32.32 (`galsim::Fixed`) con multiplicación y división de 128 bits portables; toda la lógica usa enteros o coma fija. Prueba de oro: misma huella en GCC, Clang y MSVC (CI).
- Guardar/cargar partidas: binario little-endian versionado, carga transaccional (si falla, el mundo queda como estaba) y prueba de guardar → cargar → continuar idéntico.
- Biblia histórica: Hierro castreño (sociedad y demografía; economía, dieta y calendario; arquitectura y yacimientos; guerra, creencias y comercio), conquista romana, fuentes clásicas y pueblos/onomástica.
- Entorno de nube JUEGO-CELTA con hosts académicos permitidos, para poder verificar fuentes.
- Tarea programada "Continuar proyecto Lethes" (cada 2 h) a petición del director, para seguir aunque su ordenador esté apagado.

**Decidido**
- 0004 (director, ronda 1): pilares al mismo nivel; realista por defecto con dificultad que puede suavizar el mundo y aceleración del tiempo; nombre provisional *Lethes: Terra Castrexa*; solo castellano por ahora; un jugador ahora y cooperativo como objetivo futuro.
- 0005 (técnico): determinismo estricto entre plataformas, pensando en el cooperativo por pasos sincronizados.

**Incidencias**
- Dos investigaciones (Neolítico–Bronce; paleoambiente y geología) se interrumpieron sin escribir nada; relanzadas.
- El clasificador de seguridad bloqueó crear `.claude/settings.json` con permisos amplios; no hace falta porque el modo automático ya está activo.

**Sigue**
- Integrar las investigaciones en curso, cronología y revisión histórica (H0.2).
- `data/fuentes.json`, `data/epocas.json`, registro de sucesos e informe HTML.
- Esperar la ronda 2 del director.

---

## 2026-12-08 · Sesión 1 · Arranque de la Fase 0

**Hecho**
- Estructura del repositorio y archivos de memoria: `docs/ESTADO.md`, `diario.md`, `vision.md` (copia literal de la visión), `diseno/`, `historia/`, `decisiones/` (registro + `pendientes.md`), `licencias.md`, `glosario.md`, `tareas-pc.md` y `.claude/rules/tecnico.md`.
- Subagentes del estudio en `.claude/agents/`: `revisor-historico` (busca anacronismos y certezas mal etiquetadas) e `investigador-historico`.
- Núcleo de simulación `galsim` (C++20/CMake): generador aleatorio reproducible, calendario (años a. C./d. C., estaciones), mundo con sistemas que avanzan día a día, interfaz C para Unreal, ejecutable sin gráficos y pruebas (doctest). CI en GitHub Actions para Linux (GCC, Clang + detectores) y Windows (MSVC).
- Validador de datos (`tools/validar_datos.py`): todo dato histórico debe llevar certeza y fuente.

**Decidido (técnico)**
- 0001 Núcleo propio + Unreal Engine 5.8 (última versión mayor de UE5; UE6 en acceso anticipado previsto para finales de 2027).
- 0002 Herramientas, pruebas y CI. 0003 Datos en JSON con fuentes; calendario interno.

**Sigue**
- Terminar la investigación histórica inicial y la ronda 2 de preguntas (prototipo "vida en el castro").
- Hoja de ruta con hitos y criterios medibles en `ESTADO.md`.
