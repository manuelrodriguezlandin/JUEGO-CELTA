# 0083 · Economía E3: el trueque dentro del castro (técnica)

- **Fecha:** 2026-12-22
- **Quién decide:** Antía (programación), sobre el encargo de Roi en `docs/diseno/economia.md` §17 (P1121–P1137), con la revisión de Iria (§17.13), la respuesta de Roi (§17.15) y la decisión 0080 del director (44a: los parientes se prestan, las demás casas truecan).
- **Rama:** `claude/economia-e3`. Etapa **E3a** (el núcleo) hecha; **E3b** (lo que se suele dar, `trueque`, el parte y la ficha) hecha en `claude/economia-e3b`; **E3c** (la mesa de Una vida, órdenes 910 y 912–915) en `claude/economia-e3c` (abajo).

## E3a · El núcleo

- **Dónde:** en `FoodSystem` (`sim/src/food_trade.cpp`), una vez por semana (`dia % 7 == trueque_dia_semana`, 5), después de la ayuda de la E2 (día 0) y antes de P118. Mueve comida y cabezas de las partes de unas personas a las de otras: el libro del castro no cambia.
- **Encendido:** `FoundingOptions::trade` (por defecto `false`, para que no cambie ninguna huella: E-M29); lo encienden `galsim_texto` (`--sin-trueque` lo apaga), `galsim --agenda` (`--sin-trueque`), `GALSIM_GAME_TRADE` (dentro de `GALSIM_GAME_TEXT`; añadir un bit no sube `GALSIM_API_VERSION`) y `galsim_bench --despensa` (`--sin-e3`). Es **estado**: sección 5 del bloque de la comida (la 4 siempre escrita y un byte de banderas), solo si está encendido; la huella solo lo mezcla encendido. Una partida guardada antes carga sin trueque.
- **Reglas puras** (`sim/include/galsim/trade.hpp`, `trade_rules`): la necesidad por tramos (`Tiers`: tres cortes y cuatro necesidades), `stretch` (el valor de un tramo, cada trozo redondeado hacia abajo), `fill_for` y `empty_for` (las cantidades exactas que alcanzan un valor, recibiendo hacia arriba o dando hacia abajo), `midpoint` (media geométrica con la Palabra), `speech_shift`, y `mul_q32`/`div_q32`, productos exactos de 32 bits de fracción. Una sola definición para la comida, la despensa (E3b) y la mesa (E3c).
- **Cada casa la semana:** su comida (comida + bellota) frente a lo justo, el margen y el doble del margen (`just_kcal` y `margin_line` de la E2); cada especie frente al nivel del castro (50 % `ganado_rojo`, 90 % `ganado_ambar`, 180 % `ganado_sobra`); la simiente de los cultivos a `pedir_simiente_dias` de su siembra (lo justo y el margen de simiente de la E2, con el grano de ese cultivo dentro: el grano de la capa de simiente vale × `factor_simiente`); su exigencia (carácter de la asamblea y el ánimo, flujo `TRDE` por casa y semana).
- **Una falta por casa**, por urgencia (hambre, comida en rojo, simiente en rojo, ganado en rojo con comida sobre el margen) y luego por número; pregunta como mucho a `trueque_casas` de las que pueden tratar (ni grado 1, ni pleito abierto, ni deuda vencida entre ellas) y tienen de sobra lo que pide por encima de su suelo, de más a menos sobrante. Comida en rojo: da cabezas (ovejas, cabras y cerdos antes que la vaca; la última vaca solo con hambre, P1139) y recibe grano y habas a partes; el número de cabezas es el menor cuyo punto medio llega a lo que pide. Simiente y ganado: da grano o habas de una clase (la que la otra más aprecia; empate, el código menor).
- **Sucesos** 100 `kTrade` y 101 `kTradeRefused` (sujeto y objeto, quien encabeza cada casa; `trade_value`); 102 y 103 reservados para la E3c. Derivados para los criterios, sin guardar: `FoodSystem::trades(día)` (las dos partes, el aprecio de cada lado, Xmín, Xmáx y el punto medio) y `trade_stats()`.

## Lecturas técnicas (provisionales; pasan a Roi)

1. **El carácter es binario**, como en la asamblea y la E2 (signo de `generosity_of`): toda casa es generosa (1,05) o celosa (1,20); `exigencia_base` (1,10) solo vale sin asamblea. La palanca de §17.10 «`exigencia_base` arriba» no actúa: habría que subir las otras dos.
2. **La exigencia nunca baja de 1.** Con grado 2 (−0,10), carácter generoso y el ánimo (−0,05) podía quedar en 0,90, y salían 2 tratos de cada ~3 000 en que una casa perdía aprecio; E-M25 dice «por construcción».
3. **«Ración < 80 % esa semana»** = algún miembro con el contador de hambre de la comida por encima de 0 (sube cada día bajo el 80 %, baja uno cada día bien comido).
4. **«Del margen al doble del margen»**: el doble de la línea del margen (lo justo × 1,25 × 2).
5. **No hay *roga* en el núcleo:** «deuda vencida de jornadas» no existe; cuentan solo las deudas de comida de la E2.
6. **El suelo del ganado de quien pide en rojo** es un dato propio, `trueque_suelo_ganado` (0,5 = `ganado_rojo`), para poder mover la palanca de §17.10 sin tocar la despensa.
7. **Un 101 cada semana** que una casa con falta no encuentra trato (unos 8 al año por casa en rojo): el parte de la E3b solo dirá los de hambre.

## Medidas (release; `galsim_economy_criteria --e3 --comprobar`: 100 × 10 y 200 × 4 de años malos, con y sin trueque; 2 min 40 s)

| N.º | Resultado | Veredicto |
|---|---|---|
| E-M23 | días de hambre en años malos: 393 427 con, 390 317 sin (−0,8 %); muertes por hambre 146 y 142 | **no cumple** (10–35 %) |
| E-M24 | 3,41 % de lo que se come en años normales, 5,41 % en años malos; casas con más de 6 tratos al año 0,5 %; vueltas 1,1 % | cumple |
| E-M7 | 2,96 tratos al año en años normales, 5,0 en años malos (≥ 3,8) | **no cumple** por poco (3–20) |
| E-M25 | 0 tratos con pérdida de aprecio (tras la lectura 2); 124 casas-año fuera del rojo que dan más del 25 % de su ganado; 0 casas sin ninguna cabeza | **no cumple** la segunda parte |
| E-M7b | la casa más rica, 20,1 % del ganado con y 18,3 % sin; P90/P10 de las semanas de comida al 107 % | cumple |
| E-M19b | siembran menos por falta de simiente: 294 con, 309 sin (−5 %) | **no cumple** (≥ 30 %) |
| E-M29 | sin trueque, la misma huella que con las opciones de antes, 20 semillas × 2 años | cumple |
| E-M9 | 21 ns por persona-día (la comida, con y sin) | cumple (≤ 30) |

**Por qué no cumplen (diagnóstico, no fallos de código):**
- **E-M23.** El trueque no quita hambre: en los años malos casi ninguna casa tiene comida por encima del margen («no le sobra», 79 000 semanas-casa en la corta) y muchas casas en rojo no tienen cabezas por encima de su suelo («sin nada que dar», 38 000). Las palancas de §17.10 en su orden, medidas con una copia de los datos: `trueque_semanas` 4 no cambia nada (−0,8 %); con `trueque_suelo_ganado` 0,3, **más hambre** (+2,4 %) y E-M24 deja de cumplir (5,18 %); con `trueque_casas` 3, igual (+2,4 %). Cambiar cabezas por grano en un año malo adelanta la comida pero quita la leche y la carne de después.
- **E-M19b.** De las 741 semanas-casa con la simiente en rojo, las 741 tienen también la comida en rojo: por el orden de P1127 piden comida, nunca simiente (0 tratos por simiente). Es lo mismo que la simiente prestada de la E2 (P1277).
- **E-M25, segunda parte.** Los suelos no lo impiden: una casa al 180 % de su nivel puede dar hasta bajar al 90 %, la mitad de esa especie, a una cabeza por semana.
- **E-M7** queda en el borde (2,96) porque casi todas las peticiones de ganado (84 000 en la corta) no encuentran a nadie por encima del 90 %: el ganado del castro baja con los años (ADR 0067).

Lo que no se mide aún: E-M6 y E-M26 (lo que se suele dar, E3b), E-M5 y E-M27 (la mesa, E3c) y E-M28 (las otras herramientas no encienden el trueque).

## Robustez

La prueba nueva de partidas corruptas con trueque encontró un fallo de antes: una parte con 2^47 cabezas desbordaba la leche y descuadraba las clases (`assert` en debug, también sin trueque). El cargador acepta ahora como mucho 4 096 cabezas por parte (2^44).

## Pruebas

`test_trade.cpp` (reglas exactas y sin vuelta, empaquetado de sucesos, determinismo, suelos, guardar → cargar → seguir con el trueque, sin trueque nada cambia y una partida sin trueque carga sin él) y un caso en `test_robustness.cpp`. `texto_robo` corre con `--sin-trueque`: los conflictos sortean con el índice del registro, y los sucesos del trueque cambiaban el robo del guion.

## E3a-2 · Lo que decidió Roi (P1331–P1337, `economia.md` §17.16) y la nota de Iria

- **P1333:** la simiente pasa por delante de la comida en rojo (nunca por delante del hambre): orden hambre, simiente, comida, ganado. Con la comida en rojo, la simiente se paga con cabezas, con los suelos y el orden de la comida; el grano que llega es del cultivo que falta (capa de simiente × `factor_simiente`).
- **P1332:** las palancas se quedan (`trueque_semanas` 3, `trueque_suelo_ganado` 0,5, `trueque_casas` 2). **P1335:** sin tope de ganado dado. **P1336:** exigencia mínima de 1 y carácter binario aceptados.
- **Medidas nuevas** (`FoodSystem::TradeStats::sourced`, `TradeDone::ruin`): «hay de dónde» = la casa tiene algo que dar por encima de sus suelos y alguna casa con la que puede tratar tiene lo que le falta por encima del suyo. La ruina (P1335) = una casa fuera del rojo que queda bajo su suelo tras el trato.
- **Iria:** la nota de `anios_leche_valor` dice ahora «No hay equivalencias documentadas para el Noroeste prerromano [SIN DOCUMENTAR]; la tasa es equilibrio, no reconstrucción».

| N.º | Resultado (release, 100 × 10 y 200 × 4 de años malos) | Veredicto |
|---|---|---|
| E-M23 a) | hambre +0,8 % (≤ +2), muertes por hambre +2,8 % (146 frente a 142; ≤ +10) | cumple |
| E-M23 b) | con de dónde, 5 350 de 36 011 faltas de comida acaban en trato: 15 % (≥ 40) | **no cumple** |
| E-M23 c) | las casas que cambiaron por comida: 6,2 días de hambre en los 28 antes y 5,7 en los 28 después (5 322 tratos) | se informa |
| E-M19b | siembran menos 293 con y 309 sin (−5 %, ≤ +2); con de dónde, 12 de 81 faltas de simiente: 15 % (≥ 40) | **no cumple** b) |
| E-M7 | 2,95 tratos al año en años normales (2,5–20), 5,0 en años malos | cumple |
| E-M25 | 0 pérdidas de aprecio, 0 ruinas, 0 casas sin cabezas; 125 casas-año fuera del rojo dan más del 25 % de su ganado (se informa) | cumple |
| E-M24, E-M7b, E-M29 | sin cambios | cumplen |
| E-M9 | 28,4 ns por persona-día (≤ 30) | cumple, justo |

**Por qué b) no llega al 40 %:** casi todas las faltas «con de dónde» acaban en «no le interesa» (Xmín > Xmáx): la casa en rojo pide por su oveja más de lo que la otra está dispuesta a dar (≈ 15 000 en la corta), aunque a la otra le sobre algo por encima del margen. La definición de «hay de dónde» es amplia (basta 1 kcal por encima del margen): pasado a Roi.

## E3a-3 · P1338: «hay de dónde» con un sobrante de una semana (22-12, rama `claude/economia-e3b`)

- **La medida** (solo cuenta; no cambia lo que pasa ni ninguna huella): hay de dónde si la que pide tiene algo que dar por encima de su suelo **y** la casa con más sobrante de las que puede tratar (ni grado 1, ni pleito abierto, ni deuda vencida entre ellas, ni ya dio esa semana) tiene por encima de su suelo al menos **una semana de la falta**: en la comida, el mínimo entre lo que le falta y 7 días de su necesidad (una casa a la que faltan 4 días no necesita una semana); en la simiente, toda la simiente que falta; en el ganado, todas las cabezas que pide. Con un sobrante entre 1 kcal y eso, «casi de dónde».
- **Acaba en trato** esa semana o la siguiente (la misma casa, un trato por comida tras una falta de comida, o por simiente): `TradeStats::sourced_done` y `sourced_next`; la cuenta de la semana anterior es memoria derivada de la comida (`trade_pending_`), sin huella ni partida. Las negativas, por falta y motivo de la primera casa (`sourced_refused`).

| N.º | Resultado (release, 100 × 10 y 200 × 4 de años malos; 156 s) | Veredicto |
|---|---|---|
| E-M23 b) | con de dónde, 6 117 de 22 598 faltas de comida acaban en trato esa semana o la siguiente: **27 %** (antes 15 %); de las que no, la primera casa: «no le interesa» 17 433, «no vale la pena» 24, «no le sobra» 0. «Casi de dónde»: 14 017 | **no cumple** (≥ 40) |
| E-M19b b) | 15 de 48 faltas de simiente: **31 %**; «no le interesa» 33, «no vale la pena» 3. «Casi de dónde»: 29 | **no cumple** (≥ 40) |
| E-M23 a) | hambre +0,9 %, muertes 145 frente a 146 | cumple |

**Pasado a Roi** (P1338: si sigue bajo y la negativa es «no le interesa», la palanca es suya): la exigencia no se ha tocado. Ojo con la palanca del grado 2: de 3 076 tratos de la tanda corta, 3 055 son sin lazo y 21 de grado 2, así que bajar la exigencia del grado 2 apenas movería b).

## E3b · Lo que se ve (22-12, rama `claude/economia-e3b`)

- **Una sola definición del aprecio.** La casa como la ve el trueque (`detail::TradeHouse`, `FoodSystem::trade_houses`) y lo que vale cada cosa para ella (`Valuer`: `get_food`, `give_food`, `get_heads`, `give_heads`, suelos) salen de la semana de trueque a funciones que comparten la comida y la despensa. La refactorización no cambia nada: `galsim_economy_criteria --e3` da las mismas cifras antes y después (salvo el tiempo). `FoodSystem::trade_appraisals` da, para cada casa del día, el aprecio de recibir y de dar una unidad de cada cosa (`equivalencia_kg` kg de cada grano y las habas; una cabeza), si puede darla por encima de su suelo y si le falta (rojo o ámbar; la simiente aparte). Lo justo de cada casa se guarda el día de trueque (derivado, sin huella) para no contarlo dos veces (E-M9).
- **Lo que se suele dar** (`LarderSystem::quote`, al final de cada día de trueque y el primero tras encender o cargar; memoria derivada, `trade_table()`): la referencia es el grano (0–3) que más hay en el castro (para ese mismo grano, el siguiente); por casa, la razón de lo que pediría por darla (dar ÷ recibir la referencia) si puede darla y de lo que daría por tenerla (recibir ÷ dar la referencia) si le falta; la media geométrica de las dos medianas (`trade_rules::usual_rate`), o la mediana de todas si falta un lado; «no se sabe» con menos de 2 casas que la tengan. «O 3 cabras»: lo que más se cambió por ella en `equivalencia_semanas` (sucesos 100). La flecha, frente al día de trueque anterior (`equivalencia_flecha`; tras cargar, desde que se cargó), y su razón por este orden: llegó la siega; más casas a las que les falta (y sube); el grano del castro baja y una cabeza da menos grano.
- **El texto** (`trade_text.cpp`): `trueque` con la tabla y «LO QUE SE MUEVE (los últimos 28 días)» (tratos, la casa con hambre a la que nadie dio, préstamos y devoluciones de la E2); el parte con una línea por trato, tres o más de ganado por grano el mismo día en una («Tres casas cambian ganado por grano.»), y la casa con hambre sin trato una vez cada cuatro semanas; ninguna corta el tiempo; la ficha con «Este año ha dado…» (desde el 1 de enero; con confianza < 30, «algunas cabezas» y «algo de grano»). Con `--pruebas`, las medianas y, el día de trueque, Xmín, Xmáx, el punto medio, las exigencias y el aprecio de cada lado.
- **Datos:** `despensa.json` `equivalencia_semanas` 8, `equivalencia_flecha` 0,10 y `equivalencia_kg` 10 (el cesto de Iria), con su gemelo en `validar_datos.py`.
- **Frases nuevas [→ IRIA]** (las demás son las suyas de §17.13): «buscó quien le diera grano, y nadie tenía de sobra.» (la casa con hambre cuando nadie tenía; la de «nadie quiso» solo si alguien pudo), «… a cambio de unos 20 kg de mijo para sembrar.», «(a una casa le falta cebada)», «(a dos casas les faltan ovejas)», «(a dos casas les falta simiente de mijo)», «Este año ha dado unos 20 kg de grano por 2 ovejas (en verano)» (lo que dio quien dio grano), «Aún no se sabe: las casas no han tratado todavía», «Nada: ninguna casa ha cambiado ni prestado nada a otra.» y «casi nada de cebada». Sin «precio», «vender», «comprar», «valor», «mercado», «barato», «caro», «negocio» ni «ganancia».
- **Guion** `sim/tests/guiones/trueque.txt` (un año sin órdenes, semilla 42): pruebas `texto_trueque` (misma huella al repetirlo desde sus órdenes y con `galsim --agenda`) y `texto_trueque_guardar` (cortado en «# Mitad del año»).

| N.º | Resultado (release, `galsim_economy_criteria --e3 --comprobar`, 163 s) | Veredicto |
|---|---|---|
| E-M26 | 7 110 de 7 870 tratos caen a ±50 % de lo que se suele dar ese día (90 %); 25 sin tabla para esa cosa | cumple (≥ 70) |
| E-M6 | una oveja en grano, años malos (200 partidas): unos 12 kg el agosto del primer año y 17 kg en abril–mayo del siguiente: **0,68** (mediana por partida 0,71, P10 0,51, P90 1,00) | **no cumple** (1,5–3) |
| E-M6, palanca de §17.10 | `necesidad_sobra` 0,33 (copia de los datos): 0,62, y E-M23 b) baja al 21 % | peor: no se aplica |
| E-M9 | la comida, 19,9 ns por persona-día con el trueque (≤ 30); lo que se suele dar, unos 15 ns (callgrind: 3,9 M de 25,7 M instrucciones de la despensa en `galsim_bench --fundacion --despensa`; en reloj, contra un binario de la rama base, +20–25 ns, con dos binarios y otra sesión compilando); `trueque`, por debajo de 0,1 ms (200 seguidas no se notan en el reloj) | cumple |
| E-M29 | sin cambios | cumple |

**E-M6, pasado a Roi:** la oveja vale **más** grano en la primavera del año malo que en el agosto anterior, no menos. La lectura de la medida es la nuestra (el primer año de la tanda es el malo forzado: su agosto ya es el de la mala siega; la primavera, la del año siguiente); y la palanca que propone §17.10 lo empeora. Sin diagnóstico cerrado: es lo que dicen las casas con sus tramos, no un fallo de la cuenta (E-M26 dice que los tratos caen donde la tabla).

## E3b-2 · Iria y P1357–P1360 de Roi (`economia.md` §17.17)

- **Iria:** la columna «Se suele dar» no es una lista de precios: de grano por grano entre 0,8 y 1,25 de los mismos kilos, «más o menos lo mismo de escanda»; si no, una cifra por debajo de 100 kg y decenas por encima («unos 60 kg»); lo mismo en «· o …». Una cabeza solo si son tres cuartos o más.
- **P1357:** E-M23 b) y E-M19b b) ≥ 25 %. «No le interesa» partido en «no le alcanza para una cabeza» (corta lo que le sobra a quien da: `TradeStats::sourced_short`) y «no le compensa» (corta su exigencia: `sourced_no_gain`); solo medida.
- **P1358:** `exigencia_hambre` 1,00 en `comida.json` (con su gemelo del validador): la casa con hambre exige solo no perder, sin carácter ni ánimo; las piezas del par (grado 2, pleito, vencida) siguen y el suelo de 1 también. Cambia las partidas con trueque (no las huellas de oro, que van sin él).
- **P1359:** E-M6 compara la mediana de la oveja en grano en agosto–octubre tras la siega del año malo (primer año de la tanda de años malos) con la de agosto–octubre de los años normales (tanda corta); la primavera frente al agosto se informa. **P1360:** la palanca `necesidad_sobra` 0,33 nunca se aplicó: nada que quitar.

| N.º | Resultado (release, `--e3 --comprobar`) | Veredicto |
|---|---|---|
| E-M23 | a) hambre +1,0 % (antes +0,9), muertes 145 frente a 146; b) 6 229 de 21 583: **29 %** (≥ 25) | cumple: P1358 se queda |
| E-M23, «no le interesa» | comida: no le alcanza para una cabeza 527, **no le compensa 15 754 (97 %)**; simiente 12 y 21 | **a Roi** (pasa de la mitad) |
| E-M19b | b) 17 de 49: **35 %**; siembran menos 288 frente a 309 | cumple |
| E-M6 | agosto–octubre: unos 29 kg por oveja en años normales (928 partidas-año) y 12 kg tras un año malo (200): **2,37** (1,3–3); primavera frente a agosto 0,68 (se informa) | cumple |
| E-M24, E-M7, E-M7b, E-M26, E-M29 | 3,43 % / 5,33 %; 3,02 tratos al año; 20,1 frente a 18,3 %; 90 %; 0 de 20 | cumplen |
| E-M25 | 0 pérdidas, 0 ruinas; 1 casa de 18 696 años-casa sin cabezas, con hambre (permitido) | cumple |
| E-M9 | el trueque en la comida: 32,1 ns en la tanda entera (máquina cargada) y 26,1–40,0 ns en cinco tandas cortas (30 × 10 y 20 × 4); antes de P1358, 19,9–23 | **en el borde** (≤ 30): ruido de dos partidas distintas con y sin; volver a medir con la máquina libre antes de tocar nada |

## E3c · La mesa (26-12, rama `claude/economia-e3c`; `economia.md` §17.6–§17.8, P1131–P1135)

- **Órdenes** (`order_kind::kAskTrade` 910, `kLifeOffer` 912, `kLifeCounterAnswer` 913, `kLifeTradeAnswer` 914, `kLifeAskOffer` 915; `is_trade`, dentro de `is_economy`; 911 y 916–919 reservadas). Las aplica la comida al empezar su día (`FoodSystem::trade_order`, `food_trade.cpp`), con la casa de cada uno como la ve el trueque esa mañana (`table_week`: `houses()` + `trade_houses`, la misma definición que la semana de trueque y la despensa; la caché de lo justo se vacía después para que no llegue al trueque del día). Las cantidades van en **kg** (grano, habas y carne, con `kcal_kg_*` de la despensa: `larder_rules::class_kcal_per_kg`, una sola definición con los kilos de la despensa) o **cabezas enteras**. Una vida veta la 910 (`is_economy_common`) y la comida rechaza 912–915 fuera de Una vida (`kNotInMode`).
- **910 (El común):** destino = una persona de la casa A; p0 = una de la casa B; p1 = lo que da A; p2 = lo que recibe A; p3 = cuánto recibe A. Los «no» seguros (`FoodSystem::errand_trade_block`, la misma función para el texto y `on_order`): grado 1, pleito abierto, deuda vencida entre ellas, A sin lo que da por encima de su suelo, B sin lo que se pide de sobra, y una 910 por par y semana (leída del registro: los 100 y 101 con origen `kErrand` de la semana; el 101 lleva ahora el origen en los bits 40–42). A escucha con `errand_trust` (el `yes_chance` de las zonas; flujo `TRDE` propósito 2 por orden y día). Si escucha: Xmín de B y Xmáx de A con sus exigencias (`trade_demand`, la misma función que la semana) y el punto medio con la Palabra de quien encabeza. La ofensa: si lo más que daría A vale para B menos de `ofensa` (0,6) de lo que B da, o si lo que recibe A vale para A menos de `ofensa` de lo menos que pide B; la casa ofendida pierde `confianza_ofensa` (1) de confianza en ti: suceso 48 con `prestige_code::kTradeOffended` (25, importe 0) que aplica el prestigio el mismo día con `trust_cause::kTradeOffended` (14). Sin prestigio (P1137). El trato: suceso 100 con origen `kErrand`, y no cuenta en el tope de la semana.
- **912/915/913 (Una vida, la mesa):** destino = una persona de la otra casa (no la persona llevada: no caben cinco datos); 912 p0–p3 = lo que das, cuánto, lo que pides, cuánto; 915 p0–p2 = lo que das, cuánto, lo que querrías; 913 p0 = 1 la tomas / 0 la dejas. **La respuesta es en el acto**, como la 903 (el texto la lee del día rehecho con la orden), no «al día siguiente en una charla que corta» (§17.7): ver las lecturas para Roi. Por orden: grado 1, pleito abierto o deuda vencida (respuestas de §17.4); sin paciencia, «Lo dejamos aquí.»; no le sobra lo que pides (por encima de su suelo); lo que das ya le sobra (necesidad ×0,5: «Ovejas tenemos.»); se ofende (lo que das vale para ellos menos de `ofensa` de lo que piden dar; −`confianza_ofensa` con un suceso `kTrustChange` de causa 14, sin sumar en la asamblea como las causas 7–10, y una vuelta más); acepta si lo que recibe ≥ lo que da × su exigencia (suceso 100, origen `kOffer`); si no, **contraoferta**: con grano de ellos, el punto medio entre lo menos que querría tu casa (su propia exigencia) y lo más que darían; con cabezas de ellos, lo menos de lo tuyo que piden por ellas (punto medio con lo más que daría tu casa) y, si no llega con lo que tenéis, **una segunda cosa tuya** (la que más valoran por unidad: «Si añadís una cabra, sí.»); si nada llega, «Por eso no os podemos dar nada.». La contraoferta vive solo ese día (derivado, `table_counter`); la 913 la toma (comprueba que aún se puede) y hace el trato. 915 contesta siempre con contraoferta (no ofende). Si no encabezas (ni eres la pareja de quien encabeza), 912 solo sale si a tu casa le conviene por su regla (si no, `kDeclined`) y la contraoferta la toma o la deja quien encabeza con su regla; 913 y 915 son de quien encabeza.
- **La paciencia** (`table_patience`), **sin estado**: `paciencia_base` 3, −1 si quien encabeza la otra casa es celosa, +1 con lazo de grado 2, +1 si la Palabra de tu persona llega a `palabra_paciencia_nivel` (5, «Trato justo» de `habilidades.md`), entre `paciencia_min` 2 y `paciencia_max` 4; cada respuesta a una 912 o 915 de la semana (`día / 7`, como el trueque) gasta una vuelta y la ofensa otra, contadas de los sucesos 102 de la semana. Al agotarse, la última respuesta lleva «Lo dejamos aquí.» (bit 62 del 102) y las siguientes de la semana son `kEnough`.
- **El trato de la semana a tu casa (P1133):** en `trade_week`, si la casa que da es la de la persona llevada (`led_in`), el primero del día es suyo (`FoodSystem::life_offer`, derivado del día como `life_ask`): si encabeza (o es la pareja), el trato **solo se hace con su «Trato hecho.»** (914 p0 = 1; sin respuesta o con «Por eso, no.», la casa que pide prueba con la siguiente, sin coste); si no encabeza, su palabra pesa en la exigencia de quien encabeza (÷ `consejo_si` 1,3 o ÷ `consejo_no` 0,7, los de la E2). La vida lo lee el mismo día como abordaje **`approach_code::kTrade` (8)**, en casa (franjas 0 o 2), que corta; quien viene es quien encabeza la casa que ofrece. Suceso 102 con `trade_how::kToYou` o `kAdvice` y la respuesta (`kYes`, `kNo`, `kUnanswered`, `kAccept`); el 100 lleva origen `kAnswer` si su palabra contó.
- **Si es tu casa la que tiene la falta y la encabezas**, el trato de la semana no sale solo: suceso 102 `kHeard` (sujeto = quien encabeza la casa con más sobrante de lo que os falta; lo que les sobra y lo que les falta que tu casa podría dar), una vez por semana, que `sabes` dice como «Dicen que a los de {X} les sobran {ovejas} y les falta {cebada}.».
- **Suceso 102 `kTradeOffer`** (`offer_value::pack`: respuesta `trade_reply` 0–15, de qué va `trade_how`, lo que da tu casa y cuánto, lo que recibe y cuánto, una segunda cosa y cuánto, «Lo dejamos aquí»; cantidades en kg o cabezas). El 103 sigue reservado: no hizo falta.
- **Estado:** ninguno nuevo. Lo de la semana sale del registro (102 y 100/101 con origen); la contraoferta, las 914 del día y la oferta a tu casa son derivados del día (se vacían al cargar). No cambia el formato de la partida ni la huella de nada que no use las órdenes nuevas.
- **Datos nuevos** (con sus gemelos del validador): `comida.json` `ofensa` 0,6, `confianza_ofensa` 1, `paciencia_base` 3, `paciencia_min` 2, `paciencia_max` 4, `palabra_paciencia_nivel` 5 y `espera_trueque_vida_dias` 0 (la palanca de E-M27, apagada); `despensa.json` `mesa_horquilla` 0,35. No añado `cesto_kg` ni `carga_kg` (§17.8): el texto ya dice las medidas con `measure_words` de la E2d (banco §20), una sola definición; la tabla de Iria de §17.13 («cesto y medio», «carga y media») no coincide del todo con esa (de 20 a 44 kg, «una carga»): **[→ IRIA]** cuál queda.
- **El texto** (`table_text.cpp`): `cambiar <casa> <casa> <cosa> por <cuánto> <cosa>` (910, con los «no» seguros dichos antes de mandarla y la línea del parte del 101 de tu encargo), en Una vida `mesa [<casa>]` (lo tuyo exacto y lo que vale para ellos en días de su comida con ±`mesa_horquilla`; sin casa, las casas con las que puedes tratar), `ofrecer`, `tantear`, `aceptar` y `rechazar` (913), `responder 1|2` en la franja del trato que os ofrecen (914), la línea de `sabes` y la ayuda. `decide` no junta dos 912/913/915 del mismo día (cada vuelta cuenta); `TextGame::load` acepta 912–915 en las decisiones. La línea del parte de un 100 de la mesa añade la segunda cosa de la contraoferta (leída del 102).

### Lecturas para Roi (provisionales)

1. **La respuesta de la mesa es en el acto**, no al día siguiente con una charla que corta (§17.7). Así funciona ya la 903 y deja negociar varias vueltas en una tarde; para el «al día siguiente» haría falta otro abordaje y que la contraoferta viviera de un día para otro (estado). Si lo quieres al día siguiente, dímelo y es una etapa más.
2. **La contraoferta vive solo ese día.** Al día siguiente hay que volver a ofrecer (otra vuelta).
3. **El trato de la semana a tu casa espera tu respuesta: sin ella no hay trato.** Con eso, la casa que pide vuelve cada semana que le sigue faltando: E-M27 no cumple (abajo). La palanca que propongo es la de la E2 (`espera_pedir_vida_dias`, 61): la misma casa no vuelve a ofrecer a la tuya hasta pasados esos días. Está programada (`espera_trueque_vida_dias`) y apagada.
4. **«Si en la semana ya hay una charla que corta de esa casa, va dentro de ella» (P1133)** no está: el abordaje del trato corta siempre.
5. **Lo que sabes de la otra casa en la mesa** es una horquilla fija de ±35 % sobre lo que vale para ellos (sin sorteo); «saber lo que les falta» por un rumor o un pariente (§5.1) no está.

### Medidas de la E3c (release; máquina compartida y cargada)

| N.º | Resultado | Veredicto |
|---|---|---|
| E-M5 | `galsim_economy_criteria --e3c --comprobar` (20 partidas de Una vida, 100 vueltas: vende una cabeza con «tantear» + «aceptar» a la siguiente casa del círculo que tiene grano de sobra y la recompra con lo que le dieron a la siguiente que tiene esa especie de sobra): lo que gana su casa desde la vuelta 10 frente a la misma semilla sin jugador, **−37,5 %** de media (la que más, −0,0 %; la que menos, −74 %); 285 ventas, 119 compras, 30 «Lo dejamos aquí». El círculo **pierde**: cada casa valora por su necesidad, así que por una cabeza que le sobra da poco grano y por una que le falta pide mucho | cumple (≤ 5 %) |
| E-M27 | `galsim_life_criteria --semillas 40 --anios 2 --trueque` (sin responder nunca): **2,05 ofertas a su casa al año de media, 20 en el peor año** (≤ 2 y ≤ 4); la misma casa vuelve cada semana que le sigue faltando, y unas casas detrás de otras | **no cumple** (a Roi) |
| E-M27, palanca | `espera_trueque_vida_dias` (tras una oferta a su casa, ninguna otra hasta pasados esos días; probé primero por casa: 61 días por casa da 0,76 y 9, no basta): 61 días, **0,46 y 3**; 91 días, 0,41 y 3 | cumple con 61 (apagada: es de Roi) |
| E-M27, CH12 | `--charla --semillas 40 --anios 2` con y sin `--trueque`: CH12 2,07 sin trueque y **2,06** con él (verano 2,57 y 2,58) | cumple (no empeora) |
| E-M28 / E-M29 | El común sin las órdenes nuevas da **lo mismo byte a byte**: `trueque.txt` de antes, con el binario de la rama base y con el de la E3c, la misma salida y la misma huella (`ca9647d1b1f5407b`); la semana de trueque solo cambia si la casa que pide o la que da es la de la persona llevada de Una vida | cumple (nada que medir de nuevo en El común) |
| E-M9 | La mesa: 200 «mesa <casa>» seguidas añaden unos 0,1 s (≤ 0,5 ms cada una; cada una valora todas las casas veinte veces); en El común, la semana de trueque añade una comprobación `led_in` por petición y por casa, que sale al primer `if` | cumple (≤ 1 ms; sin callgrind) |

### Huellas

Ninguna huella de oro cambia (el trueque va apagado en ellas). Cambian, a propósito, las partidas de Una vida con el trueque encendido (`galsim_texto` en Una vida) cuando la casa de la persona llevada tiene una falta y la encabeza (el trato de la semana ya no sale solo, y queda un 102 de lo que se oye) o cuando el trato de la semana le cae como la que da (espera su respuesta): `se_ve/respuestas` (semilla 42) y `se_ve/charla_grupos` (semilla 1, Camalus, que tiene falta desde el segundo día) corren ahora con `--sin-trueque`. `texto_trueque` lleva dos encargos 910 y sus agujas nuevas (una de E3b cambia de estación: «Este año ha dado unos 20 kg de grano por 2 ovejas (en invierno)»).

### Pruebas

`test_table.cpp` (la mesa responde por la regla: acepta, se ofende con la causa 14 y dos vueltas, contraoferta tomada con la 913, «Lo dejamos aquí» al acabar la paciencia, guardar a media semana → cargar → seguir idéntico y la misma huella con las mismas órdenes; cada modo veta las órdenes del otro; la 910 hace trato o «no» con su origen, una por par y semana, la ofensa y el determinismo; el trato de la semana a su casa espera su 914 y se hace con «Trato hecho.»). Guion `mesa.txt` (prueba `texto_mesa_vida`: de corrido, repetido desde sus órdenes y por `galsim --ordenes`, y cortado en «# Mitad» con las vueltas del día abiertas) y los «se ve» `trueque_cambiar`, `mesa_vueltas`, `mesa_oye` y `mesa_trato_semana`. Sin estado nuevo, no hay cargador nuevo para `test_robustness.cpp` (los datos nuevos van con los de siempre).

### Frases nuevas de Antía [→ IRIA] (las demás son las de §17.13)

- En boca de la gente (la mesa): «Por {una oveja}, {dos cargas} de {cebada}; menos no.» (piden más de lo tuyo por sus cabezas) · «{Ovejas} no nos sobran.» (el plural de «Cebada no nos sobra.») · «Con lo que hay entre nuestras casas, ahora no.» (pleito abierto) · «Primero hay que arreglar lo que se dejó.» (deuda vencida entre las dos, sin decir «deuda») · «Por eso no os podemos dar nada.» (nada llega) · «Como queráis.» (dejas su contraoferta) · «Hecho. Mañana os llevamos {las ovejas}.» (la de Iria con cabezas) · «Hecho. Mañana os traemos {la oveja}.» (cuando son ellos los que traen, el trato a tu casa) · «Nos falta simiente de {mijo}. ¿Nos daríais…?» y «Nos faltan {ovejas}. ¿Nos daríais…?» (las otras faltas del trato a tu casa).
- Tuyas: «Os damos {una oveja} por {medio cesto de cebada}.» · «Así no.» (rechazar).
- Narración de Una vida: «{Cabeza} hace el trato con ellos.» / «{Cabeza} no hace el trato.» (tras tu consejo) · «{Cabeza} acepta.» / «{Cabeza} no lo acepta.» (la contraoferta, si no encabezas) · «Dice {cabeza}: «Os damos …»» · «La casa de {X} ya lo dejó aquí esta semana.» · «Tu casa no tiene tanto para dar.» · `mesa`: «LA MESA CON LA CASA DE {X} · aguantan 3 vueltas esta semana» (o «una vuelta más», «ya lo dejaron aquí esta semana»), «Para ellos (de cada uno o cada cesto)», «unos 3–7 días de su comida», «menos de un día de su comida», «Las casas del castro (escribe «mesa <casa>»):», «(familia: entre vosotros no se cambia, se presta)», «(aceptar o rechazar: es lo último)» · `sabes`: «Dicen que a los de {X} les sobra grano.» y «… y les faltan {ovejas}.».
- Voz del organizador (El común, con kilos): «Mañana se lo propones a la casa de {A}: que cambie con la de {B} {ovejas} por {25 kg de cebada}. Lo que da lo ponen ellas; puede que no te escuche, y si a una le parece poco, se ofenderá contigo.» · «La casa de {A} y la de {B} son familia cercana: entre ellas no se cambia, se presta («prestar»).» · «… tienen un pleito abierto: no tratarán.» · «Entre … hay una deuda vencida: no tratarán.» · «Esta semana ya les propusiste un trato a esas dos casas.» · «La casa de {A} no tiene {ovejas} de sobra para dar.» · «La casa de {B} no tiene de sobra {…}.» · en el parte: «la casa de {A} no te hizo caso: no habló con la de {B} de ningún trato.», «a la casa de {A} le pareció poco lo que le daba la de {B}, y se ofendió contigo.», «la casa de {B} y la de {A} hablaron de un trato y no se pusieron de acuerdo.» · la ayuda de `cambiar`, `mesa`, `ofrecer`, `tantear`, `aceptar` y `rechazar`.
- Las medidas: `measure_words` (banco §20: de 20 a 44 kg, «una carga») frente a la tabla de §17.13 («cesto y medio», «carga y media»): cuál queda.

Sin «precio», «vender», «comprar», «mercado», «valor», «barato», «caro», «negocio» ni «ganancia» (los «se ve» lo comprueban con `~`).

### Revisión de Iria de la E3c (26-12-2026)

**Veredicto: apta con tres cambios de palabras, ya aplicados. Sin veto.** Nada suena a mercado: no hay moneda, ni precio, ni medida única. Cada casa valora lo que le dan por su propia necesidad. «Para ellos» va en días de *su* comida, y eso cambia de una casa a otra: es el aprecio, no un patrón de valor. Encaja con la decisión 0064 (33) y con `intercambio-y-trueque.md`. Lo de «semana», «vueltas» y «mesa» va en la voz del juego, no en la de la gente: vale.

**Frases, una a una:**

- **En boca de la gente:**
  - Aptas: «Por {una oveja}, {…} de {cebada}; menos no.», «{Ovejas} no nos sobran.», «Con lo que hay entre nuestras casas, ahora no.», «Por eso no os podemos dar nada.», «Como queráis.», «Hecho. Mañana os llevamos {las ovejas}.», «Hecho. Mañana os traemos {la oveja}.», «Nos falta simiente de {mijo}. ¿Nos daríais…?» y «Nos faltan {ovejas}. ¿Nos daríais…?».
  - **Cambiada:** «Primero hay que arreglar lo que se dejó.» → **«Primero hay que arreglar lo que quedó sin devolver.»** «Lo que se dejó» se lee también como «lo que quedó a medias», y no dice de qué casa a cuál. La nueva sirve en los dos sentidos y sigue sin decir «deuda».
  - **Cambiada (concordancia):** con las habas, «Habas no nos sobra.» → **«Habas no nos sobran.»**. Lo mismo en `sabes`: «les sobran habas» y «les faltan habas».
- **Tuyas:** «Os damos {una oveja} por {…}.» y «Así no.»: aptas.
- **Narración de Una vida:** aptas todas: «{Cabeza} hace el trato con ellos.» y su negativa, «acepta» y «no lo acepta», «Dice {cabeza}: …», «ya lo dejó aquí esta semana», «Tu casa no tiene tanto para dar.», la cabecera de `mesa` con sus vueltas, «Para ellos (de cada uno o cada cesto)», «unos 3–7 días de su comida», «menos de un día de su comida», la lista de casas, «(familia: entre vosotros no se cambia, se presta)», «(aceptar o rechazar: es lo último)» y las dos de `sabes`.
- **Voz del organizador (`cambiar` y el parte):** aptas todas. Los kilos exactos y «deuda vencida» o «pleito abierto» valen aquí (37a).

**Las medidas: manda la tabla de §17.13, que es la de la guía de habla §4.2.** La del banco §20 (de 20 a 44 kg, «una carga») era más gruesa. En un préstamo no se notaba, pero en la mesa sí: una oferta de 25 kg y una contraoferta de 40 se decían igual. Lo dejo en una sola definición, `measure_words`, para los préstamos y los tratos, con estos cortes:

- menos de 3 kg, «un poco»;
- de 3 a 7 kg, «medio cesto»;
- de 8 a 12 kg, «un cesto»;
- de 13 a 17 kg, «cesto y medio»;
- de 18 a 22 kg, «dos cestos»;
- de 23 a 37 kg, «una carga»;
- de 38 a 52 kg, «carga y media»;
- desde 53 kg, cargas enteras.

He movido el paso de cestos a cargas de 25 kg a 23 kg para no tener que decir «dos cestos y medio». Los nombres y los kilos siguen siendo [RECONSTRUCCIÓN] y `equilibrio`. He puesto los mismos cortes en la guía §4.2 y en la fila `{cantidad}` del banco §20; `charla.json` no cambia. No hacen falta `cesto_kg` ni `carga_kg`.

**Para Antía (baja, sin tocar):**

1. **Contraoferta igual a la oferta.** Si la contraoferta redondea a las mismas palabras que la oferta («un cesto» frente a «un cesto»), suena absurda. Propuesta: en ese caso, «algo menos de {un cesto}» (con «más no») o «algo más de {un cesto}» (con «menos no»).
2. **Más de nueve cargas.** Por encima de unos 285 kg, el texto se queda en «nueve cargas». Propuesta: «más de nueve cargas».
3. **«Carne» en lugar de «grano».** En `kNoSpare`, si alguna vez llega `kGrain`, `kCropCapital` dice «Carne». Hoy no se alcanza desde la mesa.

**Comprobado:** compila (`galsim_texto` y `galsim_cli`, debug), y pasan los 108 casos de `texto_se_ve|texto_mesa|texto_trueque|deuda|prestar`. Cambian a propósito `mesa_vueltas`, `mesa_trato_semana` y `texto_mesa_vida`, que ahora dicen «cesto y medio».

### Remate de la E3c (Antía, 26-12-2026)

- **P1644:** `espera_trueque_vida_dias` = 56 en `comida.json`. E-M27 con 100 semillas (`galsim_life_criteria --semillas 100 --anios 2 --trueque --comprobar`, sin responder nunca): **media 0,35 al año, peor año 4 (cumple, justo)**, en 200 años; decide ella 71. Se queda en 56.
- **P1647:** al lado, sin juzgar: años con 0 ofertas 155 · 1: 27 · 2: 11 · 3: 6 · 4: 1 · 5 o más: 0.
- **CH12** (`--charla --semillas 40 --anios 2`): 2,07 de media con `--trueque` (verano 2,60, invierno 2,48) y 2,07 sin él (2,57 y 2,48). Cumple; no empeora.
- **QC7** no cumple en esa tanda (415 de 417), **también sin `--trueque`**: no es de la E3c (a Roi).
- **P1645:** al dar la contraoferta, la pista dice que vale para hoy.
- **Iria 1:** si la contraoferta de la misma cosa redondea a las palabras de la oferta, «algo menos de …» («más no») o «algo más de …» («menos no») (`TextGame::counter_amount`). Con «un poco», «casi nada de …» y «un poco más de …». Por encima de nueve cargas no se afina.
- **Iria 2:** desde 285 kg, «más de nueve cargas» (`measure_words`, también en los préstamos).
- **Iria 3:** `kGrain` dice «Grano» en «… no nos sobra.» y en «… tenemos.» (`crop_capital`).
- **El parte de `cambiar`** (con P1643): el «no» de un encargo 910 va al bloque 2, sin juntarse con «buscó quien le diera grano»; el trato que sale de un encargo va al bloque 3 (lo que cambia) y nunca entra en «Tres casas cambian ganado por grano».
- **Cambian a propósito:** `se_ve/mesa_vueltas.esperado` (la pista nueva) y `guiones/mesa.txt`. Con la espera, la oferta de Camalus llega ocho semanas después, el 10 de enero, y no una semana después: se añaden 129 «seguir». Su prueba `texto_mesa_vida` mantiene las mismas agujas. Ninguna huella de oro cambia.

**Frases nuevas [→ IRIA]:**

- «(aceptar o rechazar: vale solo para hoy)» y «(aceptar o rechazar: es lo último, y vale solo para hoy)». Las dos van en la voz del juego, no en boca de la gente. Si prefieres que lo digan ellos, sirve «Si no, mañana lo hablamos otra vez.», la frase de Roi.
- «casi nada de {cebada}» y «un poco más de {cebada}»: la contraoferta igual a la oferta cuando la cantidad es «un poco».

#### Iria, 26-12

- **La pista de la contraoferta: se queda en la voz del juego, tal cual.** «(aceptar o rechazar: vale solo para hoy)» y «(aceptar o rechazar: es lo último, y vale solo para hoy)», **aptas**. La de Roi, «Si no, mañana lo hablamos otra vez.», es buena frase, pero promete algo que la mesa no siempre da: con la última vuelta («es lo último») o con la paciencia de la semana acabada, mañana no se habla otra vez, y la gente diría algo falso. Además, en boca de la casa suena a regateo de feria (volver a la carga al día siguiente), que es justo lo que la mesa evita. Lo que es de la regla del juego (cuánto dura la oferta) va entre paréntesis, como «(familia: entre vosotros no se cambia, se presta)».
- **Con «un poco»: cambiada una.** «casi nada de {cebada}» → **«un poco menos de {cebada}»**. En boca de la gente, «Por una oveja, casi nada de cebada; más no.» suena a desprecio por lo que ofreces, y la mesa no se ofende con esas palabras (la ofensa tiene sus frases). «Casi nada» vale en la despensa (E3b), que es la voz del juego, no aquí. **«un poco más de {cebada}», apta**: hace pareja con la nueva. Cambiado en `TextGame::counter_amount` (`table_text.cpp`) y en su prueba de `test_text_lend.cpp`; ningún `.esperado` lleva esas palabras.
