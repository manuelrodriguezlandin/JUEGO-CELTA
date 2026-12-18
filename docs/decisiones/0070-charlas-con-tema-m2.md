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
