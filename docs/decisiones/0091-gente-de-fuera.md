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
| Sucesos | **160** `kArrival`, **161** `kArrivalDecided` (sí, no, se va antes, pasa a otra casa), **162** `kArrivalLeft`, **163** `kArrivalLocal`, **164** `kOrphanArrives`, **165** `kArrivalProvision` (P1658, segunda vuelta); 166–169 reservados | Roi proponía 150–159, pero **150–154 son del duelo** (`kMourning`). Valores en `arrival_value` |
| Órdenes | **940** `kSpeakForArrival` (hablar a favor, en contra o callar); **941** `kArrivalHost` y **942** `kLifeSpeakFor` definidas (`is_designed`) sin sistema: el mundo las rechaza con `kNoSystemYet` | Una vida rechaza la 940 con `kNotInMode` en `ArrivalsSystem::on_order` |
| Propuesta | **116** `kTakeIn`: un tipo de decisión, **no una orden** (fuera de `is_proposal`) | La trae la casa que acoge; ver «La 116» |
| Mudanzas | `move_reason` **5** `kArrival`, **6** `kReturn`, **7** `kOrphan` | |
| Confianza | `trust_cause` **20** `kTookIn`, **21** `kTurnedAway` | Roi pedía 19 y 20: la 17–19 ya son del 804 |
| Prestigio | `prestige_code` **26** `kHosted`, **27** `kTurnedAway` | Roi pedía 24 y 25: la 24 es `kRaidFailed` y la 25, de la E3c (`kTradeOffended`; pasadas a 26–27 al juntar las ramas). Fuera de la cuenta de la estación (24 huecos) |
| Razones de la 116 | `ShownReason::reason` = `arrival_code::kFirstReason` (32) + razón (0–7) | Fuera del rango de las razones de la fórmula (0–5) |
| Flujo de azar | etiqueta `ARRV`: propósito 1 el sorteo del mes (vecino, día), 2 la vuelta (llegada, día), 3 el gancho de prueba | |

## Datos: `data/llegadas.json` (esquema nuevo, no `vecinos.json`)

Roi proponía un bloque `llegadas` dentro de `vecinos.json`; va en archivo propio para no tocar un archivo de datos existente (lo edita a la vez `claude/datos-fuentes-pc`) y porque el cargador de los vecinos ya es grande. Cargador `load_arrivals` y reglas en `tools/validar_datos.py` (`check_arrivals`, `ARRIVAL_PARAMETERS` gemela de `kArrivalParameters`). 71 parámetros (todos `equilibrio`), los grupos por causa y lo que trae cada causa (`reconstruccion`, con `pereira_menaut_1982`, `garcia_ramos_1909` y `tacito_germania`, ya en `fuentes.json`: Sastre 2004, Dias 1948 y Diodoro van en la nota porque aún no están en `fuentes.json`), las palabras `{de_donde}` y `{a_donde}` de cada castro (§15) y las frases de las razones de la 116 (§15.1). En la prueba de robustez de datos.

## Cómo funciona

- **El sorteo** (§3.2–§3.4, P1555–P1557): el primer día de cada mes, en orden de código, por cada castro que puede mandar gente (Alto do Castro y los cinco de registro; «los de fuera» nunca), `p_mes = salida_base / 12 × tamaño / 50 × empuje × cuota`. Empuje: hambre del vecino ≥ `hambre_umbral` ×4; casa arruinada (`last_robbed` del vecino, un robo entre vecinos, o un `kFireEscape` de nuestro monte a ese vecino en `llegada_arruinada_dias`) ×2; si no, ×1 y, al llegar, pleito con `llegada_pleito_base` (con sangre, `llegada_pleito_sangre`). Cuota: parentesco/100 × 0,55 acotada, × fama, × comida, × concordia, acotada, y × 0,3 si fuimos a su castro (804, suceso 128) en el último año. Topes: una esperando a la vez (si no, no hay sorteo), dos al año, una casa entera cada cinco años, una llegada al mes. `facts_of` lee una vez al mes lo que necesitan todos los vecinos (una pasada por el registro del último año y una por las casas).
- **La comida del castro y de una casa** (`food_state`): la despensa v2 guarda su memoria fuera de la partida (el sobre del texto), así que el núcleo **no puede leerla** sin romper guardar → cargar. `food_state` usa las mismas rayas con lo que guarda el núcleo: C = `llegada_escasez_dias` días de lo que come, J = lo justo, M = el margen, S = `trade_rules::spare_line`, y `larder_rules::state` sin histéresis. Los cinco estados de Roi son los de la despensa: escasez, poco = «justo por ahora», justo = «suficiente», bien = «para un año malo», sobra.
- **Quién llega** (§3.5): de Alto do Castro, gente real que cumple la forma (una persona sin pareja ni críos, o viuda de cualquier edad; una pareja con sus críos; una viuda con 1–3 críos; una casa provisional de 4 o más), mudada con `world.move_person` (`kArrival`); si no hay nadie que encaje, ese mes no hay petición. De un castro de registro, gente nueva con `world.add_founder` sin casa y mudada «de ninguna parte» (origen 0), con edades de los rangos `llegada_*_edad_*` (no hay pirámide propia: reconstrucción técnica) y sin parientes aquí; la pareja la junta la demografía al empezar a seguirla (`pair_arrived`, como fundadores ya en pareja, sin suceso de unión).
- **Quien llega de fuera y no viene en pareja** busca pareja tras la espera de una viuda (`espera_segundas_nupcias`), no al día siguiente como un fundador que ya vive en pareja (la demografía lo mira con `arrival_of`).
- **Qué traen** (§3.6): la comida lee `brought_days` en la mudanza (`kArrival` y `kOrphan`) en vez de las semanas del recién llegado. **El ganado aún no** (P1559: la cabra de la casa entera con hambre, la media casa del pleito, la dote).
- **El huésped** (§4.1, P1560, P1575): la casa del pariente más cercano aquí (`llegada_pariente_suma`), y si no, la casa que no va en escasez con más comida sobre su margen (el núcleo no tiene «la casa que encabeza el castro»: pasa a Roi). `provisional_households` junta a cada huésped con su anfitrión (`lodgers`) mientras espera y, si se queda, a una persona sola, una madre con críos o un huérfano hasta que se empareje aquí; una pareja o una casa entera que se queda es su propia casa (sin techo: la construcción ya da obra a una casa sin techo). Cada semana y al alba de la votación, antes de votar, si la casa que acoge va en escasez (contada con sus huéspedes, como come), pasa a otra (161 «pasa a otra casa») y, si no hay ninguna, se va antes (161 + 162). Si el anfitrión muere o se va, otro anfitrión con la misma regla.
- **La 116** (§4.2, P1561): la vota la asamblea al alba del día de asamblea que deja `llegada_votar_min_dias` (`AssemblySystem::vote_take_in`, de solo lectura: la sesión, los pesos y la confianza de siempre). Postura de cada casa = suma de los puntos de §4.2 (`ArrivalsSystem::take_in_points`, una sola definición para el voto y el texto) × `acoger_escala` (0,25), acotada a ±1; razones, las dos mayores de su lado (P504). La voz del jugador solo si habló (940), a favor o en contra, con `parte_voz` × la confianza media y el arrastre de las indecisas hacia su lado (P503). Sale si el apoyo pasa el umbral y la cuenta a favor llega a la mayoría y supera a la de en contra; si no, no sale (no hay rebaja ni aplazamiento: quien espera no puede esperar otra estación). **La decisión se guarda en la llegada** (no en las decisiones de la asamblea): sin propuesta en `asamblea.json`, el catálogo, el texto y Unreal no ven un tipo que no conocen. Imponerla (751) aún no.
- **Sí**: se queda; con un pleito con sangre, recelo de su castro +`acoger_recelo` (la reclamación `acoger_reclama_pleito` de un conflicto B espera a que los conflictos lean el suceso: pasa a la siguiente entrega). **No**: se va al alba siguiente (a Alto do Castro con `kReturn`; de un castro de registro, fuera del mundo con `World::leave_world`, casa `kNoSettlement`: la demografía los deja estar, ni nacen, ni se unen, ni mueren); recelo +5 (con el jugador en contra) o +3 (las casas solas) si tenía parientes aquí o venía con hambre. Con el jugador: prestigio +2 (sí, causa 26) y confianza +2 de la casa que acoge (causa 20); prestigio −2 (no con ofensa, causa 27) y confianza −2 de la casa pariente que lo traía (causa 21). Los vecinos mueven su tamaño (sale uno de registro: −1; vuelve: +1), su recelo y su parentesco leyendo los sucesos del día.
- **El huérfano** (0018 §9, §3.2): al alba, con las muertes de ayer en Alto do Castro (nada recorre a la población por día), el menor de `work_age` sin padre ni madre vivos cuyo pariente más cercano que encabeza una casa (de los dos castros, con `head_of`) vive aquí, viene con él y con sus hermanos del mismo padre y madre (`kOrphan`, suceso 164), sin votar.
- **De fuera y de aquí** (§5.2, P1565): de fuera desde que llega, salvo quien llega con menos de `de_aqui_edad`; de aquí a los `de_aqui_anios` o al emparejarse con alguien de aquí (suceso 163, que da +5 de parentesco a su castro, `parentesco_boda` de `vecinos.json`). `head_of` nunca toma a quien es de fuera en su primer año: la casa que forman no vota el primer año y nunca encabezan la casa que los acoge.
- **La vuelta** (§5.5, P1568, P1574): el 1 del mes `vuelta_mes` (septiembre, tras la siega), quien vino por hambre y sigue siendo de fuera tiene una sola ocasión de volver (`back_tried`), la primera vez que el hambre de su castro está bajo `vuelta_hambre`: vuelve con `vuelta_prob`. Se van los que siguen siendo de fuera; lo suyo se queda en la casa (la parte que la comida le había repartido pasa a su heredero del castro, como con quien se va: no se lleva nada de la despensa).

## El texto (`sim/apps/galsim_texto/arrivals_text.cpp`)

Con las palabras de Iria de §15.1: la llegada en el bloque 2 de las Novedades con su orden al lado (`· acoger N si|no`; no corta el tiempo), el huérfano en el bloque 3, «Darle sitio a …» en la víspera (con lo que votaría cada casa, por `vote_take_in`) y en la asamblea con su resultado, la marcha al día siguiente (sin ofensa, con parientes, con hambre), «pasa a otra casa», «se va antes de la asamblea», la vuelta, «(de fuera)» en `gente` y la ficha en `oficios <persona>`. «{de_donde}» va con el nombre del mapa la primera llegada de cada castro («de la otra ladera (Xinzo)»), sin memoria nueva: la primera de ese origen en la lista. Las mudanzas de `kArrival`, `kReturn` y `kOrphan` no tienen la línea de «deja … y se va a vivir a …». Comandos: `llegadas` (quién espera, quién es de fuera y, con `--pruebas`, el empuje, la cuota y la probabilidad de cada castro) y `acoger <n.º> si|no|dejar` (940).

## Pruebas

- `test_arrivals.cpp`: el cargador y copias rotas; una llegada forzada de Meira (pareja con hambre) duerme en la casa de su anfitrión, es de fuera, no encabeza la casa, la vota la asamblea con razones 32–39 y se queda (casa propia) o se va (fuera del mundo); determinismo y guardar → cargar en un mundo con otra semilla → seguir 400 días idéntico; el huérfano llega sin votar; el sorteo: la bonanza no cambia el empuje y sí la cuota, y «los de fuera» nunca.
- `test_robustness.cpp`: «Corrupt arrivals in a save» (200 mutaciones del bloque) y `llegadas.json` en la de datos.
- Guion `sim/tests/guiones/llegada.txt` (semilla 19, una llegada de verdad: Aetura, de Xinzo, con sus dos hijos): `texto_llegada` (la huella al repetirlo con `--repetir` y con `galsim --agenda --vecinos --ordenes`; `texto_repeticion.cmake` acepta ahora `SEED`) y `texto_llegada_guardar`. «Se ve»: `llegada` (Novedades, víspera, asamblea, `gente`, `llegadas`, ficha) y `llegada_no` (la marcha).
- Las historias de antes con vecinos (guiones y casos «se ve» largos) corren con `--sin-llegadas`, como las de antes de colocar con `--sin-colocar`.

## Medidas

`galsim_arrival_criteria --comprobar` (release; larga 40 × 50, malos 150 + 150, bonanza y penuria 40 × 30, pares 40 × 50 sin llegadas; unos 20 minutos con la nube cargada):

| N.º | Resultado | Objetivo | Veredicto |
|---|---|---|---|
| GF1 | 0,183 peticiones al año; ningún año del calendario con más de 2; 59 casas enteras, ninguna a menos de 5 años de otra | 0,1–0,3; ≤ 2; 1 cada 5 años | cumple |
| GF2 | 977 personas por petición / 271 por pareja de otro castro = 3,61 | 0,15–0,5 | **no cumple** (para Roi) |
| GF3 | de la fundación al 30-IX: 31 peticiones en 150 años malos / 22 en 150 normales = 1,41 | ≥ 2,5 | **no cumple** (para Roi) |
| GF4 | «sí» sin jugador con el castro suficiente o mejor y sin pleito 282 / 314 = 90 %; con escasez, ningún caso al votar; justo por ahora 0 / 7; con pleito 10 / 45 | 65–85 %; ≤ 15 % | **no cumple** (para Roi) |
| GF5 | de Alto do Castro 137 / 366 = 37 % | 40–70 % | **no cumple** (al borde) |
| GF6 | bonanza / penuria 247 / 78 = 3,17; empuje medio 1,4252 / 1,4280 | 2–5; el mismo | cumple |
| GF7 | sola, pareja, madre y casa: hambre 41/26/20/13, arruinada 23/28/20/28, pleito 53/29/4/13, parentesco 17/71/12/0, sin causa 55/24/21/0 | ±10 de §3.5 | aviso (hambre sola +16; parentesco, ver abajo) |
| GF8 | de los 41 que vinieron por hambre y se quedaron, vuelven 14 = 34 % | 15–40 % | cumple |
| GF9 | 7 huérfanos con su pariente cabeza aquí; ninguno sin llegar | 0 | cumple |
| GF10 | vivos al final: 58,9 con llegadas, 38,3 sin (+53,8 %) | ≤ 10 % | **no cumple** (para Roi) |
| GF11 | casa que acoge en escasez al votar 0; de fuera encabezando una casa que vota en su primer año 0; huéspedes fuera de la casa de su anfitrión 0 | 0 | cumple |

H1.4, CF3, CF12, QC2 y CC2 con y sin llegadas (la otra mitad de GF10) no se han medido en esta entrega.

**Coste** (`galsim_bench --fundacion --conflictos --mando [--llegadas] --perfil --years 10`, semilla 42, release, dos pases con la nube muy cargada): el sistema, 0,6–1,0 ns por persona-día en su `on_day` (vacío: es el gasto del observador) y su alba va con las órdenes del día, que en total (todas las albas y las órdenes) dan 0,2–0,6 ns. Por debajo del objetivo de < 5 ns de §8.5. El sorteo lee el registro del último año una vez al mes (`facts_of`), los huérfanos solo las muertes de ayer; nada recorre a la población por persona y día. Las casas provisionales y la demografía solo miran un puntero mientras no haya huéspedes ni gente fuera del mundo.

**Huellas:** ninguna huella de oro cambia (`test_golden`, `test_demography`, `test_settlements` y `test_founding` en verde; el resto de `galsim_tests` también, salvo el tamaño fijo de la partida guardada de «Corrupt agendas», que crece en el bloque vacío de las llegadas: +20 bytes, actualizado). Las huellas de los guiones con vecinos cambian (el sistema encendido entra en la huella), pero todas las pruebas comparan la partida con su repetición y siguen en verde; solo `texto_se_ve_robo_casa_sola_orden` (semilla 5, siete años) cambiaba de historia por una llegada y corre ahora con `--sin-llegadas`.

## Para Roi (lo que no cumple; no he forzado el diseño)

1. **GF2 y GF10 chocan con GF1 y con la tabla de grupos.** Con 0,18 peticiones al año, 2,7 personas por petición (la tabla de §3.5 da unas 2; con los críos, más) y un 90 % de «sí», llegan unas 25 personas en 50 años y el castro acaba un 54 % más grande. Además, las parejas de otro castro que entran son solo 0,14 personas al año en el núcleo (no las 0,5–0,7 de §3.4: sin las bodas con los vecinos, CF18, solo hay parejas con Alto do Castro). Opciones: (a) medir GF2 en peticiones y no en personas, o tras CF18; (b) GF10 «≤ 10 %» pide unas 0,04 peticiones al año, o grupos más pequeños; (c) aceptar el crecimiento y vigilar solo que nada colapse.
2. **GF3 (1,41): la casa arruinada empuja en el 31 % de los sorteos** (los robos entre vecinos son frecuentes y cualquiera con cabezas cuenta), y el hambre solo en el 5 % (de febrero a junio de los años malos). Palancas: contar «arruinada» solo con un robo de 2 o más vacas o con `llegada_arruinada_dias` 120; o `llegada_empuje_hambre` 6 (rango 3–6). Además, «una esperando a la vez» corta los años malos.
3. **GF4 (90 %)**: casi todas las casas suman «hacen falta brazos» (el castro tiene menos de 40 personas casi siempre) y van «suficiente» o mejor; la escasez general nunca llega a la votación (la casa que acoge en escasez lo pasa a otra antes, y en escasez casi no hay peticiones: cuota × 0,3). Palancas: «brazos» solo con una obra parada por falta de gente (`stall_reason`, ver «Lo que falta» 6) o `acoger_puntos_despensa_justo` −2.
4. **GF5 (37 %)**: al borde; de Alto do Castro a veces no hay nadie que encaje en el grupo sorteado y ese mes no hay petición.
5. **GF7**: «parentesco» sale casi siempre en pareja porque la causa se pone al llegar (con pariente aquí) sobre el grupo sorteado para «sin causa», y las de hambre vienen solas más de lo pedido porque de Alto do Castro solo llegan grupos que existan.
6. **Lecturas técnicas que he tomado (provisionales):** el núcleo no tiene «la casa que encabeza el castro» (P1560, 2): sin pariente, acoge la casa con más comida sobre su margen que no vaya en escasez. «Un robo nuestro» (P1573) es ir a su castro (804, suceso 128): el núcleo no tiene otro robo nuestro. La vuelta por hambre (P1568) es una vez: la primera siega tras bajar el hambre. Una pareja o una casa entera a la que se da sitio sale de la casa que la acogió con la parte de comida y ganado que le tocó al repartir (como cualquier casa que se parte); quien se va sin sitio no se lleva nada (P1574). Una mujer de fuera busca pareja tras la espera de una viuda (`espera_segundas_nupcias` de `demografia.json`), no al día siguiente como los fundadores.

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
9. La ayuda: «llegadas — quién ha venido de fuera a pedir sitio y quién es aún de fuera» y «acoger <n.º> si|no|dejar — hablar a favor o en contra de darle sitio en la asamblea, o dejarlo a las casas».

## Revisión de Iria (26-12-2026)

**Dictamen: apto con cambios; sin veto.** No hay anacronismos en las frases ni en las reglas. He cambiado tres cadenas (solo la cadena) y su `.esperado`; `ctest -R llegada` pasa (4 de 4). Hay un hallazgo **alto** que no es de texto, en la vuelta y la marcha (H-F1), y dos medios para Antía y Roi.

### Las nueve frases

| N.º | Dictamen | Texto final |
|---|---|---|
| 1 | **Cambiada.** «la trae» se lee como si la casa *trajera* a la persona («Darle sitio a Andergus» (la trae…)) | «(lo pide la casa de {casa})», como «que pedirá sitio» de la llegada |
| 2 | Apta | igual; casa con la línea de la 114 («La lleva la costumbre, sin tu voz…») |
| 3 | **Cambiada.** En la víspera sale justo debajo de la 2 y repetía «lo deciden las casas» | «Para hablar: «acoger N si» (a favor) o «acoger N no» (en contra); «acoger N dejar», para callar.» |
| 4 | Aptas | igual |
| 5 | Aptas, salvo una **cambiada**: «no hablas por toda la asamblea» (en El común tampoco se habla *por* la asamblea) | «En Una vida solo hablas por tu casa, no por todo el castro.» |
| 6 | Apta. Nota: `arrival_from` salta a los huérfanos al buscar la primera llegada de su castro, así que la ficha del huérfano nunca lleva «(Alto do Castro)». «del castro viejo» se entiende; si se quiere el nombre del mapa, que el huérfano cuente como llegada de su castro | igual |
| 7 | Apta | «La acogió» / «Lo acogió» |
| 8 | Apta | «por él» / «por ella» / «por ellos» |
| 9 | Aptas | igual |

### Lo que se ve en los dos casos (`llegada`, `llegada_no`)

- Todo lo de §15.1 sale como lo escribí. «Andergus se va más allá del monte» (Castrovite, de registro) vale: el núcleo lo saca del mundo, pero para quien lee vuelve a su castro; la variante «{quien} se va.» de §15.1 queda para cuando haya uno que no vuelva allí.
- **H-F3 · La ficha (baja, culpa de §15.1, «la misma de la llegada»).** En la ficha la causa va en presente y es la de quien encabeza: Tridia, de 9 años, «Vino de la otra ladera (Xinzo) en primavera del año 1. Busca dónde quedarse. La acogió la casa de Caturo.» Pide lógica (otra función), así que no lo toco. Textos para Antía:
  - quien no encabeza el grupo: «Vino {de_donde} {cuando} con {su madre|su padre|su marido|su mujer}, {nombre}.» (sin causa ni «La acogió»: lo cuenta la ficha de quien encabeza);
  - quien encabeza, la causa en pasado: hambre «Allí pasaban hambre.» · robo «Les habían robado el ganado.» · fuego «El fuego del monte les había quemado casi todo.» · pleito «Contaban que había roto con los suyos.» · parentesco «Aquí vivía {relacion}, {pariente}.» · sin causa «Buscaba dónde quedarse.»

### Lo histórico de la ADR

- **Quién llega** (Alto do Castro con su gente real; de registro, gente nueva sin parientes aquí): **apto** como [RECONSTRUCCIÓN] técnica. Que alguien de un castro vecino no tenga ningún pariente aquí choca con la exogamia entre vecinos (Sastre 2004: 102, ya en §14), pero el juego no tiene genealogía de esos castros y la cuota ya lee su parentesco. Mientras sea así, la causa «parentesco» solo puede venir de Alto do Castro (lo confirma GF7), y está bien que así sea.
- **Sin pariente, acoge la casa con más comida sobre su margen** (lectura de Antía): **apta**. Es la casa que puede, y casa con las dos analogías de §14 (Diodoro V 34, 1; Tácito, *Germ.* 21: el techo no se niega y lo da quien tiene). No hay ninguna fuente del Noroeste sobre quién hospedaba; [RECONSTRUCCIÓN]. Mejor aún, si es barato: entre las que pueden, antes la de carácter «es de dar».
- **La vuelta por hambre, una sola ocasión**: **apta**, [RECONSTRUCCIÓN] sin fuente en ningún sentido. Quien se queda un año entero en la casa que lo acogió y ve llegar la cosecha ya ha echado raíces; una ocasión es lo defendible.
- **H-F1 · La familia se parte al volver (alta, de realismo y de contenido; no es anacronismo).** `ArrivalsSystem::leave` con `kLeftBack` solo se lleva a quien sigue siendo de fuera, y quien llegó con menos de `de_aqui_edad` es de aquí desde el primer día. Así, una madre que vino con hambre y un hijo de 5 años vuelve a su castro **y deja al niño**. Lo mismo pasa con cualquier criatura nacida aquí mientras tanto (no está en `members`), también en la marcha tras el «no» y en «se va antes»: un lactante se queda sin su madre (leído en `arrivals.cpp`: `members` solo crece al cargar; no lo he visto pasar en una partida). Nadie de su tiempo haría eso. Corrección (Antía, lógica): quien se va se lleva a sus hijos menores de `adult_age` que vivan aquí, sean de fuera o de aquí, salvo que el otro progenitor se quede aquí; y si alguien del grupo se ha emparejado aquí, él o ella se queda con su pareja y sus hijos. La regla «de aquí si llegó menor de 7» debe valer para votar y para la gente, no para separar a un niño de su madre.
- **H-F2 · La pareja a la que se da sitio se lleva parte del ganado de quien la acogió (media).** La ADR dice que sale «con la parte de comida y ganado que le tocó al repartir». Como la comida y el ganado se juntan por casa provisional y se reparten por unidades, una pareja que llegó con poco sale con cabezas del rebaño de su anfitrión. Eso choca con H4 (el huésped no se lleva lo de la casa; *Germ.* 21; García Ramos 1909): el ganado es la riqueza de la casa y nadie lo da por haber dormido en ella. Lo defendible:
  - **comida, apta con tope**: que la casa que acoge ayude a la casa nueva hasta la siega es la ayuda sin devolución de la etnografía (García Ramos 1909; [RECONSTRUCCIÓN]). Propuesta: lo que trajeron y les quede, más lo justo hasta la siega sacado de lo que la casa tenga por encima de su margen; nunca hasta dejarla en escasez;
  - **simiente**: la que haga falta para su primer campo, con la misma regla;
  - **ganado, no**: solo lo que trajeron y sus crías (P1559, aún por hacer). Si se quiere que la casa nueva empiece con algo, que sea un regalo dicho (la dote de `dote_ganado` como analogía, o una 941 futura), no un reparto automático.
  
  Es mecánica: la decide Roi; yo digo que el reparto automático del ganado no tiene base.
- Lo demás (el huésped, el «no» sin «sin techo», el huérfano, de fuera y de aquí) está como lo dejé en §14. La 116 guardada en la llegada y no en las decisiones de la asamblea es técnico y no se ve.

**Visto bueno para `main`**: las nueve frases, con los tres cambios ya hechos. H-F1 debería arreglarse antes de que la vuelta y la marcha se jueguen en una demo; H-F2 y H-F3 pueden ir en la siguiente entrega como provisionales.

## Segunda vuelta (Antía, 26-12-2026)

Tras la revisión de Iria y la respuesta de Roi (`gente-de-fuera.md` §17, P1650–P1659). Rama `claude/gente-de-fuera-2`, junta con la del estudio (E3c, duelo, NV1…).

- **Choque de códigos al juntar:** la E3c usa la causa de prestigio 25 (`kTradeOffended`). Las de la gente de fuera pasan a **26** `kHosted` y **27** `kTurnedAway` (fuera de la cuenta de la estación, como antes). Suceso nuevo **165** `kArrivalProvision` (de 165–169, reservados).
- **H-F1 (Iria, alta): la familia no se parte.** `ArrivalsSystem::who_leaves(mundo, llegada, por qué)` es la única regla de quién se va (vuelta por hambre, marcha tras el «no», «se va antes»): los del grupo que siguen aquí (en la vuelta, solo los de fuera); quien tiene aquí pareja que se queda, se queda con ella; y los hijos menores de `adult_age` que viven aquí de quienes se van, y los menores del grupo, se van con ellos (también los nacidos aquí y los que llegaron con menos de `de_aqui_edad`), salvo que un progenitor suyo se quede aquí. Los que se llevan y no eran del grupo van en `Arrival::taken` (en la partida y en la huella; bloque versión 2), y cuentan en «fuera del mundo» (`away`) y en las personas del suceso 162. «De aquí si llegó menor de 7» sigue valiendo para votar y para `gente`. Prueba «H-F1» de `test_arrivals.cpp`: una madre de Meira con hambre y sus hijos, una criatura nacida aquí de ella sola y otra con un hombre de aquí; con el gancho `send_back_for_test` (la vuelta al alba siguiente) se van ella, sus hijos y la primera criatura, y la segunda se queda con su padre; guardar → cargar idéntico.
- **P1658: lo que se lleva la casa nueva** (`FoodSystem::give_place`, el día de la votación, antes de que nada mueva comida). Lo que tenían repartido en la casa que los acogía vuelve a ella entero, **ganado incluido** (no traen ganado propio: P1559 sigue pendiente). Después, la casa que acoge les da: (1) lo que trajeron y les queda (los días de `trae` de su causa menos los que han comido allí), nunca por debajo de C; (2) lo justo hasta la siega (`just_kcal` de la casa nueva), con el tope `sitio_comida_dias_max` (90 días de lo que come la casa nueva; dato nuevo en `llegadas.json`, rango 30–180), solo de lo que tenga **por encima de su margen**; (3) la simiente de su primer campo, cultivo por cultivo (`seed_lack` de la casa nueva, `seed_lack_spare` de la que acoge), del margen que quede. La comida sale de sus clases con `take_give` y la simiente con `take_share` del cultivo; la cuenta del castro no cambia (pasa de una casa a otra). Suceso 165 con los días dados, si llega a la siega, si hubo simiente y el regalo en días. Prueba «P1658» de `test_arrivals.cpp` (la casa nueva sin cabezas; la que acoge, si dio algo, fuera de escasez).
- **P1659: sin pariente, acoge primero una casa «es de dar»** (generosidad de quien encabeza > 0); dentro, la de más comida sobre su margen. En el guion `llegada.txt` (semilla 19) Aetura duerme ahora en la casa de Clutamus en vez de en la de Caturo; `llegada.esperado` y `texto_llegada` al día.
- **H-F3 (Iria): la ficha** (`arrival_card_line`) con los textos exactos de Iria: quien no encabeza el grupo, «Vino {de_donde} {cuando} con su {relación}, {nombre}.» (la relación es la de `herd_kin`: madre, padre, marido, mujer… o «pariente»); quien encabeza, la causa en pasado («Allí pasaban hambre.», «Les habían robado el ganado.», «El fuego del monte les había quemado casi todo.», «Contaban que había roto con los suyos.», «Aquí vivía su {relación}, {pariente}.», «Buscaba dónde quedarse.»). El caso «se ve» `llegada` busca ahora también la ficha de Tridia («… con su madre, Aetura.»).
- **La herramienta** (`galsim_arrival_criteria`): GF3 sobre el segundo año agrícola entero (1-X a 30-IX, forzado malo o normal con `force_next_year`, P1652); GF4 y GF5 con el intervalo de Wilson al 95 % por debajo de 300 casos (`judge_share`, la misma regla que los conflictos: dentro, cumple; el intervalo lo toca, AVISO; fuera entero, no cumple); GF2 sin juzgar hasta CF18; GF7 con los objetivos de `llegadas.json` y «parentesco» con «sin causa» (P1656); GF10 con 15–35 % y, debajo, H1.4 del castro con y sin llegadas (aproximado: extinción, la mitad y el triple, crecimiento, mortalidad infantil, edad al morir, primer hijo y casos absurdos; sin juzgar). CF3, CF12, QC2 y CC2 se miden con `--llegadas`, nuevo en `galsim_conflict_criteria` y `galsim_prestige_criteria`.

### Medidas de la segunda vuelta

`galsim_arrival_criteria --comprobar` (release; las mismas tandas; con H-F1, P1658 y P1659):

| N.º | Resultado | Objetivo | Veredicto |
|---|---|---|---|
| GF1 | 0,122 al año; ningún año con más de 2; 20 casas enteras, ninguna a menos de 5 años de otra | 0,1–0,3 | cumple |
| GF2 | 555 / 293 = 1,89 | 0,15–0,5 | sin juzgar hasta CF18 (P1655) |
| GF3 | segundo año agrícola entero: 19 peticiones en 150 años malos / 9 en 150 normales = 2,11 | ≥ 2,5 | **no cumple** (para Roi; muy pocos casos) |
| GF4 | 165 / 196 = 84,2 % (Wilson 78,4–88,6 %); con escasez 0 de 1 | 65–85 %; ≤ 15 % | cumple |
| GF5 | 91 / 245 = 37 % (Wilson 31–43 %) | 40–70 % | AVISO |
| GF6 | 160 / 47 = 3,40; empuje 1,3209 / 1,3233 | 2–5 | cumple |
| GF7 | hambre 46/26/15/13 (35/30/20/15), arruinada 45/19/17/19 (30/30/20/20), pleito 45/30/11/14 (60/25/5/10), parentesco y sin causa 57/29/14/0 (60/25/15/0) | ±10 | aviso (hambre y arruinada, solas; pleito) |
| GF8 | 36 se quedaron, vuelven 10 = 28 % | 15–40 % | cumple |
| GF9, GF11 | 0 | 0 | cumple |
| GF10 | 48,6 con llegadas / 38,3 sin = +26,8 % | 15–35 % | cumple |

**La otra mitad de GF10** (con y sin llegadas, sin juzgar):

- H1.4 del castro (40 × 50): sin extinción ni bajar de la mitad ni pasar del triple 39 de 40 con llegadas y 40 de 40 sin; crecimiento anual +1,09 % y +0,56 %; mortalidad infantil 286 ‰ y 304 ‰; edad media al morir 18,9 y 18,6 (de los que pasan de 15, 43,7 y 43,6); primer hijo a los 21,7 y 21,2; casos absurdos 0 y 0.
- `galsim_conflict_criteria --semillas 200 --anios 10 --largas 40 --anios-largas 50 [--llegadas]`: CF3 B apagarse/arreglo/compensación/juramento/pelea/ruptura 31,8/23,6/24,8/1,9/12,0/5,9 sin y 30,9/24,3/24,9/2,0/11,9/6,1 con; CF3 C 16,5/6,8/25,6/0/37,6/13,4 y 16,9/7,9/25,0/0/37,1/13,1; CF12 media 0,18, máximo 5 sin y 4 con (A, B y C: 0,29 y 5 en los dos); QC2 11 casas que se van (0,55 por siglo) y 10 (0,50); QC2e avisos 0,90 y 0,85 por siglo.
- `galsim_prestige_criteria --concordia 100 [--llegadas]`: CC2 buena/tensa/mala 62/32/6 % sin y 58/35/6 % con (pide 50–80, 15–40, ≤ 10).

Nada se rompe con las llegadas. **Huellas:** con las llegadas apagadas ninguna huella de oro cambia (`test_golden` en verde). Con ellas encendidas (el texto), `test_text_lead` «la partida que encabezas alcanza a los ladrones» pasa de la semilla 2 (de la rama del estudio, sin llegadas) a la 1.

### Frases nuevas de P1658 [→ IRIA]

En las Novedades (bloque 3), el día en que se da sitio a una pareja o a una casa:

1. «La casa de {A} les da para pasar hasta la siega.» (le da algo y, con lo suyo, llega a la siega)
2. «La casa de {A} les da lo que puede; no les llega para la siega.» (le da algo, pero no llega: margen corto o el tope de 90 días)
3. «La casa de {A} no puede darles nada más: empiezan con lo que les queda de lo que traían.» (sin regalo, con algo de lo que trajeron)
4. «La casa de {A} no puede darles nada: empiezan sin nada.» (ni regalo ni nada de lo suyo)

#### Iria, 26-12

Van detrás de «La asamblea le da sitio a {…}. Se queda en {casa}.»; el «les» es la pareja o la casa nueva, y vale. Sin veto: dar al recién llegado para que pase hasta la cosecha encaja con la hospitalidad y la ayuda entre casas de la biblia (H4 de arriba; `intercambio-y-trueque.md`), sin que suene a pago.

1. «La casa de {A} les da para pasar hasta la siega.» **Apta.**
2. «La casa de {A} les da lo que puede; no les llega para la siega.» → **«La casa de {A} les da lo que puede, pero no les llega hasta la siega.»** «Llegar hasta la siega» hace pareja con la 1 («pasar hasta la siega») y con «llega a la siega» de la despensa; «no les llega *para* la siega» se lee como si faltara algo para segar.
3. «La casa de {A} no puede darles nada más: empiezan con lo que les queda de lo que traían.» → **«La casa de {A} no puede darles nada: empiezan con lo que les queda de lo que traían.»** El «más» insinúa que ya les dio antes, y lo que comieron en la casa fue hospitalidad, no un regalo; además, la 3 y la 4 deben empezar igual porque en las dos la casa no da nada.
4. «La casa de {A} no puede darles nada: empiezan sin nada.» **Apta.**

Si un día hay simiente sin comida (la casa da la simiente del primer campo y nada de comida), ninguna de las cuatro lo dice; si Antía lo ve necesario: «La casa de {A} les da la simiente de su primer campo.» (como línea aparte, antes de la de la comida).
