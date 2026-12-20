# 0070 · Charlas con tema de Una vida (M2): cómo está hecho

- **Fecha:** 2026-12-18 · **Quién:** Antía (programación) · **Estado:** aceptada (técnica); el equilibrio, provisional hasta que Roi vea las cifras.
- **Diseño:** `docs/diseno/conversacion.md` §12–§13; frases en `docs/diseno/conversacion-frases.md` (revisión de Iria).

## Qué se ha hecho

- **Datos:** `data/charla.json` (esquema `charla`) se genera desde las frases con `tools/charla_desde_frases.py` (no se edita a mano): parámetros (`registros`), los 10 temas con sus tres respuestas y réplicas, y 51 plantillas de M2 (más `sin_tema`). Las de M2b (1k, 1l, 7h–7l, 8g, tema 10) se saltan hasta que haya sus datos. Cargador `load_talk` (`talk.hpp`, tabla `kTalkParameters` gemela de `TALK_PARAMETERS`) y reglas en `validar_datos.py` (condiciones de la lista cerrada, fuentes, 3 respuestas con una por defecto, mínimo de 6 textos, palabras de la guía §3.8 como aviso).
- **Núcleo:** todo en `LifeSystem` (`sim/src/life_talk.cpp`), que sigue sin estado en El común. Cada día lee los sucesos del día anterior (copia) y el estado de hoy (tiempo, faena que se acerca, obra de una casa con pocos brazos) y los guarda como hechos con su vigencia; sortea tema y quién lo trae con el flujo `TALK` (`talk_stream_key`) por franja; respuesta con la orden 607 `kTalkAnswer` (o la por defecto al dormir); compromisos que la agenda pone como rutina del día siguiente (`promise_in`) y se juzgan ese día. Sucesos 33 `kTalk`, 34 `kTalkAnswer`, 35 `kPromise`; causas de confianza 7–10. La confianza de las charlas la guarda la vida (`talk_trust`) y la escribe en todos los de la casa; **la asamblea aún no la suma** (pendiente, cambia votos).
- **Guardado:** sección M2 al final del bloque de la vida, solo si hay algo (huella de `charla.json`, hechos, lo sabido, compromisos, lo dicho en 7 días, confianza). Un bloque de antes carga.
- **Texto:** `talk_text.cpp` rellena los huecos, enseña las respuestas de la charla que corta («responder [n] <1-3>») y la línea de la que no corta; `sabes` lista lo sabido y los compromisos; `--pruebas` enseña tema, plantilla, texto, condición y grado.
- **Criterios:** `galsim_life_criteria --charla` (CH1–CH4, CT7–CT9, CT12–CT14).

## Lo que no está (y por qué)

- Las fuentes de §12.3 ya están (ver «Oferta», abajo). Siguen fuera M2b y las condiciones «sin dato aún» de §13.
- `charlas_que_cortan` sigue en `vida.json`; el tema 5 no corta porque en Una vida no hay propuestas.

## Huellas

- El común y todas las pruebas de oro: **no cambian**.
- Una vida: cambia a propósito (charlas con tema, sus sucesos y su sorteo). Las pruebas de M1 que fijan las charlas sin tema apagan los temas con `set_talk_enabled(false)`.

## Coste

`galsim_bench --fundacion --vida --perfil`: la vida pasa a unos 9 µs por día (130 ns por persona-día de media del castro) en M2 y a unos 15 µs (215 ns) con la oferta de §12.7, con la máquina compartida.

## Oferta de charlas (Roi, 18-12-2026; P923–P928)

Con lo medido (0,46 charlas con tema al día) la oferta no llega. Decisión de detalle, provisional, en `docs/diseno/conversacion.md` §12.7: las fuentes que faltan (9a, 4g/9c, `harvested_today`), los parientes cercanos pueden contar la obra y lo visto en un encargo, una segunda voz acotada (de «se dice» a «lo vio», con la condición `primera_vez` que marca Iria), la línea de compañía de M1 cuando no hay tema (no corta y no es charla) y `mult_casa` 1,3. Criterios: CH1 sin las líneas de compañía, CH5 0,8–3, CT7 con la ayuda (0,2–1) y CT15 nueva. Orden de medida y cifras esperadas, en §12.7.

### Cómo está hecho (Antía, 18-12-2026)

- **Embudo (paso 0):** `galsim_life_criteria --charla` enseña por fuente los hechos creados, los que alguien en su sitio podía contar y los contados (`LifeSystem::set_talk_funnel`, solo herramientas; derivado, sin huella).
- **Fuentes (P923):** `FoodSystem::harvested_today()` (casa, cultivo y r = kg / (ha × rendimiento)) y `ConstructionSystem::pile_short()` (obra que hoy no encontró carga en el montón) son derivados del día, sin guardar ni huella; la vida los lee el mismo día. La cosecha pasa a contarse el día de la siega (antes, al día siguiente) y lleva r en milésimas encima del cultivo. 9a sale de `AgendaSystem::minder_of`: un niño de 1 a `edad_trabajo` al que alguien de su casa cuida con «cuidar»; el compromiso es «cuidar» en esa franja (`promise_kind::kMind`; 9c, `kLoad`).
- **Parientes (P924):** obra y encargo visto, también de pariente con generaciones sumadas ≤ 3, con grado «se dice».
- **Compañía (P926):** sin tema ni charla sin contenido, con `p_compania` la línea de M1 al pasar (no corta, no pide nada y no cuenta en CH1 ni CH8). La charla sin contenido (tema 0) lleva ya sus palabras del banco.
- **Segunda voz (P925):** `said_` guarda por hecho la casa y el grado de cada voz (en la partida); `voces_por_hecho` 2; los textos con `"primera_vez": true` (lo genera el script desde la marca de Iria) solo salen si no lo sabía y nunca en la segunda voz, que tampoco usa los de `se_dice`. CH3 no cuenta la segunda voz como repetición.
- **Cifras finales** (20 semillas × 2 años): con tema 0,66 al día; CH1 89 %, CH3 0, CH8 34 %, CT7 0,26, CT9 0, CT14 0, CT15 0,56 y sin cortes, R2 1,65 (suelo 1,5), R1 12,7; segundas voces 201. **No cumplen:** CH5 0,72 (0,8–3), CH2 2,8 temas por semana (≥ 4) y el tema 1 al 50 % en el peor año (bajar su peso a 0,6 no lo mueve: muchas veces es el único candidato), y CH4 1,93 (2–4). Valores aplicados: `mult_casa` 1,3, `p_compania` 0,8, `p_charla` 0,8 (`vida.json`) y peso del tema 1 0,6.

### Cierre (P929–P933, 18-12-2026)

`charlas_que_cortan` 2 en `vida.json`; la segunda charla de fuera de casa solo corta si su tema es inesperado (2 de otra casa, 3, 6, 7 u 8, como CH4). Umbrales hasta M2b: CH5 ≥ 0,7, CH2 ≥ 2,5 temas por semana y el más frecuente ≤ 50 % en el peor año, CH4 ≥ 1,8. Medido (20 semillas × 2 años): CH5 0,73, CH2 2,77 y 50 % (tema 1), CH4 1,93, R2 1,65, CH1 89 %, CH8 34 %, CT7 0,26, CT15 0,56 sin cortes, R1 12,7; `--comprobar` y `--charla` cumplen. Coste (P933): la vida, 203–205 ns por persona-día en la fundación de Una vida (14 µs por día), anotado como excepción en la tabla de 0041; total del núcleo 1 630 ns en Una vida y 1 330–1 360 en El común, por debajo de 2 500.

### Arreglos de la QA 1 de M2 (Antía, 18-12-2026; `docs/qa/qa1-charlas-m2.md`, Q1–Q4, Q6–Q8, Q11, Q12)

- **El formato de la partida no cambia.** Lo que fallaba era la comprobación al cargar: `LifeSystem::load` rechazaba los compromisos `kLoad` (5) y `kMind` (6) y pedía 51 y 31 bytes por hecho y por cosa sabida cuando `save` escribe 47 y 27 (fallaba en cuanto 4 × hechos superaba lo que queda detrás). Ahora el límite es `promise_kind::kLast` (un tipo nuevo lo mueve) y los tamaños son constantes junto a `save` (`kFactBytes`…). Las partidas guardadas antes cargan igual; las que se rechazaban ahora cargan.
- **Por qué no lo vieron las pruebas:** la de §12.3 guardaba una sola vez, al final, un día sin compromisos de M2 y con la lista de hechos corta. La nueva (`test_talk.cpp`) dice que sí a todo durante 300 días y guarda y carga cada día; `test_text_game.cpp` juega las dos reproducciones de Uxía; `test_robustness.cpp` corrompe ya un bloque con hechos, cosas sabidas y compromisos.
- **Q4, regla del núcleo** (`speaker_weight`): un hecho de persona (catarro, cama, hambre, agotamiento, nacimiento, unión, muerte, contagio, habilidad, encargos, «no ayuda») cuyo `about` u `other` es la persona llevada no se cuenta salvo como «contigo»; y la enfermedad, el hambre o el chisme de su casa no se lo cuenta otra casa. En el texto, su casa es «los de tu casa» / «tu casa» (o «los de casa» / «nuestra casa» si habla alguien de ella). Solo cambia Una vida: las huellas de oro no cambian.
- **Q3:** `talk_fill` rellena `{nino}` (el niño del hecho) y `{a_zona}` («al monte»: el núcleo no sabe adónde iría quien cuida); `{fiesta}`, `{propuesta}` y `{razon}` tienen palabras llanas porque 5a–5c, 7a y 7d aún no tienen fuente que cree hechos (no salen). Ningún hueco llega al jugador: una prueba rellena las 3 684 frases del banco y falla con cualquier `{…}`.
- **Q12:** `{tarea}` con la tabla de Iria (`conversacion.md` §12.9, por mes); fuera de la tabla, «la faena» (que la plantilla no salga queda para P955). `{oficio}` con verbo conjugado.
- **Efecto medido** (20 semillas × 2 años): CH2 pasa de 2,77 temas por semana y 50 % a 2,74 y **51 %** (tema 1) en el peor año, y CH4 de 1,93 a 1,89: quitar las noticias propias deja más tiempo. Se espera que la velada de P949 lo devuelva.

### El ritmo de Una vida (Antía, 18-12-2026; `conversacion.md` §12.9, P947–P956, Q15)

- **Medir (P947):** `galsim_life_criteria --charla` cuenta CH12 (días sin nada que decidir por semana, media y verano VI–VIII e invierno XII–II por separado, con la definición de la QA: charla con tema, cualquier acercamiento que no sea charla, corte del cuerpo, la casa, el temporal, la asamblea o un conflicto; `life_cuts` con el comienzo del día de un observador, como el pase principal), CH12b (sin el tiempo ni «¿cómo estás?», sin juzgar) y CT16–CT21. `--sin-ritmo` apaga P948 y P949 para medir el antes. CH8 no cuenta la velada; CH9 no cuenta la velada ni el corte de P948.
- **P948:** en el bucle de cortes, una charla de su casa de tema 2 o 3 corta, una al día, fuera de `charlas_que_cortan`, salvo que el hecho ya cortara como suceso de la casa (nacimiento, muerte, fiebre o mal de pecho de alguien de su casa). `TalkLine::house_cut`.
- **P949:** al final de `draw_approaches`, si el día no trae nada (`day_has_something`: lo de CH12 que el núcleo sabe a esa hora; no ve el hambre ni el empapado del cuerpo, que lee el texto, ni los conflictos, que corren después), la velada en casa: alguien de su casa en casa esa franja, de 12 años o más, que no se le acercó hoy ni charló en `charla_dias_misma_persona` días (CH6, CH7), cuenta un hecho vivo de otra casa que no sabe ni le han dicho (temas 2, 3, 4, 6 y 8), con grado «se dice», flujo `TALK` propósito 8; corta. La línea de compañía de esa velada cede su sitio. Sin candidato, nada. Como «si no cumple» 1 de §12.9, también la obra y lo visto en un encargo de su casa, con «lo vio». `TalkLine::evening`; `--pruebas` lo marca «velada (día vacío)».
- **Q15:** lo que llega al empezar una franja (la charla, la ayuda) sale de donde estaba al empezarla. La orden 600 que el texto da mientras vive esa franja (`hacer`, `ir`, `descansar`, `dormir` de día) lleva `order_kind::kPersonSlotInSlot` en p3; la vida lee las órdenes de hoy y, para esa franja, toma el plan de antes (rutina o compromiso si caben, si no el esperado). Las decisiones tomadas antes de la franja (`hasta-que-acabe`) sí la mueven, como en M1. La agenda acepta la marca y rechaza cualquier otro bit.
- **P950–P955:** `promise_for` (qué compromiso deja una respuesta; P951: con su casa solo en el tema 9) y `promise_leaves` (la tarea que deja, del plan esperado de hoy en esa franja: actividad o lugar distintos) son la única definición del núcleo, el texto y los criterios. Reproche de su casa con motivo si la franja era un compromiso con otra casa (`other` del hecho 7e); ninguno si era con la suya. Gracias como compañía `chat_code::kThanks`, sorteada una vez por compromiso (0,5) y leída del registro, sin estado. Chisme de oficio: `gossip_` (día, persona, habilidad) al final del bloque de la vida, solo si hay (un bloque de antes carga), `dias_chisme_persona` 30 en `charla.json`. Reproche de tarea: un hecho por racha (sigue el de ayer o el ya dicho en 7 días) y solo hasta 6 días después. Lo no respondido ya era «no» suave en el núcleo (CT20 = 0); en el texto, `responder <1-3>` sin número solo vale para la charla de la franja en curso (la de Q14 salía de responder a una de antes dicha al pasar).
- **Frases:** §14 del banco (`velada_entrada`, `aviso_dejaras`, `reproche_motivo`, `cumplido`, `gracias`) → `"ritmo"` de `charla.json` por el generador; cargador y validador las comprueban. «… era nuestra» solo con una faena femenina (concordancia; aviso a Iria).
- **Cifras** (release, 20 semillas × 2 años; «antes» = rama de partida 3353dfb; «sin ritmo» = `--sin-ritmo`, P950–P955 dentro y P948–P949 fuera):

  | Criterio | Antes | Sin ritmo | Después | Umbral |
  |---|---|---|---|---|
  | CH2 temas/semana · más frecuente | 2,74 · 51 % | 2,61 · 52 % | 2,69 · **43 %** | ≥ 2,5 · ≤ 50 % |
  | CH4 inesperados/semana | 1,89 | 1,59 | **1,60** | ≥ 1,8 |
  | CH5 (`--comprobar`) | 0,72 | — | 0,76 | ≥ 0,7 |
  | CH12 días vacíos/semana (verano · invierno) | — | 2,48 (3,22 · 2,69) | **2,32 (2,99 · 2,63)** | ≤ 2,0 (≤ 2,5) |
  | CH12b sin tiempo ni «¿cómo estás?» | — | 3,01 | 2,86 | se enseña |
  | CT16 tareas dejadas sin aviso | — | — | **27 de 619** compromisos (401 avisados) | 0 |
  | CT17 · CT18 · CT19 · CT20 · CT21 | — | — | 0 · 100 % de 613 (99 gracias, ninguna de más) · 0 · 0 · 0,027 al día | |
  | R2 (`--comprobar`) | 1,65 | — | 1,56 | ≥ 1,5 |

  La velada sale en el 7 % de los días vacíos: casi siempre hay alguien de su casa en casa, pero la mitad lo quitan CH6/P585 y solo uno de cada cinco días con hablante queda un hecho de otra casa que no sepa; falta materia, no hablantes. CH4 baja por diseño: el reproche por racha (P955, líneas 7e de 714 a 247) y el chisme cada 30 días (P953, 8a de 734 a 488). CT16: el aviso se calcula con el plan esperado de hoy y la tarea dejada con el de mañana (sobre todo obras que cambian de día). P948 corta 0,023 veces al día. CH1 89,9 %, CH3 0, CT7 0,26, CT9 0, CT14 0, CT15 0,51; CH6, CH7, CH9 y CH10 siguen en 0. **Obra (tema 4):** el 7 % de las charlas con tema; se pierde entre creado y contable (obra_tarea_hecha 1 879 → 771 → 471 contados; obra_sin_material 2 009 → 394 → 141), porque solo la cuenta su casa o un pariente cercano en su sitio.
- **Coste:** la vida, 204,7–205,2 ns por persona-día antes y 205,2–206,3 después (mejor de 5 y 4 pases intercalados, con otra compilación en la máquina); +1 a 2 ns, dentro de ±5. Las huellas de oro no cambian (ctest debug 10/10).

### Tras §12.10 (Antía, 18-12-2026; P957–P961)

- **P961:** `Promise::warned` guarda al aceptar la tarea que nombró el aviso (`promise_leaves` en ese momento; `agenda_code::kNone` si no hubo aviso) y va en el suceso 35 (`kPromise`, bits 24–31, `promise_warned_of`). El reproche 7e de su casa por una franja de compromiso cumplido con otra casa solo sale si hubo aviso y la tarea dejada es la avisada; si no, ni reproche ni coste. Una franja dejada sin compromiso (orden 600 propia) se riñe como antes. CT16 mide ahora los 7e por una franja de compromiso sin aviso guardado.
- **P957:** quien trabajó en una obra del castro el día de una tarea acabada o de un montón vacío (`ConstructionSystem::today()`, mismas franjas que `task_of`) y no es de su casa queda como testigo de ese hecho (`witnesses_`: día, clave del hecho, persona; se guarda mientras dura la vigencia del tema 4, hasta 256). Ese testigo puede contarlo de día y en la velada, con «lo vio» (`TalkLine::helped`) y solo con las frases de Iria (condición `echo_una_mano`, la 81 de `kTalkConditions` y de su gemela del validador). Si lo cuenta un día después, el texto cambia «Hoy» por «Ayer» o «El otro día», y la velada empieza por `velada_obra` («Hoy he estado en la obra de {los_de}.», nueva clave de `"ritmo"`), salvo si la frase ya dice que fue a echar una mano. Coste: una pasada por las asignaciones del día; el registro solo se lee si alguien trabajó en la obra de otra casa.
- **P958:** la velada ya no mira `charla_dias_misma_persona`, y CH7 no la cuenta (el núcleo la sigue apuntando como charla reciente para el día).
- **Partida guardada:** detrás de la sección de los chismes (que ahora se escribe, aunque esté vacía, si hay algo nuevo detrás), una sección con el aviso de cada compromiso y los testigos, solo si hay algo. Un bloque de antes carga (prueba en `test_robustness.cpp` con la semilla 20, que tiene testigo el día 52: mutaciones en esa sección y el bloque recortado). En 40 semillas × 2 años, solo 8 tienen algún testigo (13, 17, 20, 24, 25, 26, 33 y 35).
- **Cifras** (release, 20 semillas × 2 años; «antes» = 79e4711; entre corchetes, 40 semillas):

  | Criterio | Antes | Después | Umbral |
  |---|---|---|---|
  | CH2 temas/semana · más frecuente | 2,69 · 43 % [2,70 · 55 %] | 2,70 · 41 % [2,71 · 53 %] | ≥ 2,5 · ≤ 50 % |
  | CH4 inesperados/semana | 1,60 [1,64] | 1,57 [1,60] | ≥ 1,5 (P960) |
  | CH5 (`--comprobar`) | 0,76 | 0,80 | ≥ 0,7 |
  | CH7 (sin la velada) | 0 | 0 | 0 |
  | CH12 días vacíos/semana (verano · invierno) | 2,32 (2,99 · 2,63) [2,28 (2,84 · 2,69)] | **2,10 (2,82 · 2,50)** [2,12 (2,73 · 2,60)] | ≤ 2,2 (≤ 2,8) hasta M2b (P959) |
  | CT16 | 27 tareas dejadas sin aviso | 0 reproches sin aviso guardado | 0 |
  | 7e dichos | 247 | 107 | |
  | CT21 veladas/día (de los días vacíos) | 0,027 (7 %) | 0,073 (20 %) | ≤ 0,45 |
  | R2 (`--comprobar`) | 1,56 | 1,59 | ≥ 1,5 |

  CT17–CT20 siguen a 0 y CT18 al 100 %; CH1 90,1 %, CH3 0, CT7 0,26, CT9 0, CT14 0. **La velada** sale en el 20 % de los días vacíos (P958) y es la que baja CH12; cuenta sobre todo obra (666 de unas 1 070 veladas). **P957 casi no da nada:** 4 líneas de día y 3 en la velada en 40 años de partida. En el núcleo las cabañas las hace su propia casa: en 4 semillas × 300 días, de 3 713 franjas de obra ninguna fue de alguien de otra casa salvo la persona llevada (que no se cuenta a sí misma). La ayuda a la cabaña de un pariente sin techo existe en la construcción, pero apenas coincide con una tarea acabada. Embudo: obra_tarea_hecha 1 879 / 733 / 721 contados (antes 771 / 471; lo que sube son las veladas), obra_sin_material 2 008 / 396 / 174 (antes 394 / 141). **P961 quita más reproches de lo que se esperaba:** de las 345 franjas dejadas con aviso, en 191 la tarea dejada no es la avisada (el aviso se calcula con el plan de hoy y la franja es mañana), y ahí no hay reproche; de ahí que los 7e bajen de 247 a 107. CH12 a 20 semillas pasa en verano del tope de P959 por 0,02 (2,82); a 40 semillas queda en 2,73.
- **Coste:** la vida, 209,7 ns por persona-día antes y 209,3 después (mejor de 6 pases intercalados; medianas 210,6 y 213,0). Las huellas de oro no cambian.

### Tras §12.11 (Antía, 18-12-2026; P966, P967 y la lengua de Iria)

- **P966:** al empezar el día del compromiso, con el plan que la agenda acaba de hacer, `LifeSystem::rewarn_promises` mira para cada compromiso de hoy qué tarea de su casa deja ahora (`promise_leaves`, la misma definición que el aviso de la respuesta). Si no es la avisada, el compromiso guarda la nueva y queda el suceso 35 con el estado nuevo 5 (`promise_state::kRewarned`, la tarea en los bits 24–31). Si la franja ya no tiene tarea de su casa, el aviso se quita sin línea. `life_cuts` corta el alba una vez al día (`cut_code::kPromiseTask`, 12) y `day_has_something` lo cuenta como algo que decidir (CH12). El texto pone la línea al alba (`TextGame::dawn_lines`, frases `aviso_alba` del banco §14, `{la}` es el pronombre de la tarea). P961 no cambia: el reproche lee el aviso del suceso de cierre, que ya lleva la tarea corregida. No hay estado nuevo ni cambia la partida guardada: el aviso ya se guardaba, y la línea y el corte salen del registro.
- **P967:** CH2 enseña el más frecuente de cada año de partida (más de 50 charlas): percentil 90 (≤ 50 %) y el peor (≤ 58 %), con su semilla, el año y si hubo lluvia en la siega (`kWeather` E) o temporal (T), hasta M2b.
- **Lengua (Iria, tablón 18-12-2026):** (a) una frase con «Hoy» y «he/hemos + participio» lleva su pareja en indefinido (`"despues"`, «Ayer dejamos listo…»; el texto dice «El otro día» desde dos días); sin pareja sería `"solo_hoy"` y no se elige contada más tarde. Lo comprueban el generador y el validador; las cinco del banco tienen pareja (1c.7, 1d.4, 1e.4, 3c.8 y 4a.5), escritas por mí y pendientes de Iria. (b) En 4a, las frases en primera persona llevan `de_la_casa` y las tres de Iria en tercera persona, `ajena` y `ajena_de_oidas` (condiciones 82–84; la de oídas no sale en la velada, que ya dice «Se dice…»). La cosecha ya iba bien: `template_for` elige 1d o 1e según la casa de quien habla.
- **Arreglos vistos al jugar el texto:** «lo de el brezo» → «lo del brezo» (contracción general de «de el») y «el acarreo no se hace sola»: el reproche 1 de `reproche_motivo` solo con tarea femenina, como el 2.
- **Cifras** (release, 40 semillas × 2 años, P962; «antes» = main 64a4883):

  | Criterio | Antes | Después | Umbral |
  |---|---|---|---|
  | CH2 temas/semana · más frecuente de un año | 2,71 · peor 53 % | 2,73 · p90 38,6 %, peor 53,0 % (semilla 23, año 2, sin lluvia en la siega ni temporal) | ≥ 2,5 · p90 ≤ 50 %, peor ≤ 58 % (P967) |
  | CH4 inesperados/semana | 1,60 | 1,66 | ≥ 1,5 (P960) |
  | CH5 (`--comprobar`, 20 semillas) | 0,80 | 0,80 | ≥ 0,7 |
  | CH12 días vacíos/semana (verano · invierno) | 2,12 (2,73 · 2,60) | 2,08 (2,68 · 2,56) | ≤ 2,2 (≤ 2,8) hasta M2b |
  | CT16 | 0 | 0 | 0 |
  | CT21 veladas/día | 0,054 | 0,050 | ≤ 0,45 |
  | CT22 tarea dejada = avisada | 303 de 736 (41 %) | 788 de 788 (100 %) | ≥ 95 % |
  | CT23 cambios sin línea del alba | todos (no había línea) | 0 de 491 | 0 |
  | Correcciones del alba · avisos quitados sin línea | — | 491 · 113 (cortes del alba en 490 días) | |
  | 7e dichos | 208 | 507 | |
  | R2 (`--comprobar`, 20 semillas) | 1,59 | 1,59 | ≥ 1,5 |

  Las estimaciones de Roi (7e 180–230, ≈ 190 correcciones) estaban hechas sobre 20 semillas: sus «hoy» (107 reproches, 345 franjas, 191 con otra tarea) son las cifras de 20 semillas. Con 20 semillas salen 241 7e y 215 correcciones, y con 40, el doble. CT22 da el 100 % y no el 95 %: la agenda no cambia el plan de la persona llevada después de que la vida lo lea. CT12 sigue sin juzgar, con las mismas siete condiciones de antes.
- **Coste:** la vida, mediana de 5 pases intercalados de 10 años: 206,1 ns por persona-día antes y 201,3 después (otra tanda: 195,5 y 194,4; la diferencia es ruido de la máquina, no sube; tope de P966: +5 ns). Es una comparación por compromiso que vence hoy. Las huellas de oro no cambian.

## CT24 y las frases de Iria de §12.11 (Antía, 18-12-2026; rama `claude/pequenas-1812`)

- **Frases (§12.11, revisión de Iria):** `charla.json` regenerado (52 plantillas); las condiciones nuevas (`de_la_casa`, `ajena`, `ajena_de_oidas`, pareja `despues`) ya las entendía el núcleo. `validar_datos.py` y ctest pasan.
- **CT24 (P969):** en `galsim_life_criteria --charla`, ≤ 1 reproche 7e por persona llevada y semana y media ≤ 8 por partida y año. Con 40 semillas × 2 años: 507 7e, media **6,34** por partida y año (cumple), pero **36 semanas** de una persona llevada con más de uno (la peor, 3): **no cumple** el tope semanal. Según P969, se espaciaría por persona y semana; no está hecho (encargo solo del criterio): lo decide Roi.


## CT24: el 7e espaciado por persona y semana (Antía, 18-12-2026; rama `claude/ct24-espaciar`; P969)

- **Qué:** en `draw_talk` (`life_talk.cpp`), si en los últimos 7 días (`kNeglectedSpacingDays`, hoy incluido) ya se le dijo a la persona llevada un 7e (suceso 33 `kTalk` sobre ella con la plantilla `tarea_dejada`), ningún hecho de tarea dejada entra en el sorteo. Sin estado nuevo: se lee del registro, como las demás frecuencias de Una vida. Dos 7e quedan siempre a 7 días o más, así que nunca hay dos en una misma semana.
- **El reproche que no sale no se pierde de cualquier manera:** el hecho sigue vivo y espera, sin coste (el único coste de un 7e es la respuesta 3, −2, y sin decirlo no hay respuesta). Si al acabar la semana aún se puede contar (P955: hasta 6 días, «el otro día»), puede salir; mientras, P955 sigue juntando la racha en él. Si caduca, se queda sin decir y sin coste. Elegido frente a «no se dice pero cuesta igual»: cobrar una riña que el jugador no ha oído es lo mismo que P961 quiso evitar.
- **P961 y P966 siguen igual:** el hecho solo nace por la tarea avisada (o corregida al alba); el espaciado solo filtra cuándo se dice.
- **Cifras (`galsim_life_criteria --semillas 40 --anios 2 --charla`; R2 sin `--charla`):**

  | Criterio | Antes | Después | Umbral |
  |---|---|---|---|
  | CT24 semanas con más de un 7e (la peor) | 36 (3) | **0 (1)** | ≤ 1 |
  | CT24 media por partida y año | 6,34 | 5,67 | ≤ 8 |
  | 7e dichos | 507 | 454 | |
  | CT16 | 0 | 0 | 0 |
  | CT22 | 100 % (788) | 100 % (791) | ≥ 95 % |
  | CT23 | 0 de 491 | 0 de 491 | 0 |
  | CH4 | 1,66 | 1,65 | 1,5–4 |
  | CH12 media (verano, invierno) | 2,08 (2,68; 2,56) | 2,09 (2,68; 2,56) | ≤ 2,2 (≤ 2,8) |
  | R2 | 1,60 | 1,60 | ≥ 1,5 |

  Salen 53 7e menos: los retenidos que caducaron antes de poder decirse, más el cambio del sorteo. CH4 y CH12 se mueven una centésima (ruido de un sorteo distinto).
- **Coste:** `galsim_bench --fundacion --vida --perfil`, dos pases intercalados: la vida 209,6 y 210,5 ns por persona-día antes, 207,7 y 209,3 después (dentro de ±5 ns; la lectura del registro solo se hace si hay algún 7e pendiente). Las huellas de oro no cambian.

## Fallos de la QA 2 de M2 (Antía, 19-12-2026; rama `claude/m2-qa2-fallos`; `conversacion.md` §12.13, «Fallos para Antía» 1–6)

- **Q2-1:** `sabes` lista también los compromisos de hoy cuya franja no ha acabado («hoy por la tarde»). La copia del día ya los ha cerrado; salen del mundo de antes de hoy (`life_`), solo los de franja ≥ la que se vive.
- **Q2-3:** condición nueva `de_tu_casa` (quien habla es de tu casa; lista cerrada del núcleo, el validador y `charla_desde_frases.py` con la nota «quien habla es de tu casa»). `LifeSystem::answer_open`: en el tema 1, con alguien de tu casa, la respuesta 1 solo existe si el banco tiene un texto con esa condición; si no, el texto no la enseña, `responder` la rechaza («Esa respuesta no está») y el núcleo la toma como no dada. Con las frases de Iria (`conversacion-frases.md`, tema 1, 19-12-2026) ya sale: «¿Y nosotros? ¿Llegaremos a la siega?» con sus tres réplicas propias (las reservas de la casa de quien habla, que es la tuya). En `charla.json` van detrás de las de siempre con las mismas condiciones y el texto toma **la última** que se cumple cuando habla tu casa (`TextGame::talk_reply`); así no hace falta una condición doble.
- **Q2-5 a:** quien no es de tu casa no te cuenta ningún hecho de tu casa, en ningún tema (antes, solo temas 2 y 8).
- **Q2-5 b:** la visita guarda a quién va (`Promise::visit`: la persona del hecho; tras una muerte, el otro progenitor de un hijo, un hijo, la madre o el padre, el primero vivo en el castro) y cómo se dijo (`visit_words`: «ir a verlo/la», «pasar por su casa», «ir a verlos»). Se cumple solo si esa franja está en el mismo lugar del castro que la persona visitada (o alguien de su casa, si se dijo para la casa), nunca en casa (ni la suya ni la ajena: la agenda no sabe llevarla a otra casa) y nunca con alguien de su casa. Fuera del castro, rota; si no, **en balde** (sin coste). Parte nueva al final del bloque de la vida, solo si hay alguna visita (uno de antes carga; caso nuevo en `test_robustness.cpp`). `--pruebas` enseña el sujeto del hecho («de Comea [10], casa de Toutonus [30]»).
- **Q2-7:** las líneas de compañía que citan una frase no llevan punto tras las comillas (también en el resumen de la franja).
- **Q2-11:** «ir a verla» / «ir a verlo» con el sexo de quien se visita.
- **CH12 (P974):** sin `approach_code::kFood`; CH12c (sin juzgar) para quien pasa en casa 2 de cada 3 franjas; y se enseña el CH12 de antes (con la petición de comida) para comparar.
- **Cifras (`galsim_life_criteria --semillas 40 --anios 2 --charla`; R2 de `--semillas 20 --anios 2 --comprobar`):**

  | Criterio | Antes (main) | Después | Umbral |
  |---|---|---|---|
  | CH12 media (verano; invierno) | 2,09 (2,68; 2,56) | **2,20 (2,81; 2,64)** | ≤ 2,2 (≤ 2,8) |
  | CH12 contando la petición de comida | — | 2,09 (2,69; 2,56) | sin juzgar |
  | CH12c, en casa ≥ 2/3 (17 de 45 llevadas) | — | 2,61 (3,30; 3,10) | sin juzgar |
  | Visitas cumplidas / en balde / rotas | ≈ 309 / 0 / 0 | **1 / 313 / 0** | |
  | CT7 compromisos cumplidos | 100 % de 1 293 | 100 % de 984 | ≥ 90 % |
  | CT16 | 0 | 0 | 0 |
  | CT18 cumplidos con su línea (gracias) | 1 292 (206) | 983 (146) | 100 % |
  | CT22 | 100 % (791) | 100 % (791) | ≥ 95 % |
  | CT23 | 0 de 491 | 0 de 487 | 0 |
  | CT24 media; semanas con más de un 7e | 5,67; 0 | 5,65; 0 | ≤ 8; ≤ 1 |
  | R2 | 1,59 | 1,59 | ≥ 1,5 |

  Todo el cambio de CH12 es la petición de comida (contándola, sale lo de antes): el verano pasa el tope de M2b por 0,01 y `--charla --comprobar` da NO CUMPLE. Según P974 se juzga tras P971–P973; si no llega, vale hasta M2b con esta cifra. Las visitas casi nunca se cumplen: la agenda no lleva a nadie a casa ajena, así que «Iré a verla» ya no da un «Has cumplido» falso, pero tampoco uno verdadero: es lo que P971 tiene que resolver (estar con la persona esa franja).
- **Cierre (Antía, 19-12-2026, misma rama):** `origin/main` metido con merge dos veces (el monte, la despensa, E1c y lo que entró mientras; chocaron el tablón y, la segunda vez, el final de `test_text_game.cpp`: se quedan las dos pruebas). `charla.json` regenerado: main traía en el banco las frases de Iria de §12.13 sin regenerar (los textos de 4d–4f con `de_la_casa`, `ajena` y `ajena_de_oidas`, dos de fiebre) y faltaba la respuesta de Q2-3. Cifras tras el merge, 40 semillas × 2 años: CH12 **2,20 (verano 2,81; invierno 2,64)**, contando la petición de comida 2,09 (2,69; 2,56); CH12c 2,61 (3,30; 3,10; 17 de 45 llevadas); visitas 1 cumplida, 313 en balde; CT7 100 % de 985; CT16 0; CT17 0; CT18 100 % de 984 (gracias 145); CT22 100 % (792); CT23 0 de 488; CT24 5,66; R2 1,59 (`--comprobar`, 20 × 2). El verano de CH12 queda 0,01 por encima del tope de M2b: **conocido hasta P971–P973** (P974), sin tocar `p_charla` ni la compañía. Las visitas no se cumplen hasta que la agenda sepa llevar a alguien a otra casa (P971, Roi).

## Las visitas y P971–P978 (Antía, 19-12-2026; rama `claude/vida-visitas`; `conversacion.md` §12.13–§12.14)

- **La visita (P1046–P1050):** el compromiso de visita es `reunirse` en `casa` en la velada (`promise_for`), y la agenda lo pone como cualquier compromiso. La vida lee esa velada como la casa de la visitada: `LifeSystem::visit_for` da el estado (cumplida si sigue con `reunirse` en casa y la visitada está en casa o en cama, o, dicho para la casa, alguien de ella de `edad_trabajo`; **en balde**, estado nuevo 6 `promise_state::kInVain`, sin coste, si fue y no la encontró; rota si cambió la franja o está fuera; anulada si no podía) y `visit_today()` (derivado, sin guardar: quién la recibe y quién hay). Las charlas de esa velada salen de esa casa (sin la noticia que la llevó allí), los abordajes de su casa en la velada caen, no hay velada del día vacío (P949) y la velada corta el tiempo (`cut_code::kVisit` 15). En balde con alguien más de esa casa, se sienta con ellos; sin nadie, vuelve a la suya.
- **Lo que deja (P1049):** +2 de confianza con la casa visitada; las gracias esa misma velada, línea de compañía nueva `chat_code::kVisitThanks` (12), que no corta ni pregunta y no cuenta en CH6, CH7 ni CH10; ninguna gracia de P952 en los 7 días siguientes por una visita.
- **La obra de otra casa (P1051):** `ConstructionSystem::set_life`; la llevada con un compromiso de obra con otra casa toma primero una tarea de una obra de esa casa (`LifeSystem::promised_work_house`). Cumplido solo si `task_of` es de esa casa; si no había tarea posible, en balde. Sin cambios fuera de Una vida (K1–K11 no se tocan).
- **P971:** el compromiso es con la casa del hecho (`Promise::with`, la visitada o la casa de la obra), y `Promise::told` guarda quién lo contó (sección nueva al final del bloque de la vida, solo si hay; bits 32–63 del suceso 35, `promise_told_of`). P951 pasa a mirar la casa del compromiso: lo que su casa cuenta de otra casa (la velada) sí promete con esa casa. La casa de una muerte es la de alguien cercano vivo en el castro (`visit_target`), no la del muerto. Las respuestas en tercera persona, `Mañana iré a veros` y las de su casa (P973) van en `charla.json` con `ajena`, `de_la_casa` y `de_tu_casa`; el texto elige el grupo según quién habla.
- **P972:** la misma casa pide comida una vez cada `comida_dias_misma_casa` (14, `vida.json`) y, antes, solo una vez más por debajo de `aviso_comida_dias_ultimo` (`LifeSystem::food_request`, leído del registro). Respuestas con la orden 607 y `p2 = 1`: «Lo hablaré en casa» (lo sabe, confianza +1 con esa casa), «Nosotros también vamos justos» (−1 si su casa tiene de sobra), callar (no suave). CH12 vuelve a contarla.
- **P973:** la velada cuenta de su casa solo 4a, 4g (quien trabajó en la obra ese día y ella no; los testigos de P957 apuntan ahora también a los de su casa) y 6 (quien fue), con la entrada `velada_casa_obra`.
- **P975–P978 (texto):** «(dejarás…)» solo en la lista; la línea del alba de todo compromiso con tarea de su casa y su pista (`aviso_alba_p976`, `aviso_alba_cambio`, `pista_alba`); lo que cuenta la velada queda en `sabes`; dos vivos con el mismo nombre: parentesco, filiación, casa o edad (`said_name`).
- **Frases:** las de Iria de §15 y §17 del banco pasan a §14 (claves nuevas en `RHYTHM_KEYS`, con tamaño fijo las que se leen por posición; el cargador y el validador lo comprueban).
- **Cifras** (`galsim_life_criteria --semillas 40 --anios 2 --charla`; R2 y CH5 de `--semillas 20 --anios 2 --comprobar`):

  | Criterio | Antes | Después | Umbral |
  |---|---|---|---|
  | CH12 media (verano; invierno) | 2,20 (2,81; 2,64) | **2,15 (2,75; 2,59)** | ≤ 2,2 (≤ 2,8), P1052 |
  | CH12 sin la petición de comida | 2,20 | 2,17 (2,78; 2,60) | sin juzgar |
  | CH12c | 2,61 (3,30; 3,10) | 2,57 (3,25; 3,08) | sin juzgar |
  | CT27 visitas cumplidas / en balde / rotas | 1 / 313 / 0 | **431 / 1 / 0** (99,8 %; 0,10 por semana; tema 2: 358, tema 3: 74) | ≥ 70 %; rotas ≤ 10 % |
  | CT28, CT29, CT30 | — | 0; 100 % de 431 y 0; 0 y 0 | 0; 100 %; 0 |
  | CT31 obra de otra casa | — | 226 cumplidas (0 en otra obra), 41 en balde sin coste | 0 |
  | CT25 compromisos de la velada con quien habla | — | 0 de 153 | 0 |
  | CT26 | — | 0 de 166 peticiones (81 respondidas) | 0 |
  | CH4 | 1,65 | 1,69 | ≥ 1,5 |
  | CT7 | 100 % de 985 | 100 % de 1 490 (en balde cuenta como no rota) | ≥ 90 % |
  | CT17, CT16, CT23 | 0 | 0 | 0 |
  | CT18 | 100 % de 984 | 100 % de 1 448 | 100 % |
  | CT22 | 100 % (792) | 100 % (977) | ≥ 95 % |
  | CT24 media | 5,66 | 6,92 | ≤ 8 |
  | R2 · CH5 | 1,59 · 0,79 | 1,57 · 0,77 | ≥ 1,5 · ≥ 0,7 |
  | Peticiones de comida al día | 0,028 | 0,005 | |

  Las visitas casi siempre se cumplen: en la velada casi todo el mundo está en su casa. El caso en balde sale el día de una asamblea (la casa está donde se juntan las casas) y lo enseña el guion `visita.txt`.
- **Coste:** `galsim_bench --fundacion --perfil --vida`, tres pases intercalados: la vida 213,4 / 215,5 / 208,5 ns por persona-día antes y 220,7 / 211,7 / 209,8 después (mejor 208,5 → 209,8: dentro de ±5 ns). Las huellas de oro de El común y la de `un_ano.txt` no cambian; las de Una vida, sí (promesas, testigos y sucesos nuevos).
- **Remate tras §12.15 y el banco §18 (Antía, 19-12-2026, misma rama):**
  - **P1142:** la estimación de §12.14 (en balde el 10–25 %) queda corregida: en balde < 1 % mientras no haya visitas entre casas ni guardias de noche; no se fuerza ninguna ausencia y CT27 sigue igual.
  - **P1147:** `promise_leaves` no da `reunirse` ni `descansar` como tarea dejada: sin «(dejarás …)», línea del alba, pista, corte de P966 ni reproche por ellas.
  - **P1148:** tras una visita, el reproche de su casa no usa la 3 de `reproche_motivo`; la 1 o la 2, o el reproche sin motivo (el texto lee del registro si el compromiso cumplido de esa franja fue una visita).
  - **Frases (Iria, §18):** `charla.json` regenerado con las siete frases de `{falta}`, `motivo_obra` 1 «no hay {material}», P1145 («Veré qué podemos hacer.» también en el script) y las réplicas del tema 4 por papel («Estamos con…»/«Están con…», las de la casa ajena detrás, elegidas con el mismo papel que la pregunta). Clave nueva `cumplido_visita` (tamaño fijo 2: generador, cargador y validador). `cuidar` se nombra «el cuidado de la enferma/del enfermo», «de los pequeños» o «de la casa». El material hasta su paréntesis; «está en la fiesta» solo un día de fiesta y con su nombre; «a otra casa» si no se sabe; la réplica a la comida con `said_name`; minúscula tras «…que…» de la velada salvo nombre propio (Iria; el encargo decía mayúscula: sigo el banco); «tu madre»/«tu padre» sin el nombre.

## QA 3 de las visitas (Antía, 20-12-2026; rama `claude/vida-qa3-m2b`; `conversacion.md` §12.16, P1164–P1177)

- **Q3-4 / P1174:** responder con un compromiso también apunta el hecho en lo que sabes (antes solo lo apuntaban «Lo hablaré en casa» y similares: la fiebre de Condisa no salía porque «Mañana iré a verla» no llamaba a `knows`); «Cuando pueda, iré.» también lo apunta. La clave de la fiebre ya iba por persona y día. `sabes` junta por lo que dice (una línea por hecho, la más reciente) y el tiempo, la bellota y la faena van sin nombre («Lo que se dice del tiempo»).
- **P1164:** una sola comprobación, `LifeSystem::dawn_vain` (estado del alba: calentura, mal de pecho, herida en cama; la obra de esa casa sin tarea posible por el calendario o acabada, `work_possible` sobre `ConstructionSystem::workable`), cierra el compromiso **en balde** al alba (suceso `kPromise` estado 6 con `0x80 | 0x40 | motivo` en los bits 24–31, `promise_vain_why`, `promise_vain_at_dawn`). Si se tuerce después del alba, en balde con motivo y línea de noche. La obra de otra casa que el núcleo antes anulaba pasa a en balde con la línea de P1051. Anulado sin línea solo queda si la persona ya no está.
- **P1165:** `answer_open(mundo, línea, respuesta)` no ofrece «Mañana iré a echarles una mano» sin obra trabajable mañana. Además (fuera de la letra de P1165, misma regla de fondo): no se ofrece una promesa cuya tarea la agenda no le dejaría hacer por su cuerpo o su edad (`check_slot` con `kStrength`, `kNearHome` o `kAge`: embarazo avanzado, recién parida); eran los 8 «anulados» que quedaban.
- **P1166–P1167:** el texto para el tiempo **antes de salir** («Ya es la velada: toca ir…», con su pista); `seguir` sale y enseña la llegada y las gracias; `hacer`/`descansar`/`dormir` en ese corte se envían sin `kPersonSlotInSlot` (no llegó a salir: visita rota, sin gracias). El sobre del texto pasa a la versión 3 (`visit_leaving_`). Por la noche, «Le dijiste a … que irías, y no has ido.».
- **P1168, P1171–P1173, Q3-12:** el puerperio (`postpartum_days` de la agenda) cambia las respuestas que prometen salir por «Cuando pueda, iré.» con el efecto de la respuesta por defecto; el lactante va en brazos («, con Cilenus en brazos») y su «cuidar» no se cuenta como dejado; «Has echado una mano en la obra de los de …»; `said_name` en el corte, la llegada, «Estás en casa de…» y `{nino}`, con «Albura, la de tu casa» para los de su casa sin parentesco; la noche nunca cuenta `reunirse` ni `descansar`; la muerte de una criatura con la madre delante (no en boca de la propia madre).
- **P1175, la visita que viene:** `LifeSystem::draw_visitor` (flujo `LIFE`, propósito 32) con los hechos de su casa guardados en `news_` (sección al final del bloque de la vida, solo si hay), cuatro parámetros nuevos en `vida.json` y el validador. Llegada y línea de compañía con `chat_code::kVisitor` (fuera de CH6, CH7, CH10 y CT15); la charla de esa velada sale de quien viene (respetando P585) y sustituye a la velada del día vacío.
- **Cifras** (`galsim_life_criteria --charla`, 40 × 2):

  | Criterio | Antes | Después | Objetivo |
  |---|---|---|---|
  | CH12 (verano, invierno) | 2,15 (2,76; 2,59) | 2,16 (2,78; 2,59) | ≤ 2,2; ≤ 2,8 |
  | CH12c | 2,57 | 2,58 | VV3: −0,2 |
  | CH12-no (P1169; verano, invierno) | — | 2,52 (3,21; 2,97) | sin juzgar |
  | CH2 · CH4 | 2,75 · 1,69 | 2,75 · 1,69 | |
  | P1164 anulados con la persona viva · en balde de noche por lo sabido al alba | 8 (medido con la regla nueva) · — | 0 · 0 (en balde al alba 14, de noche 3) | 0 · 0 |
  | P1165 | — | 0 | 0 |
  | VV1 visitas que vienen por semana | — | 0,01 (en cama 26, nacimiento 3, luto 8; 18 con charla) | 0,05–0,6 esperado |
  | VV2 · CT30 ampliado | — | 0 · 0 | 0 |
  | CT21 por estación (P1170) | — | año 0,048, verano 0,045, invierno 0,028; de su casa 5 | sin juzgar |
  | R2 · CH5 | 1,57 · 0,77 | 1,57 · 0,77 | ≥ 1,5 |

  **VV3 no se cumple, ni con `visita_viene_prob` 0,5** (VV1 0,01, CH12c igual). El cuello de botella no es la probabilidad sino los hechos: unos 6 días al año con alguien de su casa en cama, un nacimiento o una muerte vigentes (37 sorteos aprobados en 10 × 2). `visita_viene_prob` se queda en 0,3 (P1177: «nada más»); vuelve a Roi.
- **Coste (VV4):** `galsim_bench --fundacion --perfil --vida`, mejor de 6 pases: la vida 207,7 ns por persona-día (antes 215,1, mejor de 3): dentro de ±5 ns.
- **Huellas:** las de El común y las de oro no cambian; las de Una vida, sí (lo sabido, los cierres en balde, `news_`). `visita.txt` lleva un `seguir` más en cada velada de visita y su «# Mitad» está ahora en el corte antes de salir (guardar y `--cargar` ahí da la misma huella).

## Tras los arreglos de la QA 3 (Antía, 20-12-2026; rama `claude/vida-p1207-m2b`; `conversacion.md` §12.17, P1207–P1210)

- **P1207, más motivos para la visita que viene:**
  - **Tu persona en cama no contaba (fallo, arreglado).** La lista de camas del alba (`Outlook::bedridden`) deja fuera a la persona llevada, y `update_news` solo leía esa lista. Ahora el alba guarda también si ella está en cama (`Outlook::in_bed`, bit 16 de las banderas del bloque; un bloque de antes carga sin él).
  - **Convalecencia:** el hecho de la cama sigue vivo `visita_viene_dias_convalecencia` (5) días después de levantarse. Es el mismo hecho, así que una casa que ya vino no vuelve. Si recae dentro de esos días, vuelve a ser la cama. El motivo es `visitor_why::kConvalescence` (4). El texto lo dice como la cama, «a ver a {persona}», mientras Iria no dé una frase propia.
  - Cuando la que está en cama es tu persona, el texto dice «Viene …, a verte.» (el mismo texto de Iria, conjugado) y solo usa las líneas de compañía que no hablan de ella en tercera persona («Me quedo un rato, si no molesto.»). Falta que Iria dé líneas en segunda persona.
  - **Nacimiento:** `visita_viene_dias_nacimiento` pasa a 40 (todo el puerperio). Los catarros sin fiebre siguen sin contar (no son cama). `visita_viene_prob` ya estaba en 0,3.
  - **Criterios:** VV1 por motivo, con «convalecencia» y «a verla a ella»; VV2 lee la cama al alba (también la de ella) y la convalecencia; VV3 queda sin juzgar.
- **P1208** (no ofrecer un compromiso que el cuerpo no deja: `check_slot` con fuerza, cerca de casa o edad) y **P1209** (la velada de una visita también para el tiempo durante `esperar`, una vez por visita) ya estaban hechos en la QA 3. Quedan con su número.
- **P1210:** contador en `--charla` de los compromisos anulados, por motivo: ya no la llevas, la persona murió (estos dos tienen su noticia) y sin línea (se fue del castro, o sigue viva en el castro), con el tipo de cada uno. Si pasan de 2 en 40 × 2, sale «AVISO».
- **Frases de Iria (tablón del 20-12):** clave nueva `muerte_criatura_propia` (orden fijo 4: §14 del banco, `RHYTHM_KEYS`/`RHYTHM_FIXED`, `talk.cpp` y validador). Sale en lugar de `muerte_criatura_parte` cuando quien la oye es la madre, el padre o un hermano de la criatura (también medio hermano). En 8a, Palabra es «habla delante de todos». `charla.json` regenerado.
- **Cifras** (`galsim_life_criteria --charla`, 40 × 2; antes = `origin/main` 861e7db):

  | Criterio | Antes | Después | Objetivo |
  |---|---|---|---|
  | VV1 visitas que vienen por semana (verano, invierno) | 0,01 (0,01; 0,01) | 0,02 (0,01; 0,02) | 0,05–0,15 esperado (P1207) |
  | VV1 por motivo: cama · nacimiento · luto · convalecencia | 25 · 4 · 8 · — | 44 · 5 · 8 · 43 | sin juzgar |
  | Con charla con tema | 17 | 41 | sin juzgar |
  | CH12 media (verano, invierno) | 2,19 (2,84; 2,58) | 2,19 (2,85; 2,58) | la media no sube |
  | CH12c | 2,62 | 2,62 | sin juzgar |
  | CH12-no | 2,54 | 2,54 | sin juzgar |
  | P1210 anulados sin línea | — | 0 (ninguno con otro motivo) | aviso si > 2 |
  | VV2 · P1164 · P1165 | 0 · 0 · 0 | 0 · 0 · 0 | 0 |
  | R2 · CH5 (20 × 2 `--comprobar`) | 1,56 · 0,76 | 1,56 · 0,76 | ≥ 1,5 · 0,7–3 |

  **VV1 se queda en 0,02 por semana, por debajo del 0,03 que Roi pidió avisar.** Las visitas casi se triplican (de 37 a 100 en 80 partidas-año, y las que traen charla con tema pasan de 17 a 41), pero siguen siendo raras. Casi todo lo nuevo es cama y convalecencia; los nacimientos de su casa apenas suben, porque hay pocos, no porque duren poco. CH12 no se mueve: las visitas caen en días que ya tenían algo que decidir (la cama de alguien de su casa ya trae «¿cómo estás?» y la ayuda). Vuelve a Roi con la cifra.
- **Coste (VV4):** `galsim_bench --fundacion --perfil --vida`, 7 pases intercalados con `origin/main` y la máquina compartida: mejor pase 221,8 ns por persona-día en main y 227,3 en la rama, con mucho ruido (de 222 a 283 en main). Lo que añade P1207 cabe en el ruido; la ADR 0041 no cambia.
- **Huellas:** las de El común y las de oro no cambian. Las de Una vida sí, a propósito (la convalecencia, la cama de ella y `charla.json`). Ninguna prueba fija una huella de Una vida; las de repetición y guardar pasan.

## M2b, paso 0: los criterios como se juega (Antía, 20-12-2026; rama `claude/vida-p1207-m2b`; `conversacion.md` §13.5, P1162)

- `galsim_life_criteria` juega ahora Una vida como `galsim_texto`: con vecinos, conflictos, monte y despensa, y nunca con el mando. Esto vale para `--charla`, para el pase principal (R2 y lo que va detrás) y para los pases del texto (estos ya traían conflictos, monte y despensa; ahora también los vecinos). R1, que es El común, no cambia. `--sin-mundo` es el antes (todo apagado).
- **El antes de M2b** (con P1207 ya hecho; `--charla` 40 × 2, el pase principal 20 × 2):

  | Criterio | Sin mundo (`--sin-mundo`) | Como se juega | Final (P1160) |
  |---|---|---|---|
  | CH2 · p90 · peor | 2,74 · 39,7 % · 53,0 % | 2,75 · 39,2 % · 54,1 % | ≥ 2,7 · ≤ 45 % · ≤ 58 % |
  | CH4 | 1,64 | 1,66 | 1,7–4 |
  | CH5 | 0,76 | 0,77 | 0,75–3 |
  | CH12 (verano, invierno) | 2,19 (2,85; 2,58) | 2,17 (2,79; 2,56) | ≤ 2,2; ≤ 2,8 |
  | CH12c | 2,62 | 2,59 | sin juzgar |
  | R2 | 1,56 | 1,56 | ≥ 1,5 |
  | CH8 | 32 % | 32 % | ≤ 40 % |
  | QC7 (sucesos de conflicto de su casa contados esa noche) | 77 de 77 | 86 de 86 | todos |

  **Embudo**: casi igual en las dos tandas. El cambio grande es el agotamiento (de 16/16/16 a 69/61/63): las partidas y las noches de vigía cansan. Ninguna fuente de M2b produce todavía, porque sus plantillas no están en `charla.json`. Con el mundo encendido, **CH4 se queda en 1,66, por debajo del 1,7 final**. Lo tiene que subir M2b.

## M2b, pasos 1–7: la vida propia de las otras casas (Antía, 20-12-2026; rama `claude/vida-m2b`; `conversacion.md` §13.5, P1149–P1163, P1178–P1180, §12.18)

- **Datos (paso 1):** `charla_desde_frases.py` ya no salta M2b: las 17 plantillas nuevas (1k, 1l, 2g, 7h–7l, 8g, 10a–10f, 10h, 10i) van **al final** de `plantillas`, en el orden fijo `M2B_ORDER` (las 52 de M2 no cambian de código). Tema 10 `pleito` (código 10, peso 1,3, vigencia 14) con las respuestas de §13.3 y las réplicas por lado (el texto toma la última que se cumple: `lado_propio`, si no `sin_lado`, si no la de «Con {lado}»). Fuentes nuevas al final de `kTalkSourceNames` (39–47: `pleito`, `pleito_cerrado`, `apartada`, `se_va`, `hablan_de_irse`, `robo_vecinos`, `herido`, `matanza`, `herencia_ganado`); condiciones nuevas `con_fuera`, `castro_viejo`, `herido_pariente`; marca `no_a_tu_casa` (como `primera_vez`); parámetros `herencia_dias_respeto` 7 y `mult_fuera_castro` 1,5; la coletilla `con_dote` de 3b en `ritmo.coletilla_dote` (orden fijo 4). El validador acepta el tema 10, `primera_vez` en el tema 10 (10h-3), huecos con cifra (`{los_de2}`, `{fuera2}`) y exige 5 textos a la cara por caso (P1180).
- **P1207, frases de Iria:** `viene_ti_llegada` (4) y `viene_ti_enfermo` (4) en §14 del banco, claves que se sortean (`RHYTHM_KEYS`, no `RHYTHM_FIXED`); «Ya tienes mejor cara.» (el núcleo no sabe si se vieron ayer). El texto ya no conjuga «a verte».
- **Núcleo (pasos 2–4, `life_talk.cpp`):** los hechos salen del registro de ayer: 67 de dentro (7a, 7h–7l; con queja, la misma clave que el 52 del mismo día, P1152), 52/54 de escala A y de escala B con una casa nuestra (sin robos ni venganzas), 54 con desenlace (10b–10d; 10d nunca tras una herida mortal), 68 al empezar (10e), 54 «se va» y 69 «se fue» (10f), 69 avisado (10i, vive mientras el aviso), 62 entre vecinos (10h, 10 días), 57 fase herida (2g, mientras está en cama y 3 días; nunca una mortal, P1178), 75/76 del castro (1k, 1l, 7 días), 73 a pariente o al castro (8g, desde el 8.º día de la muerte, 10 días, P852) y el 74 de la unión (`con_dote`). Quién habla: P1153 (7h–7l nunca sobre tu persona; a la cara, «los de tu casa» y «tu casa»), P1157 (7a solo la casa ofendida), sin queja solo la ofendida, con queja también sus parientes (kinship ≤ 4 con un miembro), tema 10 ×2 si es de una de las dos casas y ×1,5 si es pariente de una, 10e/10f/10i nunca de `{los_de2}`, 8g de una tercera casa, 10h ×1,5 si salió hoy del castro. `LifeSystem::side_of` (P851) y la respuesta 1 guarda el lado (`sides()`, sección al final del bloque de la vida, solo si hay); la 2 sube la confianza +1 si su casa es parte. P1163 queda como estaba: las condiciones de la comida siguen con las semanas de la comida (la despensa es de la otra Antía, E2c; una sola definición cuando se junte). Cortes (paso 3): el tema 10 entra en los inesperados (CH4 y P930); corta un pleito de su casa contado por alguien de fuera y una queja a la cara, salvo la pelea y el apartar de su casa, que ya cortaron por P806. Velada (paso 4): P1154.
- **Texto (paso 5):** `TextGame::night_by_chat` (P1151; una sola definición para la noche y los criterios) quita de la noche de Una vida los 52, 54 sin pelea, 61, 69 avisado y 62 entre vecinos de otras casas; los de su casa siguen (QC7 86 de 86). Huecos en `m2b_fill` (`conflicts_text.cpp`): `{los_de}`, `{los_de2}`, «los nuestros»/«los tuyos», `{los_de_ofendida}`, `{por_que}` (con el fuego), `{fuera}` y `{fuera2}` en boca de la gente (Alto do Castro es «los del castro viejo»), `{lado}`, `{sitio}`, `{pastor}`, `{muerto}`, `{especie}`, `{ganado_dote}`. `sabes` dice el lado («Los de Camalus no están con ninguna de las dos casas»). Guion `pleito.txt` (semilla 9, Adronus) y prueba `texto_pleito` (de corrido, repetida y cortada con guardar y cargar). **Sin hacer:** `{a_zona}` de 7a (las zonas no guardan los turnos por casa y estación; salen solo los tres textos sin zona, como permite P1157) y la línea de `--pruebas` con el suceso de origen.
- **Cifras** (`--charla` 40 × 2 como se juega; el pase principal 20 × 2):

  | Criterio | Antes (paso 0) | Después | Final (P1160, P1161) |
  |---|---|---|---|
  | CH2 · p90 · peor | 2,75 · 39,2 % · 54,1 % | 2,99 · 35,7 % · 50,7 % | ≥ 2,7 · ≤ 45 % · ≤ 58 % |
  | CH4 | 1,66 | **1,96** | 1,7–4 |
  | CH5 | 0,77 | 0,79 | 0,75–3 |
  | CH12 (verano, invierno) | 2,17 (2,79; 2,56) | 2,03 (2,55; 2,46) | ≤ 2,2; ≤ 2,8 |
  | CH12c | 2,59 | 2,42 | sin juzgar |
  | R2 | 1,56 | 1,58 | ≥ 1,5 |
  | CB1 (sin las raras) · CB2 · CB3 | — | 0 · 0 · 0 | 0 |
  | CB4 | — | **90 %** de 250 | 40–80 % |
  | CB5 | — | 7,0 % | 2–8 % |
  | CB6 propio · con lado · sin lado | — | 29 · 64 · 78 | sin juzgar |
  | VV1 | 0,02 | 0,03 | sin juzgar (P1216) |
  | R1 El común (P1217): sin el mundo · con el mundo | 11,2 | 11,7 (robos con partida 25 en 40 partidas-año) | 8–20 |

  M2b aporta mucho más de lo que estimó §13.5 (tema 10 el 5 % de las charlas con tema, CB5 7 %): con el mundo encendido hay más pleitos (unos 3 al año por castro de otras casas) y cada hecho lo puede contar casi cualquiera. **CB4 no cumple: se entera del 90 %.** Con la lectura estricta de «Quién» (solo las dos casas y sus parientes, sin el ×1 del resto) baja solo al 84 %: en un castro de 30 personas casi todos son parientes de alguien. Va a Roi con la cifra. CH4 se juzga ya ≥ 1,7 y cumple sin tocar pesos (P1218 no hace falta).
- **Huellas:** las de El común y las de oro no cambian; las de Una vida sí, a propósito (los hechos nuevos del ganado y, con vecinos, de los conflictos).

## QA 4 de las visitas: lo en balde, dos promesas y la recién parida (Antía, 20-12-2026; rama `claude/vida-qa4-arreglos`; `conversacion.md` §12.19, P1219–P1226; informe `docs/qa/qa4-visitas.md`)

- **Q4-1 (P1226):** `LifeSystem::on_dawn` cierra en balde lo que se sabe al alba (`dawn_vain`) **antes** de que la agenda planee el día, así que la orden de ir (`promise_in`) ya no existe y la persona hace lo esperado (P1219 a; con calentura, descansa en casa). La noche lee el cuerpo **al empezar la franja** (`body_vain`, el estado del alba: las necesidades solo lo cambian de noche): si fue, fue. `visit_for` usa la misma. Pruebas `texto_balde_alba` (semilla 1: «Con esta calentura no vas a ir a la obra…» y «descansar · descansar · descansar»; antes, «construir · …») y `texto_balde_noche` (semilla 5: «Has ido a ver a Reburrus, como dijiste.» tras «Has cogido un catarro.»; antes, «No has podido ir…»). `texto_vida.cmake` acepta `ABSENT`.
- **Q4-2:** motivo real de la obra en el suceso (`promise_vain::kWork` parada, `kWorkDone` acabada, `kWorkMaterial` con `work_short_material`: el montón corto de hoy o el hecho «se han quedado sin …» vivo; «no hay barro», el nombre cortado en el paréntesis). La obra en balde de la mañana no lleva «Vas…» y sigue con «Vuelves a lo tuyo.». Todo en balde lleva su motivo (`kNobody` 8: nadie en la casa visitada); `promise_vain_why` ya no lee el aviso 0xFF de antes como motivo 63.
- **P1219:** `LifeSystem::slot_in_vain` (una definición): la franja de un compromiso en balde no es «Hoy has dejado sin hacer», ni «se escaquea», ni reproche 7e ni confianza.
- **P1220, P1221:** `answer_soon` (`answer_soon_code`: puerperio, franja ya prometida, velada de asamblea) da «Cuando pueda, iré.» con su pista (`pista_velada_ocupada`, `pista_velada_asamblea`), sin compromiso; una promesa que no sale (carga, leña, niño) para una franja ya prometida no se ofrece. Visita prometida para la velada de asamblea: en balde al alba (`kAssembly`, `alba_en_balde_asamblea`). `visita.txt` ya no promete la visita del día de asamblea: sale «Cuando pueda, iré. (Mañana se juntan las casas.)»; «# Mitad» pasa al corte antes de ir a ver a Vereus.
- **P1222:** `visita_viene_confianza_nacimiento` 40 (`vida.json`, validador): para un nacimiento, sin parientes ni nadie de 60, viene la vecina adulta de más confianza (`Visitor::neighbour`), con las frases de `viene_nacimiento`. Un nacimiento cuya criatura muere deja de traer visitas de nacimiento (salía como VV2 «sin hecho vigente»).
- **P1223:** criterio **P1164b** en `--charla` (a–d, juzgado a 0), que compara el suceso con el plan real (la obra de `task_of`, la visita de `visit_today`) y los reproches con `facts()`.
- **P1224, Q4-15:** la pista del corte nombra la tarea esperada (`TextGame::expected_task`); `dormir` en el corte dice «ir a ver a …», no «reunirse en casa».
- **P1225 y Q4-8 (frases de Iria):** `child_death_kin` (una definición): a la madre, el padre o un hermano no se les cuenta 3d; la noche les dice `muerte_criatura_propia`; si cuentan ellos, `muerte_criatura_cuenta_propia`, sin «¿Qué ha pasado?»; la madre o el padre cuentan su parto con `nacimiento_propio` (sin «¿Y {madre}, cómo está?» a la madre); «Pasaré por su casa» a esa casa es `respuesta_misma_casa`. En el núcleo, `pick_text` no da a quien es el hecho (o su casa) un texto que le nombre en tercera persona. En el texto, `said_name` habla desde quien habla y a quien escucha («mi hija Corollea», «tu hija Corollea»; nunca una forma con el nombre de uno de los dos).
- **TP1 (idea de Iria)** en `--texto` (juzgado a 0): ninguna charla nombra a quien la lee, a quien la dice o a su casa como ajena. Antes de los arreglos, 44; después, 0. `GALSIM_TP1=1` escribe cada caso en la salida de error.
- **Menores:** Q4-6 (`help_candidates` mira la casa), Q4-9 (la criatura de hoy no está en la lista hasta la noche), Q4-12 («… y con tu hija Deocena en brazos»), Q4-13 («; viene …»), Q4-14 (tres frases de Iria), Q4-17 («está muy mal» se olvida al levantarse), Q4-18 (la pista dice las respuestas que hay: «<2-3>»).
- **Cifras** (release; `--charla` 40 × 2 y el pase principal y `--texto` 20 × 2, todos `EXIT 0`): P1164b 0 · 0 · 0 · 0; P1164 0 y 0 (en balde al alba 7, de noche 2); VV1 0,03 por semana (cama 46, nacimiento 13, luto 11, convalecencia 47; vecinas por el parto 9; puerperios 8, sin ninguna visita 1); CH4 1,92; CH12 2,05 (2,61; 2,46); CH2 2,97; CB4 70 %; R2 1,58; CH5 0,79; R1 11,8; TP1 0; CH11 y PA1 0.
- **Huellas:** cambian las de Una vida (alba antes de la agenda, textos de la familia, vecinas). Las de El común y las de oro, no.

## M2b tras §12.20 (P1238–P1241; Antía, 20-12-2026; misma rama)

- **P1238:** CB4 se juzga a 60–95 % (70 % de 252 en 40 × 2). **CB4b** (días desde el suceso hasta que se entera, sin juzgar): **mediana 1** (cuartiles 1 y 3; ninguno el mismo día). El hecho se recoge del registro de ayer, así que 1 es lo más pronto posible: queda por debajo de los 2–7 que espera Roi.
- **P1239:** 10h con `respuesta_robo_vecinos` («¿Y si vienen a por lo nuestro?», «Allá ellos.» por defecto; la 3 no se ofrece) y `robo_vecino_replica` (las cuatro de Iria, sorteadas con el flujo `TALK`, propósito 12, sin repetir la última; en el texto, no se guarda). No dejan nada más que la noticia (sin lado ni confianza). CB6 ya no cuenta 10h.
- **P1240:** `--m2b-largo` enseña el embudo de 8g desde los sucesos 73. En 20 × 6: 0 a un pariente, 9 al castro, y solo 2 de un muerto del castro; el resto son marchas (la persona sigue viva y el hecho 8g es de una muerte). De esos 2 salen 2 hechos y 1 se cuenta. No es un filtro: los 73 «al castro» tras una muerte son raros. Falta la prueba con ganchos de 10f, 10i y 8g.
- **P1241:** `--pruebas` añade a cada charla «origen <fuente> del <fecha>» y, en un pleito, «(conflicto N)», el mismo número que en el parte. P1163 queda sin hacer.

## Arreglos de la QA de M2b (Antía, 20-12-2026; rama `claude/vida-qa-m2b-arreglos`; `conversacion.md` §12.21–§12.22, P1242–P1257; informe `docs/qa/qa-m2b.md`)

- **P1242–P1243, el tema 10 por casos:** `LifeSystem::dispute_case` (`dispute_case::kClosed`…`kThird`, A–E; el primero que vale) es la única definición para las respuestas ofrecidas (`answer_open`: A, B y D tienen dos), la de por defecto (`dispute_answers`, la última), su efecto (`settle_talks`), la réplica y `--pruebas` («caso X»). A: 10b y 10c; B: 10a con `con_fuera`; C: quien habla es de una de las dos casas; D: su casa es parte y habla un tercero; E: el resto (las de §13.3). 10d sigue el orden sin A (no cierra). Efectos: la pregunta (1) deja lo sabido; D además el lado (`sabes`); C 2 «A ver si se arregla pronto.» +1 de confianza con su casa; E como antes. Las respuestas y réplicas van en `ritmo` de `charla.json` (`respuesta_cerrado`, `replica_cerrado_como`, `respuesta_no_cerrado`, `replica_no_cerrado`, `respuesta_con_fuera`, `replica_con_fuera`, `respuesta_parte`, `replica_parte`, `respuesta_tu_casa`, `replica_tu_lado`; las de orden fijo en `RHYTHM_FIXED`, el cargador y el validador), pasadas al banco §14 con las de Iria. `replica_cerrado_como` va por el desenlace (compensación sin linde 1, arreglo 2, juramento 3, el resto —deslinde o lo zanjado— 4); `replica_tu_lado` por `side_of` (ninguno, tu casa, la otra); las otras se sortean (flujo `TALK`, propósito 12 + 0x100 × lista, sin repetir la última; en el texto, `drawn_reply`). «¿Y qué van a hacer los de {fuera}?» se escribe «¿Y qué van a hacer {fuera}?» porque `{fuera}` ya lleva «los de».
- **M1 y P1242 (quién no cuenta un pleito de su casa):** el pleito de su casa no se lo cuenta nadie de su casa como noticia (la noche ya lo contó, P1151; su casa habla de él con 7h–7l), y la otra parte no cuenta 10a. Sin esto, C con alguien de su casa daría «¿Y cómo lo vais a arreglar?» a los suyos.
- **P1244 (CT9b):** el suceso 31 de la charla lleva 24 bits de la clave del hecho (bits 32–55, `talk_value(…, key)`, `talk_fact_of`); `pick_text` no da un texto de la misma plantilla dicho de ese hecho por nadie en `dias_misma_frase_hecho` (14) días. Se juzga a 0.
- **P1245 (CB2c):** un texto `primera_vez` de 7h–7l no sale si su casa es una de las dos (la noche lo contó). Se juzga a 0.
- **P1246 (CB7):** charlas del tema 10 por caso, sin juzgar.
- **P1255, el rumor tarda:** `rumor_delay` (función pura de la semilla y la clave del hecho, flujo `TALK` propósito 13, `rumor_dias_min`–`rumor_dias_max`; derivado, sin guardar). Con 1–5, CB4 bajó a 59 % en `--m2b-largo` (65 % en `--charla`), así que, como dice P1255, se acortó a **1–3** para el tema 10, 10h y 7h–7l (no 7a); `rumor_exempt`: sin retraso si una de las dos casas es la suya o, en 10h, si quien habla salió hoy del castro (`went_out_today`, la misma de `mult_fuera_castro`). La vigencia se corre entera (el hecho vive hasta `until` + retraso) y el peso cuenta la edad desde el final del retraso. CB4b se parte en ajenos y de tu casa.
- **P1257:** la coletilla de la dote solo detrás de la frase de la unión (`phrase_fill_`), nunca en las respuestas ni en las réplicas.
- **P1163:** `comida_va_bien`, `comida_va_justa` y `comida_no_llega` leen el color de la comida de la despensa (`LifeSystem::food_light`, `colour[kFood]` con su histéresis) cuando hay luz; sin despensa o sin luz, las semanas de antes. No depende de la E2c: la despensa corre detrás de la vida, así que lee el color de ayer, que es el que enseña la barra. Solo lo leen las réplicas (el texto y los criterios): ninguna plantilla lo usa, así que el núcleo no depende de la memoria sin guardar de la despensa. En el texto, la copia del día vivido lee la despensa del mundo real (la que se ve).
- **M4:** `m2b_fill` usa `said_name` («Camalus, el mayor», «tu hermano Camalus»): nadie dice un número en voz alta.
- **M5:** `sabes` nombra las dos casas del pleito («que los de Vecius y los de Veroblius andan a malas»; con los de fuera, su nombre en boca de la gente) y cada lado dice de qué pleito es («Lo de los de Vecius y los de Veroblius: los de Camalus no están ni con … ni con …»); un lado solo se enseña mientras sabe ese pleito, sin líneas repetidas (`LifeSystem::dispute_key`, `TextGame::dispute_sides_words`).
- **M6:** la línea de `--pruebas` añade las dos casas de la queja o del pleito, el caso y los días que esperó el rumor.
- **Bajos:** B2, B5 y Xinzo con las frases de Iria (7h 1, 5 y 8; 10d 1; `vecinos.json`, «los de la otra ladera»); B3, la velada no pone «Se dice…» delante de un texto `primera_vez` con pregunta; B6, el cierre de un pleito que no sabía no se cuenta con un texto que no nombra a nadie. B1 y B7 quedan para Roi e Iria (regla nueva y frase).
- **Prueba de ganchos (P1240, P1256):** `test_talk.cpp` fuerza un aviso y una marcha (`warn_test`, `end_warning_test`) y un 73 «al castro» tras una muerte, y comprueba que llegan 10i, 10f y 8g (con `herencia_castro`, desde el 8.º día y de una tercera casa); otra prueba juega 4 × 2 años con pleitos de su casa forzados y comprueba los casos, M1, CT9b y el retraso.
- **CB1 en `--m2b-largo`:** 10f, 10i y `herencia_castro` se dan por la prueba de ganchos (P1240, P1256), no por la tanda. `arreglo_herencia` no sale en 20 × 6 y sí en 40 × 6: es raro; la tanda de 20 da «NO CUMPLE» por él.
- **Guion `pleito.txt` (prueba `texto_pleito`):** el pleito de antes cambió con el retraso y los casos; ahora es un 10d de Veroblius y Vecius que cuenta Burnus (caso E, semilla 9), con «¿de parte de quién?» y el lado en `sabes` nombrando el pleito.
- **Cifras** (release; `--charla` 20 × 2, `--m2b-largo` 20 × 6): CT9b 0 y 0; CB2c 0 y 0; CB4 70 % de 126 y 65 % de 394; CB4b ajenos mediana 3 (cuartiles 2 y 4) y 3 (2 y 4), de tu casa 2 (14 y 52 pleitos; Roi esperaba 1: su casa ya no se lo cuenta, lo traen terceros o 7h–7l); CB7 A 308 · B 77 · C 3 · D 11 · E 12 (largo: 989 · 238 · 8 · 32 · 36); CH2 2,96; CH4 1,89; CH12 2,02 (verano 2,62, invierno 2,38). Pase principal y `--texto` (con la tanda 1–5): R1 11,8, R2 1,58, CH5 0,79, TP1 0, todos `EXIT 0`.
- **Huellas:** cambian las de Una vida con charlas (el suceso 31 lleva la clave, el retraso, las exclusiones). Las de El común y las de oro, no.

## Retoques de M2b (Antía, 20-12-2026; rama `claude/vida-m2b-retoques`; `conversacion.md` §12.23, P1259–P1265)

- **P1259:** se queda lo de M1 (su casa no le cuenta su propio pleito como tema 10).
- **P1260:** 10f («se va») nunca es caso A: `dispute_case` solo da A a 10b y 10c; la prueba de `test_talk.cpp` lo comprueba.
- **P1261 (B1):** la misma queja (tema 7, no «contigo») de la misma persona no vuelve en `dias_misma_frase` (10) días: `complaints_told` lee del registro los sucesos 31 del tema 7 con la clave del hecho (sin estado), en `draw_talk` y en la velada. CH3 lo cuenta aparte, juzgado a 0 (0 en `--charla` y en `--m2b-largo`).
- **P1263:** `--m2b-largo` avisa («AVISO CB7») si el caso C sale 0; hoy sale 9 en 20 × 6 (3 en `--charla`).
- **P1265 (Iria):** `replica_cerrado_como` pierde la del juramento (el juramento es 10c): 1 compensación, 2 arreglo, 3 lo que no se sabe. «Juraron delante de todos, y ahí se quedó.» no entra: 10c ya tiene dos textos de juramento y la réplica de 10c se sortea. B7: no queda ningún «la de la casa de»; `said_name` ya dice «la de casa de X».
- **P1262:** CB4b de tu casa se enseña con objetivo ≤ 2, sin juzgar (sale 2). **P1264:** `arreglo_herencia` se da por la prueba de ganchos (un pleito de herencia entre otras dos casas cerrado con pago trae 10b con `arreglo_herencia`), no por la tanda: `--m2b-largo` 20 × 6 cumple (CB1 0).
