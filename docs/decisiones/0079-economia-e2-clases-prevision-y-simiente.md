# 0079 · Economía E2: comida por clases, previsión de la cosecha y simiente por cultivo (técnica)

- **Fecha:** 2026-12-19
- **Quién decide:** Antía (programación), sobre el encargo de Roi en `docs/diseno/economia.md` §16 (P1057–P1090) con la revisión de Iria (§16.13) y la respuesta de Roi (§16.14).
- **Rama:** `claude/economia-e2`. Etapas de §16.10 hechas: **E2a** (las clases), **E2b** (la previsión), **E2s** (la simiente por cultivo). **E2c** (ayuda y deuda) y **E2d** (lo que hace el jugador) quedan para la siguiente sesión (ver «Lo que queda»).

## E2a · Las ocho clases

- **Estado nuevo:** `FoodSystem::Share::classes` (8 × `int64`, kcal; `food_code::kClass…`: las cinco de cultivo con el código del cultivo, carne 5, leche 6, del monte 7). **Invariante:** la suma de las clases de cada parte es su `food`, al entero. Lo comprueba un `assert` por casa y día en debug y E-M18 en la herramienta.
- **Una sola aritmética** (`food_classes`, funciones puras en `food.hpp`): `take_eat` (el orden al comer de P1062: leche, carne, del monte, habas y las cuatro de grano a partes), `take_share` (a partes, con el resto uno a uno a los códigos más bajos), `take_give` (grano y habas a partes, luego el orden al comer: lo que se da o se presta), `add_mix` y `split`. `mul_div` hace `a × b / c` sin desbordar (camino rápido de 64 bits; si no cabe, 128 bits a mano: MSVC no tiene `__int128`).
- **Lo que sale se cuenta sobre el total, como antes, y luego se quita de las clases** (P1061): lo comido, las fiestas y la simiente que sale de la comida (primero del grano de ese cultivo), con el orden al comer; las pérdidas del almacén, a partes en todas (P1087); la reserva, a partes del grano (§16.2); lo que regala la ayuda de P118 y los conflictos, con `take_give` (la bellota de la ayuda llega como «del monte» y la reserva como grano con la mezcla de la fundación).
- **El reparto entre los miembros** sigue siendo el de siempre para `food` (así el libro y las muertes no cambian), y las clases se reparten después en proporción con `split`, con la suma de cada parte igual a su `food`.
- **Mezcla de la fundación** (`FoodSystem::founding_mix`, millonésimas; P1088): superficie de partida × rendimiento (uno solo para todos los cultivos), habas a la mitad y lo quitado al grano a partes; carne, leche y monte a 0. La usan la fundación, quien llega de un castro sin comida y la carga de una partida de antes de E2a.
- **Partida guardada:** la sección final del bloque de la comida pasa de 2 a **3** (la 2 y, detrás, las clases de cada parte). Un bloque de antes (sección 1 o 2, o sin sección) carga con su `food` repartido con la mezcla. Al cargar se rechaza una parte cuyas clases no sumen su `food`. Prueba con un bloque de sección 2 hecho a mano en `test_food.cpp`.
- **Huellas:** las clases entran en la huella de la comida, así que cambian todas las partidas con comida. **La de oro de la fundación:** `0x76CE1B238171D744` → `0x8D094B20DE556435` (sin zonas, `0x0CAF4C0C4B15555C` → `0xFDB1C2926DD59932`). **Nada más cambia:** el `FoodLedger`, las muertes y todos los sucesos salen idénticos a `main` en 200 semillas × 10 años y 200 × 4 de años malos (E-M18; programa de comprobación enlazado a las dos bibliotecas, compilado aparte: misma huella del libro y del registro en las 400 partidas).
- **Lo que se ve:** la ficha de `despensa <casa>` lleva una línea «de qué:» (kilos de escanda, cebada, mijo, panizo, habas y carne; la leche y lo del monte en días de la casa) y la bellota en kilos (`kcal_por_kg_bellota`); en la tabla, la columna Bellota en kilos. Los kcal por kilo de cada clase están en `despensa.json` (solo para enseñar), con certeza y fuente (§16.13); la carne usa la media de `kcal_por_kg_carne` de `comida.json`.
- **La leche que sobra (P1086):** en E2a se queda como antes. `FoodSystem::milk_spare_today()` (derivado) dice cuánta leche del día queda sin comer: **6,4 % de la leche** en la tanda corta (30 semillas). Es más del 1 % de §16.2: cuando E2c la eche a perder, cambiará el equilibrio. Sale casi todo de casas que racionan con poca comida y comen menos que la leche que entra. Pasado a Roi.

## E2b · La previsión de la cosecha

- **`FoodSystem::forecast_factor(mundo, castro, cultivo)`**, función pura de lo visto: los sucesos A–G cuyo día ya pasó en este año agrícola se saben; los demás pesan con su probabilidad de `clima.json` en dos ramas (año lluvioso o normal), con la rama pesada por lo visto (Bayes, a partir de la probabilidad estacionaria); el temporal local, sabido para el castro después de su día; el ruido de la casa (`crop_noise`) en nueve partes iguales de la normal. Percentiles `prevision_percentil_bajo` y `_alto` (10 y 90). Se guarda en una caché derivada por castro (año, sucesos vistos y temporal), que se vacía al cargar; nunca entra en la huella. La lluvia en la siega (E) se cuenta «si se siega a tiempo» (con todos los brazos).
- **`FoodSystem::harvest_forecast(mundo, castro, miembros, m², cultivo)`**: kilos segados entre lo bajo y lo alto, los kcal de lo bajo que van a la comida (con la simiente que se aparta) y la palabra (buena desde `prevision_buena` 1,05, normal desde `umbral_escasez`, floja desde `umbral_anio_malo`, mala por debajo). Lleva el factor de la primera cosecha del monte de la casa.
- **Lo justo con la previsión (P1064):** `sown_floor` descuenta ya el percentil 10 de la previsión (una sola definición con lo que se ve), en vez de `umbral_anio_malo` sin ruido. **Leche y carne previstas (P1065):** con las cabezas de la casa, la leche de los días que quedan hasta la siega grande y la carne de los días de sacrificio que caen antes (con la tasa del plan del castro, `herd_view`, leída una vez por semana y solo si hay un sacrificio antes de la siega), × `prevision_ganado_bajo` 0,8. **`parte_de_fuera` = 0.**
- **Lo que se ve:** en la ficha, una línea por cultivo en el campo («Escanda en el campo: se espera entre 900 y 1300 kg (si se siega a tiempo) · buena»), con el redondeo de la confianza; con menos de 30, la horquilla abierta un 35 % por cada lado y «?». La línea de lo justo dice también lo descontado de la leche y la carne. Con `--pruebas`, las kcal.

## E2s · La simiente por cultivo

- **`simiente_kg_ha`** en cada cultivo de la comida de `cultivos.json` (objeto con `valor`, `rango`, `certeza` y `fuentes`; Columela II 9–10 como analogía, §16.13): escanda 150, cebada 120, habas 160, mijo y panizo 8. Lo lee `load_food` (`seed_doses_from_json`, con su regla en `check_crops` y su caso en `test_robustness.cpp`). **Una sola definición:** `FoodData::seed_kg_per_ha(cultivo)` para la siembra, la simiente que se aparta en la siega (`crop_yield`), la de la fundación, el suelo de la simiente comestible del dilema 1 y lo justo de la simiente de la despensa. Sin el campo, el 1:5 de siempre.

- **Huellas de E2s:** la de oro de la fundación `0x8D094B20DE556435` → `0xBBBF106FB800CC59` (sin zonas, `0xFDB1C2926DD59932` → `0x6703EB596C805012`); las de `test_construction`, `test_needs` y `test_skills` también. La prueba de las muertes violentas de la defensa 4a (`test_defence.cpp`) usa las semillas 1–5 y 13: con la simiente nueva ninguna de las seis primeras tenía una (son raras, W4).

## Medidas (release; `galsim_economy_criteria --e2`: 100 × 10 y 100 × 4 de años malos; `galsim_food_criteria --semillas 200 --pares 500`)

| Criterio | `main` (E1c) | E2a | E2b | E2s | Objetivo |
|---|---|---|---|---|---|
| E-M18 clases = comida | — | 0 fallos en 4,4 M días-casa; libro y sucesos idénticos a `main` en 400 partidas | igual | igual | 0 |
| E-M17 dentro de la horquilla a 60 / 30 / 7 días | — | — | 84,4 / 79,3 / 79,7 % | 84,3 / 79,4 / 79,7 % | 75–90 % |
| E-M17 anchura a 7 días ÷ a 60 | — | — | **71 %** | **72 %** | ≤ 60 % |
| E-M14 agosto y septiembre − marzo | +5,9 (26,0 / 24,7 / 20,1) | igual | +1,4 (22,0 / 20,8 / 20,6) | +0,7 (13,4 / 12,4 / 12,7) | ≤ +5 |
| E-M14 rojo en años normales, peor mes | 19,8 %, 26,0 % | igual | 20,8 %, 25,3 % | 12,7 %, 15,8 % | ≤ 25 %, ≤ 35 % |
| E-M2 | 99,9 % | igual | 99,9 % | 99,9 % | ≥ 90 % |
| E-M2b (verdes con hambre) | 0,0 % | igual | 0,0 % | 0,0 % | ≤ 5 % |
| E-M2c el 1-III / 1-IX / 1-XII | 62,9 / 44,3 / 81,8 % | igual | 58,5 / 50,1 / 62,8 % | 62,1 / 48,0 / 62,2 % | ≥ 25 % |
| E-M3 verde < ámbar < rojo | 53,9 < 85,5 < 91,4 | igual | **54,0 < 93,0 ≮ 92,6** | 36,0 < 81,8 < 92,1 | ordenado |
| E-M9 despensa (ns por persona-día) | 57,9 | 57,9 | 64,2 | 64,2 | ≤ 80 |
| C1a producido ÷ necesario | 0,921 | 0,921 | 0,921 | **0,986** | 0,85–1,05 |
| C1b semanas de reserva | 13,8 | 13,8 | 13,8 | **16,6** | 10–18 |
| C3a año malo frente a normal | +46,4 % | igual | igual | +46,8 % | +30 a +150 % |
| C3b exceso en < 5 y > 60 | 71,5 % | igual | igual | 73,7 % | ≥ 60 % |
| C3d escasez frente a normal | +20,3 % | igual | igual | +20,8 % | 0 a +25 % (se informa) |
| Leche que sobra al final del día (P1086) | — | 6,4–7,9 % | 7,9 % | 7,7 % | se informa; > 1 % ⇒ a Roi |

- E2a no cambia nada del equilibrio (es la misma partida); E2b solo cambia lo que ve la despensa; E2s cambia la partida. Las zonas (Z1–Z13, 50 × 2 y 20 largas) cumplen antes y después de E2s con las mismas cifras salvo ruido; el ganado (`galsim_herd_criteria --solo base`, 100 × 50) acaba en 141 % → 142 % del de partida y 101 % por boca en los dos.
- **Coste** (`galsim_bench --fundacion --perfil --despensa`, el mejor de tres, con otra sesión compilando): la comida pasa de 188 a 207 ns por persona-día (+19, tope 600) y la despensa de 62 a 73 (tope 80). Lo que más costaba en la despensa nueva era la dosis de simiente calculada con una división cada vez (ahora se guarda al cargar) y un bucle por día hasta la siega para contar los días de leche (ahora una cuenta).

## Revisión de Iria y Roi (20-12-2026; `economia.md` §16.15, P1194–P1199)

- **Datos:** escanda `simiente_kg_ha` 150 → **110** (85–135), en grano limpio como cuenta el juego (P1198); habas, rango [100, 200] con Tremelio (P1199); las cinco dosis siguen en «reconstruccion». `kcal_por_kg_escanda` y `kcal_por_kg_habas` bajan a «reconstruccion» (fuentes sin verificar).
- **Frases** (`larder_text.cpp`): la leche y la carne previstas son grano equivalente («ya descontado lo que darán la leche y la carne (como unos 70 kg de grano)», con el campo delante si lo hay); «cerca de 1 kg» en vez de «unos 1 kg» (`kg_text`, `kg_short`); la simiente de menos de un kilo con lo justo también por debajo se dice «menos de 1 kg», con el color exacto en gramos (`under_a_kilo`), sin el rojo del redondeo; «leche y lo del monte: para unos N días».
- **Medido solo con la escanda a 110** (200 × 500 y 100 × 10 + 100 × 4): C1a 0,986 → **1,014**, C1b 16,6 → **17,9** semanas (tope 18: cerca), C3a +46,8 → +44,4 %, C3b 73,7 → 74,2 %, C3d +20,8 → +16,4 %; E-M14 rojo 12,7 → 10,5 % (agosto 11,0, septiembre 10,2, marzo 10,3); E-M3 27,6 < 78,1 < 92,6; E-M2 100 %, E-M2b 0,0 %, E-M2c 61,3 / 44,9 / 60,3 %; E-M17 igual (84,3 / 79,4 / 79,7 %, anchura 72 %: espera a P1194). Tras juntar `main` (e4fb90e), las mismas cifras.
- **Huellas de P1198:** oro `0xBBBF106FB800CC59` → `0xC3ABF7FFB2F33DA7` (sin zonas `0x6703EB596C805012` → `0x28B28EC781BA1362`); `test_construction`, `test_needs` y `test_skills` también. Con los vecinos (guiones de la 4b, sin huella fija en las pruebas): `robo.txt` y `robo_llevar` `e3d036b9edc9d3a9` → `59bb42874978d1b0`; `robo_vida.txt` `5c98fdcd15386fb5` → `35b6d5b9ee592a8e` (la E2s y la escanda cambian la comida desde la primera siembra, y con ella las partidas).

## P1194 · Las miradas al campo (20-12-2026; `economia.md` §16.15 punto 1; rama `claude/economia-e2-miradas`)

- **El ruido de cada casa, cultivo y año en cuatro trozos** (`FoodSystem::noise_parts`, una sola definición para la siega y la previsión): cuatro sorteos normales en orden del flujo de siempre (`kPurposeNoise`, casa, año y cultivo), con desviación `ruido_cultivo × √peso`; el ruido de la siega es 1 + su suma, en [0,5, 1,5]. Misma desviación total, otras tiradas.
- **Tres miradas** a `dias` [45, 21, 7] de la siega de cada cultivo (`looks_made`): cada una ve un trozo más. La previsión de una casa pone el centro en lo visto y la duda que queda con `ruido_cultivo × √(lo que falta)` (`rest_sd`, calculado al cargar con una raíz por bisección). Antes de la primera mirada, la de siempre (la caché del castro guarda ahora también el tiempo posible de cada cultivo, sin ruido, para combinarlo con el de cada casa: `forecast_range`).
- **Datos:** registro `prevision_miradas` de `clima.json` (tipo `miradas`, `dias` y `peso` [0,25, 0,25, 0,25], `equilibrio`, [RECONSTRUCCIÓN] de sentido común), con su regla en `check_climate`. No hizo falta la palanca [0,3, 0,3, 0,3].
- **La despensa** vuelve a calcular lo justo el día de cada mirada (como el día de un suceso del tiempo).

| Criterio (release) | E2s en main | P1194 | Objetivo |
|---|---|---|---|
| E-M17 cobertura a 60 / 30 / 7 días | 84,3 / 79,4 / 79,7 % | 84,2 / 79,7 / 82,5 % | 75–90 % |
| E-M17 anchura a 7 días ÷ a 60 | 72 % | **37 %** | ≤ 60 % |
| E-M17b error del centro a 60 / 30 / 7 días (informe) | — | 11,9 / 7,6 / 4,5 % | baja |
| C1a / C1b | 1,014 / 17,9 | 1,013 / 17,9 | 0,85–1,05 / 10–18 |
| C3a / C3b / C3d | +44,4 / 74,2 / +16,4 % | +44,0 / 74,4 / +17,3 % | cumplen |
| E-M14 rojo, agosto / septiembre / marzo | 10,5 %; 11,0 / 10,2 / 10,3 | 10,5 %; 10,6 / 9,5 / 10,5 | ≤ +5 |
| E-M10 cambios de color (media, peor casa) | 0,7, 6,6 | 0,7, 5,5 | ≤ 6, ≤ 12 |
| E-M2 / E-M2b / E-M3 | 100 % / 0,0 % / 27,6 < 78,1 < 92,6 | 100 % / 0,0 % / 29,8 < 81,1 < 93,1 | cumplen |
| E-M9 despensa (ns por persona-día) | 63–67 | 71 | ≤ 80 |

- **Huellas** (a propósito: otras tiradas del ruido): oro `0xC3ABF7FFB2F33DA7` → `0xA5D6A2FF294B6A78` (sin zonas `0x28B28EC781BA1362` → `0x55B1C0666F2D3F9C`); `test_construction`, `test_needs` y `test_skills` también. `robo.txt` y `robo_llevar` `59bb42874978d1b0` → `a4ab8391f5005862`; `robo_vida.txt` no cambia (`35b6d5b9ee592a8e`: acaba antes de la primera siega).
- **Coste:** la despensa sube de 63–67 a 71 ns por persona-día (la previsión de cada casa tras una mirada: los cuatro trozos de su flujo y los percentiles con su parte vista; sin divisiones en el bucle y con un búfer reutilizado).

## Arreglos de la QA de la E2 (20-12-2026; `docs/qa/qa-e2-economia.md`, `economia.md` §16.16; rama `claude/economia-e2-qa`)

- **P1197:** el orden al comer es leche → carne → lo del monte → grano y habas a partes (`kEatFirst` sin las habas; `take_eat` reparte con `kStoreMask`), y la mezcla de la fundación lleva las habas con su parte entera. Solo cambian las clases (el libro, las muertes y los sucesos, no): C1–C9 dan lo mismo que con P1194.
- **P1200:** la «Comida» de la tabla y de la ficha son los kilos de verdad de «de qué» (`LarderSystem::food_kg`, `class_kg`, `class_grams`: grano, habas y carne a sus kcal por kilo, sin bellota ni simiente); el color, la barra, la flecha y los días siguen con las kcal. El parte dice «Comida de las casas de … (sin simiente ni bellota)», con las semanas sin la bellota.
- **P1203:** `larder_rules::see_range`: lo bajo con `floor_one_digit`, lo alto con `ceil_one_digit` (con confianza < 30, además el 35 % de cada lado y «?»); si quedan iguales, «se espera unos N kg».
- **P1204:** una falta de simiente de menos de `casi_nada_simiente_kg` (1) que cubre el grano de ese cultivo de la casa va en ámbar como la que cubre su comida (`seed_covered`): sin aviso, y la ficha dice «falta menos de un kilo; saldrá de su comida».
- **P1206 (B1–B5):** la simiente en kilos redondeados al más cercano y con el color exacto del núcleo cuando las cifras son exactas o no llegan al kilo (`seed_colour`); «menos de 1 kg» siempre que haya algo y no llegue al kilo, también en lo justo; «para un día» (de qué, la leñera y la leña del parte); «casi nada» en la columna Bellota de la tabla.
- **Medido** (release; `galsim_economy_criteria --e2`, 100 × 10 y 100 × 4; `galsim_food_criteria --semillas 200 --pares 500`): habas en la comida el 1-III 7,6 %, el 1-VI 7,6 % y el 1-IX 9,8 % (casas con habas 99 / 97 / 100 %), y **6,0 % de lo comido** de la despensa (Iria: alrededor del 4 %, 0–8 %); «de qué» = «Comida» ±1 kg por clase en 450 623 fichas, 0 fallos; horquillas vistas: 0 «entre N y N» y 0 que no contengan la exacta de 3,5 millones; avisos de simiente por menos de 1 kg que cubre su grano: 0 de 989; C1a 1,013, C1b 17,9, C3a +44,0 %, C3b 74,4 %, C3d +17,3 % (igual que P1194); E-M2, E-M2b, E-M2c, E-M3, E-M10, E-M14 y E-M17 cumplen; la despensa 72–75 ns por persona-día (≤ 80). La simiente se aparta en la siega antes del reparto (`crop_yield`, E2s), como pide Iria.
- **Huellas** (P1197, solo las clases): oro `0xA5D6A2FF294B6A78` → `0x06E98E1A2402F031` (sin zonas `0x55B1C0666F2D3F9C` → `0x0498901072E4C0F4`); `test_construction`, `test_needs` y `test_skills` también. `robo.txt` y `robo_llevar` `a4ab8391f5005862` → `9306e33a64f8aaff`; `robo_vida.txt` `35b6d5b9ee592a8e` → `5a616e6874e208f5`.
- **M3 con P1184 (la memoria de la despensa al sobre del texto):** no entra aquí. El sobre de la QA 3 de las visitas (`claude/vida-qa3-m2b`, a punto de entrar) sube a la versión 3; la memoria de la despensa va detrás, en la 4, para no pisarse.

## E2c-1 · La simiente de su cultivo, la leche del día y las unidades de la ficha (20-12-2026; rama `claude/economia-e2c`)

- **La simiente de su cultivo (§16.2):** la que falta al sembrar sale solo de la clase de ese cultivo; si no llega, la casa siembra lo que cubre y lo anota el suceso **95 `kSownLess`** (casa, cultivo, m² sin sembrar; 90–99 quedan para la E2). Los préstamos de simiente llegan con la E2c-2.
- **P1196, la leche del día:** la casa come lo mayor entre su ración y la leche de ese día, sin pasar de su necesidad, y la leche va antes que la bellota; la que queda al final del día se echa a perder (pérdida del almacén). `milk_spare_today()` es lo que se tira.
- **P1202:** ya era así: la simiente que sobra vuelve a la clase de su cultivo el día de su siembra (la siembra es de un día para todas las casas, haya campo o no).
- **P1211–P1215, las unidades de la ficha:** lo justo, el margen, la barra, la flecha, lo sembrado por lo bajo y lo de la leche y la carne, en los kilos de «Comida» con el factor de la casa (`LarderSystem::real_kg`, `just_kg`, `margin_kg`: gramos de «Comida» ÷ sus kcal; sin comida, el del grano). Lo justo es lo que no cubren la bellota, la leche y lo del monte (`outside_comida`), y se dice «(la bellota ya cuenta)», «(lo del monte ya cuenta)» o las dos. Cada cifra se redondea una vez, desde las kcal exactas. Se calcula solo al pedir la ficha (0 ns en la despensa diaria). «como N kg de grano» desaparece: la leche y la carne previstas se dicen sin kilos. «Últimas N semanas» y la siega siguen en kilos de grano hasta P1212 (con M3, versión 4 de la partida).
- **Medido** (release; `galsim_economy_criteria --e2`; `galsim_food_criteria --semillas 200 --pares 500`): **E-M23** leche tirada 0,64 % (≤ 1 %); **E-M19** siembran menos el 2,4 % de los años-casa normales (≤ 5 %), 316 veces y 30,4 ha en 100 × 10; **UNIDADES** (P1215): 0 fichas de 451 520 donde Comida y lo justo (±1 kg) no digan lo mismo que el color sin histéresis; con histéresis, 3 581 (0,8 %) siguen rojas con la Comida ya por encima de lo justo (es la histéresis de P906: sale del rojo a lo justo × 1,05, `histeresis` 0,05 de `despensa.json`, como §15.3). C1a 1,013, **C1b 17,9** (P1205: dentro de 18), C3a +44,0 %, C3b 74,4 %, C3d +17,3 %, C1c 8,2 % (antes 8,8), C5a 0,914 y 0,817; HABAS, DE-QUE, RANGO, SIMIENTE, E-M2, E-M2b, E-M2c, E-M3, E-M10, E-M14 y E-M17 cumplen; la despensa 72–73 ns por persona-día.
- **Huellas** (a propósito): oro `0x06E98E1A2402F031` → `0xF4F8F7BA6B3748DE` (sin zonas `0x0498901072E4C0F4` → `0x07DA954CE1B5FFC6`); `test_construction`, `test_needs` y `test_skills` también. `robo.txt` y `robo_llevar` `9306e33a64f8aaff` → `a81df12aaf8ab15d`; `robo_vida.txt` `5a616e6874e208f5` → `5d82a6ca057f7feb` (con `main` 07cbaf3 juntado).

## Tras la revisión de la E2c-1 (P1227–P1231)

- **P1227–P1230:** P1215 se juzga contra el color sin histéresis; la histéresis del código es la de §15.3 (× 1,05; mi nota decía × 1,1 por error). La ficha añade «(aún justo)» al rojo que la histéresis mantiene con la Comida ya por encima de lo justo y «(aún al margen)» al ámbar por encima del margen (`larder_rules::hint`, `hint_text`; frases provisionales para Iria). El margen es el umbral (P1229) y no hay línea de «lo que sobra» (P1230).
- **Iria:** la nota de lo justo nombra lo que cubre fuera de la Comida: «(la bellota ya cuenta)», «(la leche y lo del monte ya cuentan)», «(la bellota, la leche y lo del monte ya cuentan)»… **P1231:** el suceso 95 sale en el parte, sin cortar el tiempo: «la casa de X sembró menos escanda: no le quedaba simiente.»

## E2c-2 · Ayuda y deuda entre parientes: el núcleo, apagado hasta que cumpla (20-12-2026; rama `claude/economia-e2c2`)

- **Lazo** (`FoodSystem::house_bond`, uno para E2, la roga y E3): grado 1, los cabezas (o sus parejas) parientes cercanos (`AssemblySystem::related_houses`, la misma función que la asamblea); grado 2, parientes hasta `parentesco_lazo2` (4), **consuegros** (un hijo de un cabeza casado con un hijo del otro, P1138) o un préstamo devuelto en `lazo_ayuda_anios` (3).
- **La semana** (`lend_week`, `food_lending.cpp`, día % 7 == 0, antes de P118): primero las deudas (devolver lo que se pueda sin bajar de lo justo, en grano y habas; la celosa lo deja para otro día con `no_devuelve_celosa`; vencida al año si pudo, suceso 93; perdonada a `perdon_anios` si nunca pudo, suceso 94); después piden las casas con menos de `pedir_semanas` y por debajo de su lo justo de E1 (con lo sembrado por lo bajo y la leche y la carne previstas), hasta `prestamo_semanas`, a dos casas con lazo (grado 1 primero, la que más tiene por encima de su margen); sí con `si_grado1`/`si_grado2` × generosa/celosa (`AssemblySystem::generosity_of`, nuevo) × `si_con_deuda_vencida`, y nunca a quien le debe vencido. Flujo `LEND`. La casa sin nadie entre `work_age` y 60 recibe sin deuda (P1074). Sucesos 90–95 con `loan_value`. Deudas y lazos devueltos en la sección 4 del bloque de la comida, solo si hay (`Debt`, `RepaidBond`); en la huella, solo si hay.
- **Apagada en el núcleo** (`set_lending`, no es estado): con las cifras de abajo no cumple E-M4a, E-M4b ni E-M16, y encendida cambiaría las partidas. Las herramientas y la prueba la encienden; `galsim_economy_criteria --e2` la mide (con `--sin-e2`, el antes).
- **Medido** (100 × 10 y 200 × 4 de años malos, con y sin ayuda): E-M4a **0,1 %** menos días de hambre y 143 frente a 143 muertes (30–60 %); E-M4b a tiempo **57 %** (≥ 70 %), devueltas 85,6 % (≥ 85 %), perdonadas 13,6 % (≤ 15 %); E-M15 6,77 frente a 6,68 (cumple); E-M16 **0,7** préstamos por castro y año normal (1–8), 1,3 en años malos, negativas **94 %** (10–40 %), casi todas «no le sobra» (17 110 frente a 262 «dijo que no»), P118 19,5 % menos (≥ 50 %); E-M3 con los préstamos como ayuda (P1195) cumple (30,9 < 82,0 < 93,4). **Diagnóstico:** cuando una casa va por debajo de su lo justo, sus parientes tampoco tienen nada por encima de su margen; y 9 de cada 10 pares de casas no tienen lazo. Las palancas de §16.9 (`pedir_semanas`, `prestamo_semanas`, `si_grado2`) mueven cuánto se pide y el sí, no lo que sobra: pasado a Roi.
- **No entra aún:** los préstamos de simiente (`pedir_simiente_dias`), el conflicto por deuda vencida (E-M20) y E2d (órdenes 900–906, `deudas`, causas 12 y 13, prestigio, Una vida).

## Lo que queda (E2c-2 y E2d)

- **E2c:** lazos (`house_bond`, uno para E2, la roga y E3; grado 2 con los consuegros, P1138), petición semanal, deudas (lista por castro, sección al final del bloque de la comida solo si hay alguna), devolver, plazo, perdón, ayuda sin deuda (P1074), simiente por cultivo con préstamos, sucesos 90–95, conflicto por deuda vencida, la leche que sobra se echa a perder.
- **E2d:** órdenes 900–906 (902 y 906 con p1: 0 comida, 1 jornadas de la roga, que se rechaza con `kNoSystemYet` hasta que llegue), `deudas` con columna grano/jornadas, causas de confianza 12 y 13 preparadas para una segunda cuenta, prestigio 11, 12, 15 y 16, la charla de Una vida, guion `deudas.txt`.
