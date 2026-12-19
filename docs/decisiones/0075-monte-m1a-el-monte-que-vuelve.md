# 0075 · El monte que vuelve, etapa M1a (técnica)

- **Fecha:** 2026-12-19
- **Quién decide:** Antía (programación), sobre el encargo de Roi en `docs/diseno/monte.md` §10 (P810–P830), la revisión de Iria (§10.11) y la respuesta de Roi (§10.13, P860–P867); directrices 0057 §4 y 0060 (32a).
- **Rama:** `claude/monte-m1a`. Solo M1a (tabla de §10.1): la quema (M1b) y el fuego que se escapa (M1c) quedan fuera.

## Qué entra

- **`MountainSystem`** (`sim/include/galsim/mountain.hpp`, `sim/src/mountain.cpp`), con `data/monte.json` (`load_mountain`, gemela `check_mountain` en `tools/validar_datos.py`). Registrado **el último**, detrás de los conflictos; apagado y sin estado salvo con `FoundingOptions::mountain` (por defecto `false`). Lo encienden el texto (`GameOptions`), `galsim --agenda`, `galsim_bench --monte` y las herramientas de criterios (`--monte` en `galsim_zone_criteria` y `galsim_food_criteria`). Necesita las zonas; también en Una vida.
- **Nodos** (solo de los datos): trozos de cada sitio `pasto_monte` (`min(6, ⌈ha/25⌉)`: el monte del castro 1, la braña 4, el collado 6) y de bosque (1, 3 y 1, **fijos** en M1); `fields_fit` campos por sitio de campo (8); una senda por sitio (14).
- **Contador** de días sin trabajo y etapas 0–3 (240 y 730 días; la 3, sorteada por nodo entre 4 y 8 años, ×0,8 en los sitios con `acelera`). El umbral de la 3 es función pura de la semilla y el nodo (flujo `MONT`, propósito 1): no se guarda; se recalcula tras cargar.
- **Frenos:** cultivar (la siembra de la comida, si el campo tiene parte abierta, o una cosecha de su casa: contador a 0), pastar (abajo) y rozar.
- **El campo de cada casa** (P815–P817): fundadoras a 0, libres a 3 años; cada 1 de octubre, la casa sin campo coge el mejor libre; una casa con zona de campo lo tiene en el sitio de su zona. En etapa ≥ 2 hay que rozarlo (`jornadas_ha × 0,75`); la agenda manda hasta 2 adultos de la casa (14–65 años, de lo que puede esperar, como `wood_runners`) las mañanas libres de noviembre a marzo a la actividad nueva **`rozar`** (código **16**: el 14 y el 15 ya eran `vigilar_noche` y `perseguir`), con el propósito de azar **10** (el 9 ya era «En peligro»). Media jornada × factor de trabajo (hambre y necesidades) por mañana. La comida siembra × la parte abierta (`field_open_share`) y la primera cosecha de un campo cogido en etapa 1 rinde `cosecha_etapa1` 0,9.
- **Pasto → leche** (P818): media de `pasto_etapa` de los trozos de cada sitio, ponderada por las franjas de `pastorear` del último mes con ganado fuera, entre 0,5 y 1,25; la comida multiplica la leche (solo si no es 1, así que sin monte da lo de antes bit a bit).
- **Sendas** (P819): abiertas, estrechas, tapadas (270 días sin pisar) y cerradas (1 095; 2 190 en bosque); las zonas multiplican los minutos de camino por 1, 1,10, 1,25 o 1,60 (`path_minutes`, exacto con la senda abierta) y la ayuda (`site_score`) también.
- **Sucesos** 82 `kMountainStage` y 83 `kCleared` (`mountain_value::pack`); **80–89** reservados a la línea (`kLastMountainEvent`).
- **Texto:** `monte` (sitios con la palabra de su trozo más cerrado y sus trozos, campos con su casa y lo que queda por rozar, sendas que no están abiertas; con `--pruebas`, contadores, umbrales, carga y pasto), una palabra más por fila de `zonas` («el sitio: …»), «Pasto: …» en `ganado`, y las frases de §10.11.6 en el parte. Guion `sim/tests/guiones/monte.txt` con `texto_monte` y `monte_guardar`.

## Decisiones técnicas (y lo que no se podía programar tal cual)

1. **El freno lee la media de los meses con ganado fuera de los últimos 12**, no «la carga del mes anterior» (P814). Con el mes anterior, el freno del monte del castro se apagaba cinco meses al año (cuadra de diciembre a febrero; rastrojos de la vega en agosto y septiembre) y, como el tope no hace bajar el contador, en esos meses pasaba de largo y el freno no frenaba nada. Ahora: carga de cada mes por sitio en un anillo de 12, y la media de los meses en que el castro tuvo el ganado fuera (los de cuadra no cuentan). **Es una regla que el jugador puede notar: queda para Roi (P-nueva en el tablón).**
2. **Las sendas empiezan abiertas en la fundación** (el grupo las pisaba desde Alto do Castro): así el día 1 el camino y la ayuda dan lo de antes. Se tapan a los 270 días si nadie va.
3. **El trabajo «donde caiga»** se apunta al sitio por defecto de su lugar y tipo (el más cercano que admite el tipo; `ZonesSystem::default_site`), salvo el trabajo de campo de una persona cuya casa tiene campo: va al sitio de ese campo (si no, las sendas de la ladera y la vega se tapaban aunque sus casas las sembraran).
4. **Heredero del campo:** la pareja en el castro; si no, el hijo o la hija del castro de menor id cuya casa no tenga campo; si no, queda libre. Si dos campos acaban en la misma casa, se queda el más abierto (menor contador).
5. **Un campo de una casa que llega a la etapa 2 sin cultivarse** pide roza como si se cogiera ese día.
6. **`ZonesSystem::site_days`** (derivado, del día): franjas con alguien en cada sitio y cuántas de pastorear; el monte lo lee el mismo día. La agenda deja `clearers()` (derivado) y el monte comprueba al final del día que la franja sigue siendo `rozar` (la lluvia la aplaza).
7. **Datos:** `etapa3_anios` va partido en `_min` y `_max` (el lector de parámetros es escalar); `especie_monte` lleva las cuatro especies de la comida y el **caballo** (P864), que no tiene efecto mientras el núcleo no tenga caballos; los campos nuevos de `zonas.json` (`linda_con`, `junto_casas`, `ladera`, `acelera`, `cortafuegos_m`, `anios_sin_trabajo`, tabla de §10.7) son opcionales y `linda_con` se comprueba simétrico en el núcleo y en el validador. `linda_con`, `junto_casas`, `ladera` y `cortafuegos_m` aún no los lee nadie (M1b y M1c).
8. **Crisis de MV6:** el gancho de la herramienta mata **una casa de cada tres, entera** (en orden de casa). Matar a una persona de cada tres no deja ningún campo libre (cada casa conserva un heredero) y MV6 salía 55 de 100.
9. **Partida guardada:** bloque del monte versión 1 con la huella de `monte.json`; un bloque corrupto se rechaza o sigue (caso nuevo en `test_robustness.cpp`, también `monte.json` corrupto).

## Cifras (medidas el 19-12)

- **Criterios** (`galsim_monte_criteria --comprobar`; 3 min 16 s en release):

| N.º | Corta (100 × 10) | Larga (20 × 50) | Veredicto |
|---|---|---|---|
| MV1 | 6,1 años de media (4,0–8,0); la vega 4,7 (3,2–6,4); 28 campos libres llegan, los 28 el día exacto | 5,9; vega 4,8; 26 de 26 | cumple |
| MV3 | 1 600 sendas tapadas o cerradas, las 1 600 el día exacto | 323 de 323 | cumple |
| MV4 | 100 % de 2 190 000 días | 105 días tapada en la vega (99,995 %) | **no cumple en la larga** (abajo) |
| MV5 | 0 días en etapa 3 de 363 900 con freno | 0 de 364 780 | cumple |
| MV6 | — | — | 95 de 100 (crisis 100 × 15) · cumple |
| MV7 | media 0,00 %, peor año 0,43 % | 0,01 % y 0,53 % | cumple (por debajo de lo esperado: casi nadie coge campo cerrado, abajo) |
| MV17 | leche 99,3 % de media, peor año 75,0 % (pasto medio 0,99) | 99,2 % y 75,0 % | cumple |

- **Comida con el monte** (`galsim_food_criteria --semillas 200 --pares 500 --monte --comprobar`, 11 min): C1–C9 cumplen (C1a 0,921; C3d +20,3 %; C9 sin descuadres); los pendientes de siempre (C5c, C6b).
- **Vida** (`galsim_life_criteria --semillas 20 --anios 2 --comprobar`): cumple todo (sin monte, como antes).
- **Coste (MV8):** el monte, **12–14 ns por persona-día** en la fundación (`galsim_bench --fundacion --perfil --monte`, 68 vivas de media con Alto do Castro; 0,6 sin monte). El total de la fundación pasa de ≈ 1 300 a ≈ 1 380 ns, pero esa diferencia mezcla el coste con otra partida (el monte cambia el camino y la siembra, y la agenda varía ±3 % entre corridas).
- **Huellas:** la de oro y las de la fundación sin monte no cambian (`test_golden.cpp` pasa sin tocar `kExpected`); cambian a propósito las del texto y las de `galsim --agenda`.
- **Zonas con el monte** (`galsim_zone_criteria --monte`): los mismos resultados que sin él; Z11 falla igual en `main` (109 de 156 = 69,9 %), no es del monte.

## Lo que queda para Roi (diseño, sin cambiar)

- **MV4 y la vega:** sin ninguna casa con campo allí, la vega solo la pisan los rastrojos de agosto y septiembre; con 270 días la senda se tapa unos 25 días antes de volver (105 días en 1 de 20 partidas de 50 años). O se acepta (es la regla) o `senda_tapada_dias` sube a 300.
- **MV1 y la vega:** con `acelera` ×0,8, los campos de la vega llegan al matorral a los 4,8 años de media (3,2–6,4); el resto, 5,9 (4–8). La herramienta los juzga por separado.
- **MV7 casi a cero:** las 8 casas fundadoras cogen los 8 campos y en 10 años casi no nacen casas que cojan uno cerrado; la roza se ve poco. Si se quiere que se vea más, haría falta más tierra de la que cabe en `zonas.json` (la norma 111) o menos campos por sitio.
- **MV17, peor año 75 %:** con pocas cabras (menos de unas 17 en el castro) el monte del castro no tiene el freno de la etapa 1 y se queda en la 2 (pasto 0,75). La media no lo nota (99 %); si molesta, §10.10 (`pasto_etapa_2` a 0,85).
- **Coger campo puede costar comida:** una casa sin campo «siembra como hoy», pero la que coge el 1 de octubre un campo en etapa 2–3 no siembra el cereal de invierno (24 de octubre) hasta rozarlo desde noviembre. Hoy casi no pasa (las 8 casas fundadoras cogen los 8 campos), pero castiga coger campo frente a no tenerlo.
- **El freno** (decisión 1) y la frase nueva del trozo que llega a la etapa 2 («En {sitio}, el trozo {trozo} se cierra de tojo: el ganado encuentra menos pasto.»), que no estaba en §10.11.6 (→ Iria).

**Revisión histórica (Iria, 2026-12-19):** visto bueno, sin anacronismos en `monte`, «el sitio:» ni la frase del trozo en etapa 2 (tojo, zarza, rozar, senda tapada: vocabulario de monte atlántico); queda pendiente para Antía juntar las sendas del mismo día en una línea (tablón).

## Cierre de M1a (19-12, rama `claude/monte-m1a-cierre`; Roi §10.14, P981–P986, e Iria)

Lo que Roi decidió sobre «Lo que queda para Roi» (arriba), programado:

- **P981 (el freno):** sin cambios; ya era así.
- **P982 (MV4 y MV4b):** `galsim_monte_criteria` lleva por senda los meses con algún día pisado de los últimos 12 (en la herramienta, con `last_walked`; el núcleo no cambia). MV4 juzga los sitios con ≥ 3 meses; MV4b los de temporada (1–2 meses): ≤ 45 días tapada en un año por sitio y ningún día cerrada, con el peor año (semilla, año y sitio).
- **P983 (gracia de la primera siembra):** `MountainField` guarda `taken_day` y `taken_stage` (lo pone `take`; `release` los borra). `MountainSystem::winter_grace(mundo, castro, miembros)`: de octubre a diciembre, el campo de la casa se cogió en etapa ≥ 2 desde el 1-X de ese año y aún le falta rozar ⇒ la comida siembra el cereal de invierno con parte 1. El campo propio que se cierra no tiene `taken_day` nuevo, así que no la tiene. Van en la huella y en una **parte 2 al final del bloque del monte** (uno de antes carga sin gracia; el validador de la carga exige `taken_day` −1 en un campo libre). Prueba nueva en `test_mountain.cpp` (cogido el 1-X: igual por persona que otra casa ±0,5 %; el 30-IX: 0) con guardar y cargar.
- **P984:** casas que rozan por partida, sin objetivo.
- **P985:** nada hasta M1b.
- **P986 + Iria:** el parte junta los sucesos 82 de sendas del mismo día y estado (`TextGame::mountain_paths_line`): «Se han tapado de hierba las sendas de A, B y C.», «Se han cerrado las sendas de A y B; se pasa mal.», «Vuelven a estar abiertas las sendas de A y B.»; con una sola, la frase de antes. El 15-XII del guion `monte.txt`: 7 líneas → 1. La aguja de `texto_monte` pasa a «Se han tapado de hierba las sendas».

**Cifras** (`galsim_monte_criteria --comprobar`, release; MV1, MV3, MV5, MV6, MV7 y MV17 iguales que arriba):

| N.º | Corta (100 × 10) | Larga (20 × 50) | Crisis (100 × 15) |
|---|---|---|---|
| MV4 | 100 % de 2 156 656 días · cumple | 100 % de 2 182 271 · cumple | — |
| MV4b | 26 052 días, 0 tapada, 0 cerrada · cumple | 6 292 días, 105 tapada, 0 cerrada; **peor año 35 días** (semilla 8, año 42, la vega) · cumple | — |
| Casas que rozan | 0,17 por partida (máx. 2) | 2,10 (máx. 6) | 0,62 (máx. 3) |
| MV18 | — | — | **no cumple** (abajo) |

- **MV18:** 66 casas cogen el 1-X un campo en etapa 2–3. **Invierno: las 66 siembran igual que una casa sin campo** (la más baja, 99,9 % por persona: redondeo de la simiente). **Primavera** (la parte abierta la víspera de cada siembra de primavera, que es lo que multiplica la comida frente a sin campo): ≥ 95 % en **35 de 44** casas con 2 o más adultos (la más baja, 38,9 %); las otras 14, 83,2 % de media; 1 cambia de manos antes.
- **Por qué fallan las 9** (rastreadas día a día, las 9): son casas de dos adultos en las que uno pasa ~60–68 mañanas de noviembre a marzo en `cuidar` (un niño pequeño o un enfermo; no lo he desglosado) y el otro ~110 en `moler`; 5 de las 9 además levantan su cabaña (`construir`, 27–108 mañanas). Rozan con menos de un adulto y no acaban 22,5 jornadas (etapa 3) antes del 1-IV. No es un fallo de código: es el «si la casa no tiene brazos» de §10.14.3, que con 2 adultos sobre el papel también pasa. **Para Roi:** (a) [recomendada] MV18 de primavera solo para casas con 2 adultos libres por la mañana (sin nadie a quien cuidar ni cabaña en obra), y el resto informado; (b) ayuda de los parientes para rozar, como la cuadrilla de la quema (P823) — mecánica nueva; (c) rozar desde octubre (ya descartado en P983).
- **Comida con el monte** (`galsim_food_criteria --semillas 200 --pares 500 --comprobar --monte`, 5 min): C1–C9 cumplen como antes (C1a 0,921; C3d +20,3 %; C9 0 descuadres); pendientes de siempre C5c y C6b.
- **Vida** (`galsim_life_criteria --semillas 20 --anios 2 --comprobar`): cumple todo (R2 1,59; CH5 0,80).
- **Zonas** (`galsim_zone_criteria --comprobar`): todo cumple salvo **Z11 (109 de 156, 69,9 %)**, que ya fallaba en `main`; no es del monte ni de este cierre.
- **Huellas:** la de oro no cambia (`test_golden.cpp` sin tocar). Cambia a propósito la del monte encendido (`taken_day`, `taken_stage` en `state_hash`): texto y `galsim --agenda`.
- **Pruebas:** ctest debug 12 de 12 (tras cambiar la aguja de `texto_monte`), `ctest -L lento` en release 3 de 3 (6 000 con sistemas, 17,7 s), sanitize de `Mountain*` y robustez 8 de 8, `clang++ -fsyntax-only -Wall -Wextra -Werror` limpio en los 6 `.cpp` tocados.

## M1b · La quema (19-12, rama `claude/monte-m1b`; §10.1, §10.6–§10.9, Iria §10.11, Roi §10.13–§10.14)

### Qué entra

- **Viento del día** (P820): `DayWeather::wind`, con `viento` en cada `dia_mes` de `clima.json` (los valores de §10.6, equilibrio) y su **propio flujo `WIND`** (año agrícola, día): ninguna lluvia, helada ni calor cambia, y la huella de oro tampoco. Se sabe la víspera (`weather_tomorrow`).
- **Ventana y día bueno** (P821): `quema_mes_desde`/`hasta` (febrero y marzo). Al final de cada día D el monte decide si mañana se quema lo pendiente: «el primer día bueno» = mañana sin viento, D seco con `dry_run` ≥ 2, sin sequía (`dry_run` < 10 y sin calor) y mañana sin fiesta; «mañana» = solo sin fiesta. Al final del día de la quema: con lluvia de mañana o tarde, o la víspera poco seca, **no prende** (sigue pendiente); con menos de `gente_min` en `quemar` por la tarde, **se aplaza**. Al acabar la ventana, el suceso 80 lo dice y se borra. Una quema al día por castro (la del vecino aparte).
- **Órdenes** (libres y comprobadas: 720–722 no las usaba nadie y la 114 tampoco): 720 `kBurn`, 721 `kAskHouseField`, 722 `kOpenPath` (`is_mountain`, en `is_designed`; Una vida las veta) y la propuesta **114 `kBurnShared`** **en `is_proposal`** (la 113 sigue fuera): la asamblea la vota como las demás. La 720 en un sitio compartido, también con p2 = 2, se rechaza con `kNotPossible`; fuera de la ventana espera al 1-II; «mañana» aplicada dentro de la ventana quema ese mismo día si no hay otra.
- **La costumbre** (`custom_window`, la víspera del 1-II): el trozo comunal más cerrado (etapa ≥ 2, pastado, 5 años desde su última quema, nunca con una zona de leña abierta en el sitio); el castro viejo en sus años (impares) con `vecino_quema_prob` (suceso 84; resetea el trozo y nunca se escapa); el campo cerrado de cada casa (cuadrilla de su casa y sus parientes de dos generaciones, hasta 6). Lo compartido de nuestro turno (años pares), **solo por la 114** de la asamblea de invierno (P860).
- **Efectos:** trozo a 0; pasto tierno ×1,5 desde el día 20 hasta el 30-IX; caza ×0,5 los 60 días siguientes (`hunt_factor`, la leen las zonas); las zonas de leña del sitio pierden 1/trozos el día siguiente (`wood_kept`); campo quemado = campo de monte (¼ de su roza); la tercera quema en 3 650 días de un trozo de ladera, −0,1 de pasto para siempre (tope −0,3; suceso 85).
- **Agenda:** actividad **`quemar` (código 17)**, propósito de azar **11**: la cuadrilla va por la tarde (el fuego) y, si tiene la mañana libre, también por la mañana (la faja); en lo común, una persona por casa y vuelta, las casas con más brazos libres primero; en lo de una casa, su casa y luego sus parientes. «Rozar ya» (721) y las sendas de la 722 van por `clear_jobs` (la de la 722, con adultos de todo el castro).
- **Sucesos** 80 `kBurn` (`mountain_value::burn`: nodo, resultado, origen y gente), 84 `kNeighbourBurn` y 85 `kSoilLoss`. El 81 queda para M1c.
- **Texto** (§10.8 con las frases de Iria, sin cifras): `quemar <sitio> [trozo] [mañana]`, `no-quemar <sitio>`, `abrir-senda <sitio>`, `encargo <persona> quemar|rozar`, `proponer quema_compartida a|b <sitio> [trozo]`; la víspera en el parte; «Mañana viene viento.» en la línea del tiempo; «Quemas previstas» y «quemado: aún negro» / «rebrota tierno» en `monte`; la 114 de la costumbre en el menú de la asamblea de invierno. Guion `monte.txt`: abre la senda del regato, quema el monte del castro «mañana» (4-II) y otra vez «el primer día bueno» (8-II); `texto_monte` lo busca.

### Decisiones técnicas (y lo que no se podía programar tal cual)

1. **El viento va en `clima.json`** (dentro de cada `dia_mes`), como dice §10.6, y se sortea en `weather_year` con un flujo aparte: el tiempo de antes sale bit a bit.
2. **«Se pasta» de un sitio compartido cuenta el ganado del vecino** (`carga_vecino`): sin zonas, vuestro ganado no sube a la braña ni al collado y, con la carga propia, la costumbre no los quemaba nunca (MV9 = 0,01). Así lo compartido «se pasta» siempre. **→ Roi:** confirmar.
3. **La 114 de la costumbre se vota sin el jugador** (P860): la asamblea de invierno de nuestro turno la vota sola en su `on_day` (sin voz, sin la confianza en ti y sin inercia, porque es la costumbre) y **sale salvo que «no salga»** (en contra la mayoría o el apoyo por debajo de −umbral); queda en el registro con `order` = 0 y su sitio y trozo en `approved`. Si llevas una 114 de ese sitio, sustituye a la de la costumbre; si la tuya pierde, queda la costumbre (perder una votación no quita lo de siempre). **→ Roi:** §10.6 dice «sustituye»; yo leo que, si pierde, sigue la costumbre.
4. **Una 114 por monte compartido y asamblea** (no una por tipo, como las demás): con una sola, el jugador «nunca» solo podía parar uno de los dos montes compartidos por invierno.
5. **Parámetros «libres» en `asamblea.json`** (`"libre": true`): sitio y trozo de la 114 los pone la orden (como el castro de las propuestas con vecino); el validador los conoce.
6. **La cuadrilla real es pequeña:** en febrero casi todos los adultos tienen la tarde ocupada; la cuadrilla de lo común sale de 2 a 5, casi nunca 6. Cuenta para M1c (el escape ×2 con menos de 4). **→ Roi.**
7. **721:** responde con `yes_chance` de las zonas (la confianza de la casa) y sin brazos, «no»; **no está enlazada con Mandar (750)**: la 750 solo manda encargos. **→ Roi**, si quiere que se pueda mandar.
8. **Parte 3 al final del bloque del monte** (quemas de cada trozo y su suelo, campos quemados y con prisa, sendas por abrir, lo pendiente, la quema decidida, los sitios parados y las quemas hechas); un bloque de M1a carga sin quemas. Caso nuevo en `test_robustness.cpp` (guardado la víspera de una ventana con quemas pendientes: 70 de 120 mutaciones rechazadas, el resto sigue 70 días sin fallos).
9. **Fuera de M1b** (lo dejo dicho): Una vida, `hacer quemar` y `hacer rozar` con la condición de §10.8 (hoy valen como cualquier `hacer`) y el corte del tiempo en la víspera con viento; el fuego que se escapa y todo lo suyo (M1c).

### Cifras (`galsim_monte_criteria --comprobar`, release, 19-12)

| N.º | Corta (100 × 10) | Larga (20 × 50) | Veredicto |
|---|---|---|---|
| MV9 | 0,78 quemas al año (779 de la 114, 3 del monte del castro, 1 de casas); no prendió 351, sin gente 100, ventana sin día bueno 5; del castro viejo 386 | 0,97 (956, 3, 11) | cumple (0,5–2) |
| MV9b | la 114 de la costumbre sale en 780 de 780 turnos | 956 de 956 | cumple (≥ 90 %) |
| MV9b «nunca» | tu «no» sale en 538 de 1 000 turnos (53,8 %); quemas al año 0,37 | — | se informa |
| MV13 | +50,0 % (166 520 trozo-días) | +50,0 % | cumple (+30 a +60 %) |
| MV14 | monte del castro: 0 días en etapa 3, sin pérdida de suelo; 3 quemas en 100 partidas | igual (3 en 20) | cumple |
| MV14 «cada año» (20 × 10) | pierde suelo con la 3.ª quema en 20 de 20 (año 3 en 19, año 4 en 1: una ventana sin día bueno); −0,3 como tarde el año 6 | — | cumple |
| MV14b «leña» (20 × 10) | 0 días en etapa 3; la costumbre no lo quema | — | cumple |
| MV16 | el monte, 955 ns un día sin quema; un día de quema añade 1,12 µs | 1,28 µs | cumple (≤ 2 µs) |
| MV17 | leche 99,8 %, peor año **85,0 %** | 99,9 %, 85,0 % | cumple |
| MV18 (crisis) | invierno igual en 66 de 66; primavera ≥ 95 % en 15 de 15 con 2 adultos libres 3 de cada 4 mañanas (P987); el resto, 43 casas, 90,7 % (sin juzgar) | — | cumple |

- **P985 (MV17):** con la quema el peor año seguía en el 75,0 % (el monte del castro, con pocas cabras, se queda en etapa 2 y la costumbre casi nunca lo quema: 3 quemas en 100 partidas, porque el freno de las cabras lo deja en etapa 1 casi siempre). Así que **`pasto_etapa_2` sube de 0,75 a 0,85** (§10.10): peor año 85,0 %. MV1–MV7 y MV6 no cambian.
- **P987 (MV18):** «2 adultos libres por la mañana» = 2 adultos de 14–65 años que no están en `cuidar` ni en `construir` en 3 de cada 4 mañanas de noviembre a marzo. Con la media de 2 (más estricto) solo entraban 3 casas.
- **MV14 «cada año»:** «−0,1 a los 3 años» se cumple solo si todas las ventanas queman; lo que se juzga es la regla (pierde con la tercera quema) y −0,3 antes de 8 años. **→ Roi:** confirmar que vale así.
- **Coste (MV8, sin quema):** el monte, 11,8–13,8 ns por persona-día (`galsim_bench --fundacion --perfil --monte`, tres pases; el año de la fundación no quema).
- **Comida con el monte** (`galsim_food_criteria --semillas 200 --pares 500 --comprobar --monte`): C1–C9 como antes (C1a 0,921; C3d +20,3 %; C9 0 descuadres); pendientes de siempre C5c y C6b. **Vida** (`galsim_life_criteria --semillas 20 --anios 2 --comprobar`): cumple todo (R2 1,59; CH5 0,80). **Asamblea** (`galsim_assembly_criteria --semillas 200 --comprobar`, que no sondea la 114 sin monte): cumple todo (sale tal cual 60,3 %; de alguna forma 83,1 %; no sale 5,9 %).
- **Huellas:** la de oro no cambia (`test_golden.cpp` sin tocar). Cambian a propósito las del monte encendido (texto y `galsim --agenda`).
- **Pruebas:** ctest debug 12 de 12; `ctest -L lento` en release 3 de 3 (6 000 con sistemas, 16,0 s); sanitize (GCC) de `Mountain*`, robustez del monte, oro, asamblea y órdenes 28 de 28 y `texto_monte`/`monte_guardar` 2 de 2; `clang++ -fsyntax-only -Wall -Wextra -Werror` limpio en los 17 `.cpp` tocados; `validar_datos.py` válido.

**Veredicto histórico M1b (Iria, 19-12):** apto. Castellano sobrio y sin cifras fuera de `--pruebas`; quema a final de invierno (febrero-marzo), por casas o con el castro viejo, que da pasto tierno y empobrece el suelo si se abusa: cuadra con §10.11 como [RECONSTRUCCIÓN] etnográfica. Un retoque de estilo opcional en código (tablón).

## M1c · El fuego que se escapa (19-12, rama `claude/monte-m1c`; §10.1, §10.6, §10.9, §10.11, §10.13–§10.15)

### Qué entra

- **El escape** (`MountainSystem::escape`, P825): al final del día de una quema que prende (de lo común o del campo de una casa), una sola vez, en el orden fijo de `fire_links` y con el flujo `MONT` (propósito 4: el nodo quemado y el día). Probabilidad de cada linde = `escape_base` 0,02 × combustible del destino (etapa 0–3: 0,2 · 0,3 · 1 · 1,5; bosque 0,5; tejado 0,1; vecino 1) × viento del día (×4) × sequía (×3: `dry_run` ≥ 10 o calor) × cuadrilla de la tarde (×2 con menos de `gente_poca` 4; ×0,5 con `gente_buena` 6 o más) × 3 hacia otro trozo de vuestro monte (sin faja, solo en la primera vuelta) × 0,1 cruzando el río. Después, una vuelta más desde cada nodo prendido (trozo, bosque o campo) a ×0,5, sin repetir nodos.
- **El mapa** (`fire_links`, de los datos de M1a): los trozos de un sitio en fila; los campos de un sitio entre sí; entre los sitios de `linda_con`, su trozo 0 y todos sus campos con casa; los tejados con el trozo 0 de un sitio `junto_casas`; cada vecino de `linda_castro` con todos los nodos del sitio (×0,1 en `por_rio`). Castroloureiro, Castrovite y los de fuera no lindan con ningún sitio.
- **Qué hace** (P826): un trozo vuestro arde como si se quemara (etapa 0, pasto tierno, caza, leña y suelo); un bosque, sus zonas de leña −30 % (`bosque_lena_perdida`, `wood_kept`) y la caza a la mitad 60 días; el campo de una casa con siembra de invierno pierde entre el 10 y el 50 % de ella (`siembra_perdida`, la comida lo quita a la mañana siguiente con `burnt_sown`); un tejado, la cubierta entera de una casa sorteada entre las que duermen bajo techo propio (la construcción, a la mañana siguiente: `roof_fires`, `kWorkDamage` con `work_damage::kFire` = 2, y la reparación se abre como tras un temporal); lo de otro castro, el suceso con su código.
- **Suceso 81 `kFireEscape`** por nodo (`mountain_value::fire`: nodo, peso del conflicto, origen de la quema, pérdida por mil, de dónde saltó). Lo leen la mañana siguiente, del registro de ayer y con `fire_on(ayer)` de puerta: la comida, la construcción, los conflictos y el prestigio.
- **Conflictos** (`ConflictSystem::read_fires`, causa 7 `fuego`, disparador `quema_escapada`, que ya estaban en `conflictos.json`): **A** si quemó una casa (costumbre o 721) y alcanzó el campo o el tejado de otra (peso 2 con siembra, 1 sin ella, 3 el tejado; el de peso 1 se queja con el sorteo de P725); **B** con el vecino alcanzado (peso 1 monte o bosque, 2 si el sitio es de campo), solo con los vecinos encendidos y el castro vivo ese año; el tope de un abierto por par y causa (P731) lo pone `open_conflict`. Lo común no abre A (P826).
- **Mando:** si la quema era una 720, el monte anota el suceso 48 con la causa nueva `prestige_code::kBurnEscaped` = 20: −5 una vez por quema (`prestigio_escape`) y −5 de confianza (`confianza_escape`, `trust_cause::kFireOnYours` = 11) a cada casa cuyo campo o tejado alcanzó.
- **Datos** (`monte.json`, todo equilibrio salvo la siembra perdida, [RECONSTRUCCIÓN] [SIN VERIFICAR] de Iria): `escape_base`, `escape_combustible_0..3`, `escape_bosque`, `escape_tejado`, `escape_vecino`, `escape_viento`, `escape_sequia`, `escape_poca_gente`, `escape_mucha_gente`, `escape_sin_cortafuegos`, `escape_segunda_vuelta`, `escape_por_rio`, `gente_poca`, `siembra_perdida_min/max`, `bosque_lena_perdida`, `prestigio_escape`, `confianza_escape` y los cinco pesos (`peso_campo_sembrado`, `peso_campo`, `peso_tejado`, `peso_vecino_monte`, `peso_vecino_campo`), con su gemela en el validador.
- **Texto** (sin cifras, P569): las frases de escape de §10.11.6 en el parte; «Linda con: …» bajo cada quema prevista de `monte` (la tarjeta de §3.6; con `--pruebas`, la probabilidad de cada linde y los factores); la víspera con la frase de Iria («Lo más seguro es que sea buen día.»); en El común el escape corta «seguir hasta aviso» (`cut_code::kFireEscape` = 13); en Una vida, la noche de ese día. Guion `monte.txt`: la quema «mañana» del 4-II salta al campo de la casa de Alluquius y chamusca parte de lo sembrado; `texto_monte` lo busca, y también «Linda con:».
- **Partida guardada:** parte 4 al final del bloque del monte (escapes y día del último), solo tras el primero; un bloque de M1b carga sin ellos. Caso nuevo en `test_robustness.cpp`.

### Decisiones técnicas (y lo que no se podía programar tal cual)

1. **El −5 de prestigio llega a la mañana siguiente.** El monte corre detrás del prestigio, así que el suceso 48 que anota al final del día lo aplica el prestigio en su `on_day` del día siguiente (lee los de causa 20 de ayer); mientras, `available()` ya lo descuenta, así que el texto y las órdenes de mañana ven el prestigio de verdad. El prestigio lee `confianza_escape` del monte (`set_mountain`).
2. **Quién responde de una quema de lo común ante un vecino** (conflicto B): la casa con más gente en la cuadrilla de la tarde (empate, la de menor id). No hay «casa de lo común» a quien reclamar. **→ Roi.**
3. **Los campos de un mismo sitio lindan entre sí** (§10.6 no lo dice; dos campos de las tierras de abajo están pegados). **→ Roi.** Los campos libres no son nodos («cada campo de cada casa»).
4. **La segunda vuelta sale solo de trozos, bosques y campos**: un tejado o el monte del vecino que prenden no devuelven el fuego.
5. **Un vecino alcanzado por dos sitios a la vez** cuenta dos nodos (su monte junto a cada sitio); los conflictos los juntan en uno (P731).
6. **La sequía del escape** es la del día bueno: `dry_run` del día ≥ `sequia_dias` o calor.
7. **El fuego que llega al monte del castro cuenta como una quema para el suelo** (es «como si se quemara», P826): MV14 cuenta esas llegadas junto a las quemas.
8. **Criterios:** MV11 se juzga en las quemas mandadas que caen en día de viento (las que no prenden se queman «mañana» al día siguiente, casi siempre sin viento); MV12 de la costumbre, como tejados por 500 quemas del castro (el monte del castro se quema 3–5 veces en 100 partidas: «por 500 quemas del monte del castro» no tiene muestra); MV10 solo falla por encima del 8 % (por debajo del 1 % se acepta, §10.10).
9. **Coste:** los umbrales de la etapa 3 se leen de la caché en `fire_links` (sin un flujo por linde) y las listas del fuego son miembros de trabajo: un día de quema añade 1,7–1,9 µs en vez de 2,0.
10. **Visto de paso (M1b, sin tocar):** las quemas del campo de una casa casi nunca reúnen cuadrilla (su casa y sus parientes, en febrero, no tienen la tarde libre: 1 de 100 partidas de 10 años quema un campo). Por eso el conflicto A casi no sale en las tandas. **→ Roi.**
11. **Respuesta de Roi** (`monte.md` §10.16, P994–P999): confirma 2, 3 y 8 (MV12 se juzga además en la tanda «cada año»); 10 no se acepta: la quema de una casa completa la cuadrilla con brazos de otras casas (P998, MV19), después de integrar.

### Cifras (`galsim_monte_criteria --comprobar`, release, 19-12)

| N.º | Corta (100 × 10) | Larga (20 × 50) | Veredicto |
|---|---|---|---|
| MV10 | 9 de 775 quemas llegan a lo que no es vuestro monte (1,2 %; 0,09 por partida, como mucho 2): todo a vecinos | 9 de 961 (0,9 %; 0,45 por partida) | cumple (por debajo del 1 % se acepta, §10.10) |
| MV10b | 65 (8,4 %) a otro trozo vuestro; al bosque, 0 | 73 (7,6 %); bosque 1 | cumple (3–15 %) |
| MV11 «viento» (100 × 10, cuadrilla de 3) | en día de viento, 126 de 406 (31,0 %); todas las mandadas, 176 de 999 (17,6 %) | — | cumple (20–45 %) |
| MV12 | costumbre: 0 tejados en 775 quemas; «viento»: 7 en 999 | 0 en 961 | cumple |
| MV15 «fuego» (100 × 10, con vecinos y conflictos) | 0,009 conflictos de la causa 7 al año (A 0, B 9); con Castroloureiro, Castrovite y los de fuera, 0 | — | cumple (≤ 0,3) |
| MV16 | un día de quema añade 1,76 µs (956 ns sin quema) | 1,90 µs | cumple (≤ 2 µs) |
| MV14 | costumbre: sin etapa 3 ni suelo perdido (5 quemas en 100 partidas, con el fuego que llega); «cada año»: pierde suelo con la 3.ª quema en 20 de 20 | igual | cumple |
| MV1–MV9b, MV13, MV14b, MV17, MV18 | como en M1b (MV9 0,78; MV17 99,9 %, peor año 85,0 %) | MV9 0,96 | cumplen |

- **Contener el fuego (P990, lo que pidió Roi):** por gente de la quema por la tarde (corta), con 2 personas salta a otro trozo vuestro el 16,1 % y fuera el 3,6 %; con 3, el 16,9 % y 0 %; con 4, el 7,3 % y 0,7 %; con 5, el 10,3 % y 1,4 %; con 6, el 3,3 % y 1,1 %. La cuadrilla real no es tan corta como se temía: en la larga 604 de 961 quemas tienen 6. La cuadrilla pesa en lo vuestro (×4 entre 2–3 y 6); hacia fuera pesa poco porque casi todo lo que se quema es lo compartido (braña y collado), lejos de los campos y los tejados.
- **Coste sin quema (MV8):** el monte, 13,0–15,9 ns por persona-día (`galsim_bench --fundacion --perfil --monte`, tres pases).
- **Comida con el monte** (`galsim_food_criteria --semillas 200 --pares 500 --comprobar --monte`): como antes (C1a 0,921; C3d +20,3 %; C9 sin descuadres; pendientes de siempre C5c y C6b). **Vida** (`galsim_life_criteria --semillas 20 --anios 2 --comprobar`): cumple todo. **Conflictos** (`galsim_conflict_criteria --semillas 200 --anios 10 --comprobar`): 35 de 35 cumplen.
- **Huellas:** la de oro no cambia. Cambian a propósito las del monte encendido con un escape (texto y `galsim --agenda`): `monte.txt` acaba en `6da9fd1c70f2d9eb`.
- **Pruebas:** ctest debug 12 de 12 (`galsim_tests` 719 s; tres casos nuevos del monte M1c y uno de robustez: guardado la tarde de un escape, 40 de 80 mutaciones rechazadas, el resto sigue sin fallos); `ctest -L lento` en release 3 de 3 (6 000 con sistemas, 18,3 s con la máquina cargada); sanitize (GCC) de `Mountain*`, robustez del monte, oro, prestigio, 31 de 31, y `texto_monte`/`monte_guardar`/`c_api_smoke` 3 de 3; `clang++ -fsyntax-only -Wall -Wextra -Werror` limpio en los 14 `.cpp` tocados; `validar_datos.py` válido.

### La cuadrilla de la quema de una casa (P998, después de M1c, 19-12)

- **Cambio** (`agenda.cpp`, `kPurposeBurn`): la quema del campo de una casa coge su casa, luego sus parientes (dos generaciones) y, solo hasta `gente_min`, brazos libres de las demás casas (grupo 2), con los mismos filtros de tarea que puede esperar. Los de otras casas sortean con su propio flujo (propósito 12, `kPurposeBurnHelp`), así que la casa y sus parientes salen igual que antes. Sigue respondiendo la casa dueña del campo (`b.house`).
- **Criterios nuevos** (`galsim_monte_criteria`): MV12 en la tanda «cada año», que pasa a 20 × 50 (P997): 1 tejado en 1 003 quemas del monte del castro (tope 2), cumple (igual antes y después). MV19 en `--crisis` (100 × 15): quemas del campo de una casa sin hacer al acabar la ventana con el último intento sin gente, **antes 6 de 17 (35,3 %), ahora 1 de 28 (3,6 %)**; cumple (≤ 20 %). Las mismas semillas con vecinos y conflictos (informa): 27 quemas de casa, 1 sin gente; conflictos A **0 antes y 0 después**, B 25. Con 27–28 quemas de casa en 1 500 años de castro, el conflicto A sigue sin salir: sale si el fuego de un campo llega al campo de otra casa, y casi todos los campos que se queman son de las tierras libres de la crisis.
- **Resto:** corta y larga como antes (las quemas de casa pasan de casi ninguna a 8 en la corta y 18 en la larga); MV18 informa ahora el resto de casas al 96,4 % (antes 90,7 %). Huella de oro y `monte.txt` sin cambio (en el guion ninguna casa quema su campo). ctest debug 12 de 12; `-L lento` 3 de 3; vida y conflictos (35 de 35) cumplen.


## QA 1 · Arreglos (19-12, rama `claude/monte-qa1-arreglos`; informe de Uxía `docs/informes/qa-monte-1.md`, Roi `monte.md` §10.17, P1000–P1013, frases de Iria)

### Qué entra (los 12 puntos del encargo de Roi)

1. **P1000, QM1:** un trozo en etapa 0 («aún negro», menos de `etapa1_dias`) no se quema. `MountainSystem::burn_reason` y `burn_target` son la única comprobación: el texto la hace al escribir («{Sitio}, el trozo {t}: se quemó hace nada; aún está negro y no queda qué quemar.») y `on_order` al aplicar (`kNotPossible`). Con trozo 0, el más cerrado que no esté en etapa 0. En el escape, combustible 0 para un trozo en etapa 0 (`fire_links`). Un trozo que se pone negro con orden pendiente (el fuego de otra quema) se cae de lo pendiente.
2. **P1001:** una quema pendiente por sitio; la orden nueva sustituye también a la de hoy (`next_`) y el texto lo dice («Sustituye a la quema que estaba prevista en {sitio}.»). «Mañana» que no prende o no reúne gente vuelve como «el primer día bueno».
3. **P1002:** al escribir la 720, si sería la quema `suelo_quemas` del trozo en `suelo_dias` y el sitio es de ladera (`soil_at_risk`): «Es la tercera quema de este trozo en pocos años, y está en cuesta: la tierra se puede quedar pobre.»
4. **P1003, QM2:** el trozo por número o por nombre («3», «solana», «de la solana», «peñas») en `quemar` y en `proponer quema_compartida`; `monte` pone el número delante («3 · de la solana») y la línea de qué es un trozo, también en `ayuda`; el error da la lista («El collado tiene 6 trozos: 1 de abajo, 2 de la fuente, …»). Fuera el «Lo tercero solo puede ser insistir» para un trozo mal escrito.
5. **P1007, QM6:** la cuadrilla de la quema pisa la senda de su sitio (en el `walked` del monte, como los que rozan). En la semilla 7 la senda del collado no se tapa en los 60 días tras su quema (prueba nueva).
6. **P1004, P1005, QM3, QM4:** suceso 86 `kBurnWarning` al final de la víspera de una quema de lo común pendiente (720, 114, costumbre del trozo comunal; no las de casa): con viento mañana, la primera vez de cada sitio en la ventana (se lee del registro), y otra vez la víspera de los 7 últimos días. `MountainSystem::cut_of(suceso)` es la única definición de lo que corta: el escape a un campo, un tejado o un vecino, la pérdida de suelo y los avisos de la víspera (el escape a otro trozo vuestro, solo línea del parte). La usan `LifeSystem::common_cuts` («seguir hasta aviso», `cut_code::kFireEscape` con detalle y el nuevo `kBurnEve` = 14), «seguir» (`TextGame::follow_to`, día a día mientras el monte cuenta) y CM1. La víspera lleva las dos salidas: «(Para quemar igual: «quemar monte mañana»; para dejarlo este año: «no-quemar monte».)». La `ayuda` de los dos «seguir» nombra el fuego.
7. **P1006, QM5:** sin conflictos encendidos, «Desde {sitio}, el fuego pasó al monte de {fuera}; allí no lo habrán tomado bien.»; con ellos, «… Lo reclamarán, y responderá {casa}, que llevaba más gente en la quema.» (o «que quemaba su campo» si era la quema de una casa). Quién responde (`crew_house`) salta las casas cuyo campo o tejado alcanzó el fuego de una quema de lo común en esa ventana, hoy incluido; si todas lo están, la de más gente.
8. **P1011, QM22:** al fundar, los trozos de cada sitio se escalonan: el trozo de índice i de n empieza con `anios_sin_trabajo` × (i + 1) ÷ n días (el «de arriba», el último, como antes); `founding_days` lo usa también `since_burn` para la costumbre. El parte junta en una línea los trozos de un sitio que llegan a la etapa 3 el mismo día («En el collado, los trozos de abajo y de la fuente ya son matorral cerrado: …»). **MV20** nuevo en `galsim_monte_criteria`.
9. **P1008, P1009:** «mañana» que se aplica fuera de la ventana se guarda como «el primer día bueno» («Fuera de febrero y marzo no se quema: queda para el primer día bueno de febrero.»); con «mañana» y viento, «Mañana viene viento, y vais a quemar {sitio} igual.». Con lluvia por la mañana la cuadrilla no sale (`burn_job(mundo, hoy)`; resultado «no prendió», sigue pendiente). La víspera: «Lo más probable es que sea buen día.»
10. **P1010, QM16:** una opción de `asamblea.json` puede llevar `razones` propias (`a_favor`, `en_contra`, `sin_decidir`; cargador y validador gemelos): la 114 dice «El ganado necesita el rebrote.», «Si sopla el viento, se nos va a los campos.» y «Que lo digan los que suben con el ganado.» en vez de las de los indicadores. La 114 de la costumbre no enseña «Tu voz»: «(La lleva la costumbre, sin tu voz; …)».
11. **Fallos de texto:** QM9 (cada norma 114 con su sitio y trozo, «hecho el …» y caduca al acabar su ventana), QM10 (lo negro dice «recién quemado», sin «buen pasto»), QM11 (título «Quemas:» con lo que no se quema este año), QM12 (los bosques en `monte`; un nombre de dos sitios pregunta «¿Cuál: el robledal de la vaguada o el del valle?»), QM13 («No quemar este año el monte del castro»), QM14 («el primer día bueno: mañana»), QM15 (con quema pendiente, el viento solo en la línea de la víspera), QM17 («Este año ningún monte pide fuego.»), QM18 (`abrir-senda` solo de una senda tapada o cerrada, en el texto y en el núcleo, y el rechazo con su razón), QM20 (la cabecera del prestigio ya rebajada el día del escape, con `available()`).
12. **P1012, P1013:** en Una vida, `quemar`, `no-quemar` y `abrir-senda` dan el mensaje de organizador y `monte` dice «Cómo está el monte, lo sabrás cuando vayas.». Guion de demo `sim/tests/guiones/monte_casa.txt` (`galsim_texto --vecinos --pruebas`): campo cerrado, 721, la quema de la casa de Camalus salta al campo de Boutius (conflicto A, que se arregla entre ellas) y a las tierras de los de abajo (B). Dos ganchos de `--pruebas` nuevos: `cerrar-campo <persona> [días]` (`set_field_for_test`) y `fuego <factor>` (`set_fire_for_test`); cambian el mundo fuera de las órdenes, así que esa partida no se repite desde ellas ni entra en ctest. La quema de una casa va siempre el primer día bueno (sin viento): `fuego 8` hace en la demo de viento. Un tejado no sale desde un campo de la vega.

### Decisiones técnicas

1. **El aviso de la víspera es un suceso (86), no estado nuevo:** «una vez por quema» se lee del registro de la ventana (por sitio), así que no cambia la partida guardada ni su versión. Si el jugador sustituye la quema tras el aviso, no vuelve a avisar en esa ventana.
2. **«seguir» avanza día a día solo con el monte encendido** (para poder pararse); da la misma huella que de un salto. Las pruebas que contaban «seguir» hasta una asamblea ya no pueden: la del ganado tras su QA 1 avanza hasta la víspera por la fecha.
3. **MV4b no cuenta los días en que solo pisó la cuadrilla de la quema:** con P1007, la braña y el collado, que solo se pisan para quemarlos, pasaban a «sendas de temporada» y se tapan el resto del año (95 días el peor año). No es uso de temporada; el criterio vuelve a medir lo que medía.
4. **Una orden de quemar fuera de la ventana** llega al núcleo como «el primer día bueno»; el texto avisa al escribirla.

### Cifras (`galsim_monte_criteria --comprobar`, release, 19-12)

| N.º | Corta (100 × 10) | Larga (20 × 50) | Veredicto |
|---|---|---|---|
| MV20 | a los 3 años, 14,4 % de los trozos compartidos en matorral cerrado (la peor partida 40 %) | 15,5 % a los 3 años; años 10–50, 20,9 % | cumple (≤ 50 %; 10–50 %) |
| CM1 | 0,35 cortes del monte al año, el peor año 2 | 0,41, el peor 2 | **no cumple** (0,5–3; tope 5) |
| MV9 | 0,77 quemas al año | 0,96 | cumple |
| MV17 | leche 99,9 %, el peor año 85,0 % | 100,0 %, 85,0 % | cumple |
| MV16 | la quema añade 1,89 µs | 1,86 µs | cumple (≤ 2 µs) |
| MV4b | 0 días tapadas | 105, el peor año 35 | cumple |
| Resto (MV1–MV19) | cumplen | cumplen | MV14 «cada año» 20 de 20; MV11 30,4 %; MV15 0,004 |

- **CM1, por qué no llega (→ Roi):** con la costumbre solo hay quemas de lo común los años pares (la 114 de la braña y del collado; el monte del castro casi nunca es candidato) y casi todas arden antes de una víspera con viento. Los cortes por escape a lo que no es vuestro son 0,5 % de las quemas. 0,35–0,41 al año es lo que da la regla de P1004 tal cual; o se acepta un suelo de 0,3, o el corte se da también la víspera de una quema decidida («mañana se quema…»).
- **Comida** (`galsim_food_criteria --semillas 200 --pares 500 --comprobar --monte`): todo como antes (C1a 0,921; C3a +46,4 %; C3d +20,3 %; C9 sin casos; pendientes de siempre C5c y C6b). **El hambre de la semilla 7 en marzo de 297 a. C. no es del monte:** con la fundación del texto (prestigio, conflictos), 133 casa-días con hambre en marzo de 297 a. C. con el monte y 133 sin él (febrero 24 y 25); C3 por causa idéntico con y sin `--monte` (hambre 10 · 230 · 107 de trilla a trilla).
- **Vida** (`galsim_life_criteria --semillas 20 --anios 2 --comprobar`): cumple. **Conflictos** (`galsim_conflict_criteria --semillas 200 --anios 10 --comprobar`): 35 de 35.
- **Huellas:** la de oro no cambia. Cambian a propósito las del monte encendido (texto y `galsim --agenda`) por P1000, P1001, P1007, P1009 y P1011, y por el suceso 86: `monte.txt` (que ahora abre la senda del vado, tapada, y enseña la sustitución y el rechazo de lo negro) acaba en `0573aec0707beb88` (antes `6da9fd1c70f2d9eb`). Ninguna prueba del monte fija una huella.
- **Pruebas nuevas:** cuatro casos `Mountain QA 1` en `test_mountain.cpp` (el guion de QM1 en el núcleo, la sustitución y «mañana» fuera de la ventana, el escalonado y la senda pisada, lo que corta) y `texto_monte_qm1` en ctest (guion `monte_qm1.txt`: como mucho una quema y ninguna pérdida de suelo; en `main`, tres quemas en seis días y suelo perdido).

### Remate (19-12, rama `claude/monte-qa1-remate`; Roi `monte.md` §10.18, P1024–P1026; frases de Iria §10.19)

- **CM1 (P1024):** el criterio pasa a 0,3–3 cortes al año de media, ningún año > 5, con el desglose por motivo sin veredicto (un día puede cortar por más de uno). Corta (100 × 10): **0,35 al año, el peor año 2: cumple**; viento 0,34, siete días 0,00, escape 0,00, suelo 0,00. Larga (20 × 50): **0,41, el peor 2: cumple**; viento 0,40, siete días 0,00, escape 0,01, suelo 0,00. Casi todo es la víspera con viento; los 7 días no salen nunca con la costumbre (lo común arde antes).
- **Demo con viento (P1025):** `sim/tests/guiones/monte_viento.txt`, semilla 30, `galsim_texto --vecinos --pruebas --seed 30`. En las semillas 1–50, en los 3 primeros años, la víspera con viento del monte del castro sale en casi todas, pero ninguna quema con viento llega sola a un tejado (0,1 % de base, 0,4 % con viento); por eso `fuego 20` solo en esa quema, dicho en el guion. Pasos: `dia 315`, `quemar monte`, `seguir` (corte de la víspera tras 4 días), `monte`, `fuego 20`, `quemar monte mañana`, `seguir` (corte del fuego tras 1 día: collado, robledal, la cubierta de la casa de Nicer, el monte de los de Alto do Castro; prestigio de 78 a 73), `fuego 1`, `dia`, `cuentas`. Con `fuego 8` el fuego llega solo al monte de Alto do Castro (el corte con un solo sitio, en la prueba).
- **Frases (P1026, Iria §10.19):** los 7 días en el parte y en el corte, con sus dos variantes (lo vuestro, «se queda para el año que viene»; lo compartido, «hasta que os vuelva a tocar»); la víspera con viento («vais a quemar {lugar} igual» / «{lugar} espera a un día sin viento», y en el parte con una sola quema de trozo pendiente); el fuego que salta (campo, cubierta, vecino; con más de un sitio el mismo día, «se ha escapado»), con «vuestro campo» y «vuestra casa» en Una vida; el suelo («en {lugar}, la tierra se ha quedado pobre de tanto fuego»); «responderá tu casa, que quemaba vuestro campo» en Una vida. El texto de los cortes del monte es `TextGame::mountain_cut_words` y se lee del registro del día del corte (El común, el mundo; Una vida, la copia del día vivido): el núcleo no cambia.
- **QM21:** `mountain_people` nombra a los vecinos con su castro del mapa (`nombre_mapa` antes de la coma) la primera vez en cada pantalla (cada orden escrita); `cuentas` enseña ese nombre junto al id (`meira (Meira)`). En la voz del juego, «los de Alto do Castro» y «los de más allá de Alto do Castro» (`fire_people` y el humo del suceso 84); el menú de la asamblea se queda.
- **Dos arreglos que salieron con la demo:** `{casa}` (`mountain_house`) es ahora la de `conflict_house`, la de quien encabeza la casa y «tu casa» en Una vida (Iria lo daba así): antes nombraba al dueño del campo o a quien llevaba más gente, y el parte decía «responderá la casa de Bloena» mientras la cuenta abierta era con la casa de Boutius. Y la cubierta quemada ya no sale al día siguiente como «un temporal se lleva parte de la cubierta» (suceso 18 con `work_damage::kFire`: el monte ya lo contó).
- **Huellas:** ninguna cambia (solo cambian textos; la de oro, tampoco). **Prueba nueva:** `QA 1 of the mountain: the windy eve and the fire's cuts…` en `test_text_game.cpp` (semilla 30: el corte y el parte de la víspera, el corte de un solo sitio con `fuego 8`, el de varios con `fuego 20`, la cubierta, el prestigio y `cuentas`).
- **Para Iria (no tocado):** el campo en etapa 2 sigue diciendo «se cierra de tojo» en `monte` y en el parte (`field_word`, suceso 82), aunque su matiz de la demo dice que a esa edad el tojo «se mete»; y «les toca a los del castro viejo» en «Quemas» de `monte` es voz del juego.
