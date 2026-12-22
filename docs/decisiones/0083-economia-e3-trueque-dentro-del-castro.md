# 0083 · Economía E3: el trueque dentro del castro (técnica)

- **Fecha:** 2026-12-22
- **Quién decide:** Antía (programación), sobre el encargo de Roi en `docs/diseno/economia.md` §17 (P1121–P1137), con la revisión de Iria (§17.13), la respuesta de Roi (§17.15) y la decisión 0080 del director (44a: los parientes se prestan, las demás casas truecan).
- **Rama:** `claude/economia-e3`. Etapa **E3a** (el núcleo) hecha; **E3b** (lo que se suele dar, `trueque`, el parte y la ficha) y **E3c** (la mesa de Una vida, órdenes 910 y 912–915) quedan para las siguientes sesiones.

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
