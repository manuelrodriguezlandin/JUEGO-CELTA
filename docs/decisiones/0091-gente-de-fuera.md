# 0091 · La gente de fuera: quien pide sitio, la 116 y lo que pasa después (técnica)

- **Fecha:** 2026-12-26
- **Quién decide:** Antía (programación), sobre el diseño de Roi `docs/diseno/gente-de-fuera.md` (P1554–P1579), la revisión de Iria (§14) y sus palabras (§15), la respuesta de Roi (§16) y la decisión 0087 §1 del director (49 b).
- **Rama:** `claude/gente-de-fuera`. Hechas **GF-a** (datos y llegadas), **GF-b** (la espera y la 116, sin la 941), casi toda **GF-c** y la mayor parte de **GF-d** (el texto de El común). Quedan la 941, la reclamación del pleito con sangre, lo que traen en ganado y **GF-e** (Una vida) (§«Lo que falta»).

## Dónde vive

- **`ArrivalsSystem`** (`sim/include/galsim/arrivals.hpp`, `sim/src/arrivals.cpp`), registrado **el último de todos**, detrás de la despensa (los bloques guardados son posicionales). Apagado y **sin estado** (bloque vacío, fuera de la huella) salvo con `FoundingOptions::arrivals` (por defecto `false`), y solo se enciende con los vecinos encendidos. Así **ninguna huella de oro cambia** con él apagado (ni las de las pruebas de la biblioteca del texto, que llevan los vecinos apagados).
- Lo encienden `galsim_texto` (`GameOptions`; `--sin-llegadas` lo apaga), `galsim --agenda --vecinos` (`--sin-llegadas`) y `GALSIM_GAME_ARRIVALS` (0x80, nuevo bit dentro de `GALSIM_GAME_TEXT`; añadir un bit no sube `GALSIM_API_VERSION`).
- **Todo lo que da de alta o muda gente va en `on_dawn`** (tras las órdenes del día y antes de cualquier `on_day`): la demografía, los nombres, la comida, las habilidades y la agenda ven a quien llega **el mismo día**, como a cualquiera que llega. `on_day` no hace nada.
- **Nadie escribe en otro sistema.** Leen las llegadas: la demografía (`arriving_partner`, `away`), las casas provisionales (`lodgers`, a través de la demografía, que todas las llamadas ya pasan), la asamblea (`no_vote` en `head_of`; los puntos de la 116), la comida (`brought_days`), los vecinos (los sucesos del día) y el prestigio (sus causas del día). La comida deja leer `just_kcal` y `margin_line` (`friend class ArrivalsSystem`).

## Códigos (tramos libres comprobados en `main` y en todas las ramas el 26-12)

| Qué | Código | Nota |
|---|---|---|
| Sucesos | **160** `kArrival`, **161** `kArrivalDecided` (sí, no, se va antes, pasa a otra casa), **162** `kArrivalLeft`, **163** `kArrivalLocal`, **164** `kOrphanArrives`; 165–169 reservados | Roi proponía 150–159, pero **150–154 son del duelo** (`kMourning`). Valores en `arrival_value` |
| Órdenes | **940** `kSpeakForArrival` (hablar a favor, en contra o callar); **941** `kArrivalHost` y **942** `kLifeSpeakFor` definidas (`is_designed`) sin sistema: el mundo las rechaza con `kNoSystemYet` | Una vida rechaza la 940 con `kNotInMode` en `ArrivalsSystem::on_order` |
| Propuesta | **116** `kTakeIn`: un tipo de decisión, **no una orden** (fuera de `is_proposal`) | La trae la casa que acoge; ver «La 116» |
| Mudanzas | `move_reason` **5** `kArrival`, **6** `kReturn`, **7** `kOrphan` | |
| Confianza | `trust_cause` **20** `kTookIn`, **21** `kTurnedAway` | Roi pedía 19 y 20: la 17–19 ya son del 804 |
| Prestigio | `prestige_code` **25** `kHosted`, **26** `kTurnedAway` | Roi pedía 24 y 25: la 24 es `kRaidFailed`. Fuera de la cuenta de la estación (24 huecos) |
| Razones de la 116 | `ShownReason::reason` = `arrival_code::kFirstReason` (32) + razón (0–7) | Fuera del rango de las razones de la fórmula (0–5) |
| Flujo de azar | etiqueta `ARRV`: propósito 1 el sorteo del mes (vecino, día), 2 la vuelta (llegada, día), 3 el gancho de prueba | |

## Datos: `data/llegadas.json` (esquema nuevo, no `vecinos.json`)

Roi proponía un bloque `llegadas` dentro de `vecinos.json`; va en archivo propio para no tocar un archivo de datos existente (lo edita a la vez `claude/datos-fuentes-pc`) y porque el cargador de los vecinos ya es grande. Cargador `load_arrivals` y reglas en `tools/validar_datos.py` (`check_arrivals`, `ARRIVAL_PARAMETERS` gemela de `kArrivalParameters`). 71 parámetros (todos `equilibrio`), los grupos por causa y lo que trae cada causa (`reconstruccion`, con `pereira_menaut_1982`, `garcia_ramos_1909` y `tacito_germania`, ya en `fuentes.json`: Sastre 2004, Dias 1948 y Diodoro van en la nota porque aún no están en `fuentes.json`), las palabras `{de_donde}` y `{a_donde}` de cada castro (§15) y las frases de las razones de la 116 (§15.1). En la prueba de robustez de datos.

## Cómo funciona

- **El sorteo** (§3.2–§3.4, P1555–P1557): el primer día de cada mes, en orden de código, por cada castro que puede mandar gente (Alto do Castro y los cinco de registro; «los de fuera» nunca), `p_mes = salida_base / 12 × tamaño / 50 × empuje × cuota`. Empuje: hambre del vecino ≥ `hambre_umbral` ×4; casa arruinada (`last_robbed` del vecino, un robo entre vecinos, o un `kFireEscape` de nuestro monte a ese vecino en `llegada_arruinada_dias`) ×2; si no, ×1 y, al llegar, pleito con `llegada_pleito_base` (con sangre, `llegada_pleito_sangre`). Cuota: parentesco/100 × 0,55 acotada, × fama, × comida, × concordia, acotada, y × 0,3 si fuimos a su castro (804, suceso 128) en el último año. Topes: una esperando a la vez (si no, no hay sorteo), dos al año, una casa entera cada cinco años, una llegada al mes. `facts_of` lee una vez al mes lo que necesitan todos los vecinos (una pasada por el registro del último año y una por las casas).
- **La comida del castro y de una casa** (`food_state`): la despensa v2 guarda su memoria fuera de la partida (el sobre del texto), así que el núcleo **no puede leerla** sin romper guardar → cargar. `food_state` usa las mismas rayas con lo que guarda el núcleo: C = `llegada_escasez_dias` días de lo que come, J = lo justo, M = el margen, S = `trade_rules::spare_line`, y `larder_rules::state` sin histéresis. Los cinco estados de Roi son los de la despensa: escasez, poco = «justo por ahora», justo = «suficiente», bien = «para un año malo», sobra.
- **Quién llega** (§3.5): de Alto do Castro, gente real que cumple la forma (una persona sin pareja ni críos, o viuda de cualquier edad; una pareja con sus críos; una viuda con 1–3 críos; una casa provisional de 4 o más), mudada con `world.move_person` (`kArrival`); si no hay nadie que encaje, ese mes no hay petición. De un castro de registro, gente nueva con `world.add_founder` sin casa y mudada «de ninguna parte» (origen 0), con edades de los rangos `llegada_*_edad_*` (no hay pirámide propia: reconstrucción técnica) y sin parientes aquí; la pareja la junta la demografía al empezar a seguirla (`pair_arrived`, como fundadores ya en pareja, sin suceso de unión).
- **Qué traen** (§3.6): la comida lee `brought_days` en la mudanza (`kArrival` y `kOrphan`) en vez de las semanas del recién llegado. **El ganado aún no** (P1559: la cabra de la casa entera con hambre, la media casa del pleito, la dote).
- **El huésped** (§4.1, P1560, P1575): la casa del pariente más cercano aquí (`llegada_pariente_suma`), y si no, la casa que no va en escasez con más comida sobre su margen (el núcleo no tiene «la casa que encabeza el castro»: pasa a Roi). `provisional_households` junta a cada huésped con su anfitrión (`lodgers`) mientras espera y, si se queda, a una persona sola, una madre con críos o un huérfano hasta que se empareje aquí; una pareja o una casa entera que se queda es su propia casa (sin techo: la construcción ya da obra a una casa sin techo). Cada semana, si la casa que acoge va en escasez, pasa a otra (161 «pasa a otra casa») y, si no hay ninguna, se va antes (161 + 162). Si el anfitrión muere o se va, otro anfitrión con la misma regla.
- **La 116** (§4.2, P1561): la vota la asamblea al alba del día de asamblea que deja `llegada_votar_min_dias` (`AssemblySystem::vote_take_in`, de solo lectura: la sesión, los pesos y la confianza de siempre). Postura de cada casa = suma de los puntos de §4.2 (`ArrivalsSystem::take_in_points`, una sola definición para el voto y el texto) × `acoger_escala` (0,25), acotada a ±1; razones, las dos mayores de su lado (P504). La voz del jugador solo si habló (940), a favor o en contra, con `parte_voz` × la confianza media y el arrastre de las indecisas hacia su lado (P503). Sale si el apoyo pasa el umbral y la cuenta a favor llega a la mayoría y supera a la de en contra; si no, no sale (no hay rebaja ni aplazamiento: quien espera no puede esperar otra estación). **La decisión se guarda en la llegada** (no en las decisiones de la asamblea): sin propuesta en `asamblea.json`, el catálogo, el texto y Unreal no ven un tipo que no conocen. Imponerla (751) aún no.
- **Sí**: se queda; con un pleito con sangre, recelo de su castro +`acoger_recelo` (la reclamación `acoger_reclama_pleito` de un conflicto B espera a que los conflictos lean el suceso: pasa a la siguiente entrega). **No**: se va al alba siguiente (a Alto do Castro con `kReturn`; de un castro de registro, fuera del mundo con `World::leave_world`, casa `kNoSettlement`: la demografía los deja estar, ni nacen, ni se unen, ni mueren); recelo +5 (con el jugador en contra) o +3 (las casas solas) si tenía parientes aquí o venía con hambre. Con el jugador: prestigio +2 (sí, causa 25) y confianza +2 de la casa que acoge (causa 20); prestigio −2 (no con ofensa, causa 26) y confianza −2 de la casa pariente que lo traía (causa 21). Los vecinos mueven su tamaño (sale uno de registro: −1; vuelve: +1), su recelo y su parentesco leyendo los sucesos del día.
- **El huérfano** (0018 §9, §3.2): al alba, con las muertes de ayer en Alto do Castro (nada recorre a la población por día), el menor de `work_age` sin padre ni madre vivos cuyo pariente más cercano que encabeza una casa (de los dos castros, con `head_of`) vive aquí, viene con él y con sus hermanos del mismo padre y madre (`kOrphan`, suceso 164), sin votar.
- **De fuera y de aquí** (§5.2, P1565): de fuera desde que llega, salvo quien llega con menos de `de_aqui_edad`; de aquí a los `de_aqui_anios` o al emparejarse con alguien de aquí (suceso 163, que da +5 de parentesco a su castro, `parentesco_boda` de `vecinos.json`). `head_of` nunca toma a quien es de fuera en su primer año: la casa que forman no vota el primer año y nunca encabezan la casa que los acoge.
- **La vuelta** (§5.5, P1568, P1574): el 1 del mes `vuelta_mes` (septiembre, tras la siega), quien vino por hambre y sigue siendo de fuera vuelve con `vuelta_prob` si el hambre de su castro está bajo `vuelta_hambre`. Se van los que siguen siendo de fuera; lo suyo se queda en la casa (la parte que la comida le había repartido pasa a su heredero del castro, como con quien se va: no se lleva nada de la despensa).

## El texto (`sim/apps/galsim_texto/arrivals_text.cpp`)

Con las palabras de Iria de §15.1: la llegada en el bloque 2 de las Novedades con su orden al lado (`· acoger N si|no`; no corta el tiempo), el huérfano en el bloque 3, «Darle sitio a …» en la víspera (con lo que votaría cada casa, por `vote_take_in`) y en la asamblea con su resultado, la marcha al día siguiente (sin ofensa, con parientes, con hambre), «pasa a otra casa», «se va antes de la asamblea», la vuelta, «(de fuera)» en `gente` y la ficha en `oficios <persona>`. «{de_donde}» va con el nombre del mapa la primera llegada de cada castro («de la otra ladera (Xinzo)»), sin memoria nueva: la primera de ese origen en la lista. Las mudanzas de `kArrival`, `kReturn` y `kOrphan` no tienen la línea de «deja … y se va a vivir a …». Comandos: `llegadas` (quién espera, quién es de fuera y, con `--pruebas`, el empuje, la cuota y la probabilidad de cada castro) y `acoger <n.º> si|no|dejar` (940).

## Pruebas

- `test_arrivals.cpp`: el cargador y copias rotas; una llegada forzada de Meira (pareja con hambre) duerme en la casa de su anfitrión, es de fuera, no encabeza la casa, la vota la asamblea con razones 32–39 y se queda (casa propia) o se va (fuera del mundo); determinismo y guardar → cargar en un mundo con otra semilla → seguir 400 días idéntico; el huérfano llega sin votar; el sorteo: la bonanza no cambia el empuje y sí la cuota, y «los de fuera» nunca.
- `test_robustness.cpp`: «Corrupt arrivals in a save» (200 mutaciones del bloque) y `llegadas.json` en la de datos.
- Guion `sim/tests/guiones/llegada.txt` (semilla 19, una llegada de verdad: Aetura, de Xinzo, con sus dos hijos): `texto_llegada` (la huella al repetirlo con `--repetir` y con `galsim --agenda --vecinos --ordenes`; `texto_repeticion.cmake` acepta ahora `SEED`) y `texto_llegada_guardar`. «Se ve»: `llegada` (Novedades, víspera, asamblea, `gente`, `llegadas`, ficha) y `llegada_no` (la marcha).
- Las historias de antes con vecinos (guiones y casos «se ve» largos) corren con `--sin-llegadas`, como las de antes de colocar con `--sin-colocar`.

## Medidas

(Pendiente de rellenar con `galsim_arrival_criteria --comprobar` y `galsim_bench --fundacion --perfil`.)

## Lo que falta (siguiente entrega)

1. **941** (otra casa acoge, encargo con `yes_chance`), **942** y todo **GF-e** (el abordaje, la charla con sus tres respuestas y el compromiso, el rumor y la plantilla H3 en el banco).
2. **La reclamación del pleito con sangre** (un conflicto B de peso 1 con `acoger_reclama_pleito`): los conflictos deben leer el 161.
3. **El ganado que traen** (P1559) y la dote.
4. **Imponer la 116** con la 751.
5. «Ficha del vecino» («Dos de los suyos viven ya con nosotros»).
6. **La obra parada por falta de gente** como razón «brazos» (`stall_reason`): hoy solo cuenta el tamaño del castro.

## Frases nuevas fuera de §15 [→ IRIA]

No pasan a `main` sin el visto bueno de Iria:

1. «(la trae la casa de {casa})», detrás de «Darle sitio a …» en la víspera y en la asamblea.
2. «(Sin tu voz: lo deciden las casas; te escuchan {mucho|bastante|poco|nada} de media.)»
3. «La llevan las casas solas; «acoger N si» o «acoger N no» para hablar, «acoger N dejar» para callar.»
4. `llegadas`: «Esperan la asamblea:», «{n} · {quien}, {de_donde}{, grupo}. {causa} Duerme en {casa}; la asamblea de {estación} ({fecha})», «; hablarás a favor», «; hablarás en contra», «Nadie espera la asamblea para pedir sitio.», «De fuera:».
5. `acoger`: «hablarás a favor de darle sitio a {quien}», «hablarás en contra de darle sitio a {quien}», «lo dejas a las casas»; y los errores: «En esta partida no llega gente de fuera.», «En Una vida no hablas por toda la asamblea.», «Di el número de la llegada («llegadas») y «si», «no» o «dejar».», «No hay nadie esperando con ese número («llegadas»).», «Di «si», «no» o «dejar».».
6. La ficha del huérfano: «Vino del castro viejo (Alto do Castro) {cuando}: se había quedado sin padre ni madre. La/Lo acogió {casa}.»
7. La ficha usa «La acogió» para una mujer (§15.1 solo dice «Lo acogió»).
8. «Lo tiene en su casa y responde por él» concuerda con quien llega: «por ella», «por ellos».
