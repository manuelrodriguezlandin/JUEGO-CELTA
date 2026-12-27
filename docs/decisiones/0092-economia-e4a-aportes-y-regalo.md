# 0092 · E4a de la economía: lo que pone cada casa, el regalo y el convite (técnica)

- **Fecha:** 2026-12-26
- **Quién decide:** Antía (programación), sobre el diseño de Roi (`docs/diseno/economia.md` §18–§19, P1421–P1425 y P1497–P1511), la revisión de Iria (§18.12, §19.15) y sus palabras (§19.16), y las decisiones del director 0085 §1 y 0089 §1 (55 a: lo que pone cada casa va ya en el juego de texto; en Unreal, después de la demo).
- **Rama:** `claude/economia-e4a`. Hecha la **E4a** de §19.13 salvo lo que se dice en «Lo que falta».

## Dónde vive

- **En la comida** (`FoodSystem`, `sim/src/food_outside.cpp`), como el trueque: lo que sale son cosas de las casas. Encendida con `FoundingOptions::outside` (por defecto `false`); la encienden `galsim_texto` (`GameOptions`; `--sin-e4` la apaga), `galsim --agenda` (`--sin-e4`), `GALSIM_GAME_OUTSIDE` (0x100, dentro de `GALSIM_GAME_TEXT`; un bit nuevo no sube `GALSIM_API_VERSION`) y `galsim_bench --despensa`. **Necesita los vecinos**: sin ellos, la 115 se rechaza con `kNoSystemYet` y el texto no la ofrece.
- **Una sola definición del reparto:** `FoodSystem::give_out_plan` (asamblea, sondeo, texto y salida). «Lo que puede dar» una casa son **los suelos del trueque** (`detail::spare_food`, `spare_heads`), movidos a `sim/src/food_trade_detail.hpp` (interno) para que el trueque y la E4 lean lo mismo (§18.3: «la misma cifra que la ficha y el trueque»).
- **Nadie escribe en otro sistema.** La asamblea vota la 115 con `give_out_reason` y el plan (las casas a las que no se pide nada votan solo por su confianza, §19.3); la comida lee las decisiones 115 de la asamblea; los vecinos leen los sucesos 106 y 107 del día (recelo, fama, parentesco, y el recelo de los demás castros hacia quien no devolvió); el prestigio aplica los sucesos 48 que anota la comida.
- **Sin estado nuevo salvo el interruptor:** la sección 6 del bloque de la comida (solo con la E4 encendida) lleva la marca, cuántas 115 han salido y lo que han devuelto los vecinos (`FoodLedger::received`). Lo de cada regalo (qué fue, quién puso, si volvió) está en el registro (104–107) y se relee el primer día de cada estación. Un bloque de antes carga; la sección 5 puede ir ya con su marca a 0 (trueque apagado, E4 encendida).
- **La huella** solo cambia desde la primera 115 que sale (`give_outs_ > 0`): con la E4 encendida y sin usarla, la partida da la misma huella cada día que apagada (E-M36). Las huellas de oro no cambian.

## Reglas (lo que se programó de §18–§19)

1. **Propuesta 115 `kGiveOut`** (`is_proposal`, `asamblea.json` `para_fuera`): p0 la clase (opción **a** regalo, **b** convite; 3–5 rechazadas con `kNoSystemYet` hasta la E4c, los conflictos y la Fase 5), p1 el vecino (código de `vecinos.json`, libre; solo castros que existen ese año), p2 la cesta (`outside_value::basket`: cosa de `trade_good` y kg o cabezas; 0 en el convite). Una por asamblea, como las demás. El convite, solo si sale de septiembre a diciembre (`banquete_mes_desde/hasta`; Iria §19.15, 2).
2. **El reparto (A1–A3):** a cada casa se le pide en proporción a lo que puede dar, nunca más de `aporte_tope` (0,6) de ello; la casa que encabeza (la de más ganado por boca, por su carne y leche, entre las que te escuchan 50 o más; no hay «voz rival» en el núcleo) primero ×`encabeza_parte` de su parte proporcional, y cubre lo que falte si puede. Cada casa pone lo pedido × su carácter (`aporte_generosa` 1,2, `aporte_celosa` 0,8), dentro de su tope; nunca sale más de lo que hace falta. **Por construcción, ninguna casa queda bajo su margen** (AP1, AP2, AP8).
3. **Se pone el día de salir** (`aporte_salida_dias` = 1 tras la asamblea), con el estado de esa mañana (tras el trueque, antes de P118). El día de la asamblea, si lo que sobra no llega, suceso 105 «no llega»; el de la salida, 105 «sale menos» o «no sale».
4. **Los brazos (P1497):** portadores (una carga de `aporte_carga_kg`, una vaca o `aporte_cabezas_portador` cabezas menores; al menos 2), primero de las casas que no ponen cosas. En la E4a solo se nombran (el camino y `llevar_fuera` son de la E4b).
5. **El regalo (§19.4):** su valor en días de comida de su castro (`regalo_kcal_persona`) baja el recelo −5/−10/−15 y sube la fama la mitad; a la mitad (una vez por cada motivo) el segundo al mismo vecino en el año, con su recelo ≥ `regalo_recelo_alto` o tras uno que no devolvieron. **El convite (§19.5):** comida de `banquete_dias` por convidado (la mitad de su castro, hasta 30) y `banquete_dias_castro` por cada uno del castro; recelo ×`banquete_factor` y parentesco +`banquete_parentesco`. Lo que sale se cuenta en la cuenta de la comida con los banquetes (`feasts`).
6. **La vuelta del regalo:** el primer día de cada estación, con su hambre bajo `regalo_vuelta_hambre`, el vecino devuelve `regalo_vuelta_min`–`max` de lo dado (flujo `OUTS`: orden y día), en la misma cosa (una cabeza que no se parte, en grano), a las casas que pusieron en proporción (la de quien ya no está, a la primera que sigue). Sin vuelta en `regalo_vuelta_dias`, suceso 107 «no lo han devuelto» y los demás castros cercanos le cogen `regalo_sin_vuelta_recelo` de recelo (su «fama ante los demás»; propuesta mía, para Roi).
7. **El prestigio:** causa **13** `kGiftOut` (ganancia de +2/+4/+6 por el valor frente a lo guardado del castro, la mitad con cualquier mitad del recelo, `prestigio_regalo_tope` en 365 días) y **15** `kHoarding` precisada (−`prestigio_regalo_acaparar` si sale algo con una casa en escasez de comida; una pérdida, no un gasto). La 14 (huésped) va con la E4d.
8. **La confianza en ti no se toca** en la E4a (§19.2.5): las causas `kAskedTooMuch` y `kShareCame` van con la 922 (E4b) y los tratos (E4c).

## Códigos (comprobados libres el 26-12)

| Qué | Código |
|---|---|
| Sucesos | **104** `kGiveOutShare` (cosa, palabra, casa que encabeza, brazos, lo puesto, lo pedido y su estado), **105** `kGiveOutShort`, **106** `kDelivery` (clase, vecino, días ×10, recelo, fama, parentesco, mitades), **107** `kNeighbourGives`; 108–109 reservados (huéspedes, tratos). El objeto de todos es la orden de la 115 |
| Propuesta | **115** `kGiveOut` |
| Órdenes | 920–939 sin usar aún (ninguna en la E4a) |
| Prestigio | **13** `kGiftOut`; **15** `kHoarding` (ya existía) |
| Azar | etiqueta `OUTS`, propósito 1 (la vuelta) |

## Datos

38 parámetros nuevos en `data/comida.json` (`aporte_*`, `encabeza_parte`, `regalo_*`, `banquete_*`, `prestigio_regalo_*`; todos `equilibrio`, con la nota de la laguna del Noroeste y las analogías), gemelos en `FOOD_PARAMETERS` y con sus pares bajo ≤ alto en el validador y el cargador. La propuesta `para_fuera` en `asamblea.json` (pesos míos sin medir: esfuerzo 0,1/0,3, reparto 0,6, poca comida −0,5).

## Texto

`outside_text.cpp`: la 115 en el menú de la asamblea solo con la E4 y los vecinos encendidos (los guiones de antes, que van con `--sin-vecinos`, no cambian); `proponer|sondear para_fuera a <vecino> <n> <cosa>` (alias `regalo <vecino> <n> <cosa>` y `convite <vecino>`); «Lo que pone cada casa» en el sondeo y en la propuesta, con las palabras de Iria (§19.16); el parte del día de la asamblea («no llega»), de la salida (quién puso, quién no, quién lleva la cesta, que llegó) y de la vuelta. La norma aprobada acaba el día que sale. Guion `sim/tests/guiones/regalo.txt` (pruebas `texto_regalo`, `texto_regalo_guardar`) y caso «se ve» `regalo`.

## Medido (release, `galsim_economy_criteria --e4 --comprobar`, 20 × 10 «regala» y «nunca», 200 pares; 78–89 s)

| Criterio | Resultado |
|---|---|
| Salen | 200 propuestas, 172 aprobadas, 168 salen (10 con menos de lo acordado, 4 sin nada) |
| AP1, AP8 | 0 de 1053 casas que ponen estaban bajo su margen: cumple |
| AP2 | 0 bajan de estado: cumple |
| AP3 | dentro de cada reparto, «sobra» 0,039 y «para un año malo» 0,037 de lo que pueden dar (+4 %): cumple |
| AP4 | la casa que encabeza pone ≥ 1,3 × su parte (o su tope) en el 83 %: cumple |
| AP5 | 0 por construcción (la clase 4 no existe aún) |
| AP6, E-M32 | comida al 1-III −1,0 % con «regala»; muertes por hambre 0,06 y 0,06 por castro y año: cumple |
| AP7 | 40 % de las casas que llevan no ponían cosas: un regalo grande pide 4–5 portadores y no hay tantas casas justas; el ≥ 70 % se juzga con la E4b. Ninguna casa que pone lleva mientras una justa tiene brazos libres |
| **E-M30** | **no cumple:** los robos de los de abajo no se mueven (23 y 23). El robo no lee el recelo y solo lee la fama por umbrales (`fama_alta` 70): un regalo la sube 2–7 desde 50 y vuelve 1 al mes. Es de los pesos de los vecinos (ADR 0063), como prevé §19.11: a Roi |
| E-M31 | 168 de 168 regalos vuelven en el año (el hambre de los de abajo baja de 50 casi siempre algún primer día de estación); la vuelta, entre 0,51 y 1,00 de lo dado: cumple |
| E-M36 | 200 pares de un año, con la E4 sin usar y sin ella: la misma huella cada día y la misma cuenta de la comida: cumple |
| E-M37 | +7 y +13 ns por persona-día en la comida con un regalo cada otoño, en dos pasadas (≤ 20): cumple. Sin ninguna 115 cuesta dos `is_assembly_day` al día: `galsim_bench --fundacion --perfil --despensa --conflictos`, con y sin `--sin-e4` (nuevo), da la comida en 528–627 y 582–583 ns por persona-día, dentro del ruido de la máquina compartida |

## Lo que falta de la E4a (y por qué)

- **Las bodas ×2 del convite:** el núcleo no casa con los vecinos (`peso_boda` no lo lee nadie); el convite sube el parentesco, que sí existe. Llegará con las bodas entre castros.
- **«Puede y no da» en la concordia (§18.3, §18.5):** con solo el carácter de la casa (×0,8 la celosa) nadie pone menos de la mitad de lo pedido; la causa tendrá sentido con la decisión de Una vida (930, E4d). No se ha añadido a la concordia.
- **Pedirlo igual por encima del tope** («te deja… pedirlo igual», §18.3) y el regalo mixto en «lo que se suele dar»: una cosa por regalo.
- **La dote (A4, §18.6) y el pago de algo de todos (A2):** no son de la E4a.
- **«Sale menos: los de Vecius ya no podían»:** el núcleo no guarda quién podía el día de votar; el parte dice «con lo que sobra hoy no llegaba» [→ IRIA].

## Iria, 26-12 (visto bueno histórico y frases)

**Dictamen: apto, con cambios de texto ya hechos. Sin veto.** Jugado `regalo.txt` (semilla 42) y leído `food_outside.cpp`, `comida.json` y `asamblea.json` frente a mi revisión de `economia.md` §19.15. Nada es un anacronismo: ni moneda, ni mercado, ni «jefe», ni «alianza» en boca de nadie; las cosas que se dan son las que ya existen (escanda, cebada, mijo, panizo, habas y ganado, `economia-dieta-y-calendario.md`). Todo sigue siendo [RECONSTRUCCIÓN] o equilibrio, con la laguna del Noroeste dicha en las notas de los datos.

| Lo que pedí (§19.15) | Programado | Dictamen |
|---|---|---|
| El regalo y el convite; el convite solo de septiembre a diciembre, sin «las fiestas» | `banquete_mes_desde/hasta` = 9–12, comprobado con el mes de salida; fuera de tiempo, «Ahora no hay de dónde. Después de la siega, sí.»; en pantalla, «convite» / «Convidar a un vecino después de la siega, para atarnos con ellos» | Apto |
| La casa que encabeza pone 1,5 veces su parte y cubre lo que falte; no subir de 2 | `encabeza_parte` 1,5, con el mismo tope; «quien encabeza» por ganado por boca, nunca «jefe» | Apto |
| La vuelta del regalo, 0,5–1,0, como reconstrucción por analogía (Mauss), con Tácito al contrario para el huésped | `regalo_vuelta_min/max` 0,5 y 1,0, con esa nota y esa certeza | Apto. Un detalle (baja): la nota de `regalo_vuelta_max` dice «la vuelta nunca cubre la ida entera», y con 1,0 puede cubrirla. O se cambia la nota («como mucho, lo mismo que se dio») o el valor a 0,9; lo decide Roi, la historia no pide ninguno |
| El recelo de los demás castros hacia quien no devuelve | `regalo_sin_vuelta_recelo` 5, a los castros cercanos (propuesta de Antía) | Apto como [RECONSTRUCCIÓN]: es la deuda de honor del regalo de todos a todos (almacén §4) vista desde fuera. La cifra es de Roi |

Lo que falta («las bodas ×2», «puede y no da») no choca con nada; que el convite suba ya el parentesco es coherente con *Germ.* 22 (en el banquete se habla de bodas).

**Frases cambiadas** (`outside_text.cpp`, `text_game.cpp`; `se_ve/regalo.esperado` al día):

| Antes | Ahora | Por qué |
|---|---|---|
| «Para llevarla: …» (ayuda del menú) | «Para proponerla: …» | «Llevarla» se lee como llevar el regalo |
| «nada: tienen lo justo para ellos» | «nada: no les sobra» | Se ponía junto a la palabra «suficiente»: decía «justo» de quien no va justo |
| (parte) a los «suficiente» los metía en «no ponen: van justos» | Tres grupos: «van escasos», «van justos», «no les sobra» | La misma palabra que la tabla; el parte contradecía al sondeo |
| «uno ayuda a prepararla» / «dos ayudan a prepararla» | «uno ayuda a preparar la comida» / «dos ayudan…» | En la tabla no hay nada a lo que se refiera «la» |
| «uno lleva la carga» / «dos llevan la carga» con ganado | Con grano o habas, «la carga»; con ganado, «el ganado» | Las ovejas no se cargan: van a pie |
| «Los de X no ponen grano: llevan la cesta.» | «Los de X no ponen: llevan la carga.» (o «el ganado») | Decía «grano» también cuando el regalo eran habas o ganado |
| «Vendrían unos N de ellos.» | «Vendrían a comer unos N de ellos.» | Dice a qué vienen |
| «Sale menos de lo acordado: con lo que sobra hoy no llegaba.» | «Sale menos de lo acordado: hoy no sobraba tanto.» | Más corta y sin el tiempo verbal torcido. Mi «los de Vecius ya no podían» queda para cuando el núcleo guarde quién podía al votar |
| «… con un regalo, por lo del otoño: …» | «… con un regalo, por lo que les llevamos en otoño: …» | Si vuelven en el mismo otoño (21-XII en el guion), «lo del otoño» suena a otra estación |
| «En esta partida el castro no da nada fuera (hacen falta los vecinos).» | «En esta partida no hay vecinos, así que el castro no da nada fuera.» | Sin el paréntesis técnico |

**Valen tal cual:** «nada: no se le pide», «(la casa que encabeza)», «Para el regalo a los de abajo (Meira), con lo que sobra no llega: faltarían…» (voz del organizador, en kilos redondeados), «No sale lo acordado para…: nadie podía poner. Habrá que avisarles.», «Han venido a comer…», «Sale el regalo para…: … Lo llevan dos.», «Los nuestros vuelven de Meira…», «Se reparte entre las casas que pusieron.» y «… no han devuelto el regalo. Los demás castros lo saben.». «Panizo» está en la biblia como *Setaria italica*, no como el maíz (con su aviso de nombres en `economia-dieta-y-calendario.md`).

**Respuesta a Roi: el lazo del regalo (`economia.md` §19.17.1, P1700).** Sin veto. Contesto a sus tres preguntas:

1. **¿Un año de lazo?** Vale como equilibrio. No hay fuente que fije cuánto dura una obligación entre castros: del Noroeste no se sabe nada de esto ([CONSENSO sobre la laguna], almacén §4). Hay dos razones para que dure un año. La primera: es el ciclo del calendario agrícola, de una siega a otra, y del otoño de un regalo al del siguiente. La segunda: coincide con `regalo_vuelta_dias` (365), así que el lazo dura lo mismo que el plazo para corresponder. Dos plazos distintos para la misma obligación no tendrían explicación. Si Roi cambia uno, que cambie también el otro. Me parece bien que un segundo regalo lo alargue en vez de sumarse: el don renueva la relación, no la multiplica.
2. **¿Que se corte cuando no devuelven?** Sí, y es lo más defendible de la regla. Por analogía con el don y el contradón (Mauss 1925; idea general, sin página), quien no corresponde rompe la relación que el regalo abría. También es coherente con lo que ya está programado: los demás castros le cogen recelo. Que no valga con un conflicto abierto está bien: el regalo no compra la paz (§19.4). Un matiz que no veto: cuando sí devuelven, la obligación queda saldada en rigor. Que el lazo siga hasta cumplir el año se puede leer como que «se llevan bien», y lo acepto. Lo que no debe decir el códice es que la vuelta «paga» el regalo.
3. **¿Con qué certeza va en el códice?** Con **[RECONSTRUCCIÓN] por analogía**, nunca como dato. La idea viene de Tácito, *Germ.* 15 (los pueblos vecinos se mandan regalos «publice»), de Mauss y de mi «con quien hay lazo, hay menos robos» (almacén §4), que es una reconstrucción mía. Los factores 0,6 y 0,5 y los 365 días son equilibrio. Propuesta de texto: «Un regalo de todo el castro ata a quien lo recibe: mientras dura ese lazo, roba menos a quien se lo dio, y si no corresponde, el lazo se rompe y los demás castros lo saben. No hay ninguna fuente sobre regalos entre castros del Noroeste: es una reconstrucción a partir de otros pueblos antiguos (Tácito, *Germania* 15) y de la antropología del don (Mauss). Cuánto dura y cuánto pesa es una cifra del juego.»

## Segunda vuelta (Antía, 26-12; P1700–P1705 de Roi, `economia.md` §19.17, y lo de Iria)

Rama `claude/economia-e4a-2` (sobre `claude/iria-e4a` y `claude/roi-e4a`).

**Lo programado:**

1. **El lazo del regalo (P1700).** `NeighbourSystem::bond_factor(vecino, día)`: desde el día de la entrega (106), durante `regalo_vuelta_dias` (365, el mismo plazo que para corresponder, como pide Iria: no hay un dato aparte), los robos de ese vecino × `robo_regalo` y, tras un convite, × `robo_convite` (el más bajo de los dos en vigor; uno nuevo lo renueva desde su día). Lo corta un 107 «no lo han devuelto» y no vale mientras haya un conflicto abierto con ellos (`grievance`, en `theft_chance`). **Sin estado nuevo:** se lee del registro (106 y 107) cada día y se rehace en `after_load` desde los últimos 366 días; no entra en la huella ni en la partida. Datos nuevos en `vecinos.json` (`robo_regalo`, `robo_convite`; `equilibrio`), gemelos en el cargador y en `validar_datos.py`.
2. **Un solo recelo, el que se ve (P1701).** El regalo y el convite bajan el recelo de `postura` (`ConflictSystem::distrust_us`): `ConflictSystem::read_outside` lee los 106 del día y rebaja los rencores que ya hay hacia nosotros (el que más dura primero), nunca por debajo de 0 ni más de lo que se ve: no paga ofensas que vengan después. La mitad por «recelo alto» (`regalo_recelo_alto`) lee ese mismo recelo. Sin los conflictos, todo va como antes con `NeighbourState::distrust`.
   - **`NeighbourState::distrust` no sobra:** lo leen las llegadas (`arrivals.cpp`, `distrust_line`) y lo mueven sus sucesos (ADR 0091). Desde ahora el regalo ya no lo baja (con los conflictos encendidos). Juntar los dos recelos tocaría a la gente de fuera, que está en otra rama: queda para después (a Roi y a quien lleve las llegadas).
3. **Quien no devuelve (P1704):** el 107 «no lo han devuelto» da a cada otro castro que existe ese año un rencor de `regalo_sin_vuelta_recelo` (5) hacia él en los conflictos (`distrust_pair`, el que pesa en quién media), con `olvido_leve_anios_min` años, una vez por regalo. El `pair_distrust_` de los vecinos, que no leía nadie, solo se escribe ya sin conflictos.
4. **AP7 (P1703):** se juzga «casas que ponen y llevan mientras una justa tiene brazos sin llamar» = 0; el porcentaje se enseña sin juzgar.
5. **El voto de la 115 (P1705):** `peso_aporte` (0,8, `asamblea.json`): la casa a la que se pide cosas suma −0,8 × (lo pedido / lo que puede dar) a su razón de «solidaridad»; la que solo lleva, −0,8 × 0,1. Se dice con la frase de la casa celosa, «Que cada casa mire por lo suyo.» [→ IRIA: ¿vale esa frase para «me piden mucho de lo mío», o quiere una propia?]. Nueva tanda «pequeño» (medio día de su comida, 20 × 10) en `--e4` para AS1.
6. **La nota de `regalo_vuelta_max`:** «como mucho, la vuelta cubre la ida entera (lo mismo que se dio, nunca más)»; el valor sigue en 1,0.
7. **El códice:** `docs/codice/el-regalo-a-otro-castro.md`, con el texto de Iria, como [RECONSTRUCCIÓN] por analogía (Tácito, *Germ.* 15; Mauss) y las cifras como del juego.
8. **El guion `regalo.txt`** (y su «se ve») propone ahora con «insistir»: con P1705, Deocena, a la que se pide su tope, vota en contra y la asamblea lo aplazaba. Lo demás que dice el guion no cambia.

**Medido** (release, `galsim_economy_criteria --e4`):

| Criterio | 20 × 10 | 60 × 10 |
|---|---|---|
| E-M30, robos de los de abajo «regala» / «nunca» | 16 / 23 (−30 %; AVISO: 23 robos en «nunca») | **39 / 54 (−28 %): cumple**; los demás 439 / 437 (+0 %) |
| E-M30 con `robo_regalo` 0,6 (el de Roi) | 18 / 23 (−22 %, AVISO) | 44 / 54 (**−19 %**, no cumple) → 0,5 por la regla de Roi en P1702 |
| Recelo de los de abajo el 1-XII (`postura`, sin juzgar) | — | 1,8 «regala» y 4,5 «nunca» |
| AS1, regalo grande (cuatro días) | 59 % | 67 %: cumple (55–80) |
| AS1, regalo pequeño (medio día, 20 × 10) | **74 %: no cumple** (≥ 85) | — |
| AP1–AP8, E-M31, E-M32, E-M36, E-M37 | cumplen | cumplen (E-M37 +3,9 ns) |

**AS1 del regalo pequeño no cumple** y no lo arregla `peso_aporte` (20 × 10):

| `peso_aporte` | Grande | Pequeño |
|---|---|---|
| 0 (lo de antes) | 86 % | 87 % |
| 0,6 | 66 % | 78 % |
| 0,8 | 59 % | 74 % |

El porqué: en los primeros años lo que sobra en el castro es poco (en `regalo.txt`, una sola casa puede dar, unos 10 kg), así que «medio día de comida de los de abajo» ya pide a esa casa su tope y vota igual que con el grande. La razón lo pedido / lo que puede dar no distingue un regalo pequeño de uno grande cuando sobra poco. **A Roi** (diseño): (a) medir el pequeño por lo que puede dar el castro (por ejemplo, ≤ 25 % de lo que sobra), o (b) que el término lea lo pedido en días de comida de la propia casa. Hasta que decida, `peso_aporte` queda en 0,8 y AS1 sale «no cumple» en `--comprobar`.

**Pruebas:** cuatro casos nuevos en `test_outside.cpp`: el lazo (vale 365 días, solo a quien lo recibió, igual tras cargar, cortado por un 107), el recelo de `postura` (rencor de 20 y un regalo de más de tres días ⇒ 5 al día siguiente; uno nuevo de 8 después suma entero), los +5 de los demás castros y el voto por lo que se pide. Gancho `ConflictSystem::add_grudge_for_test`; `read_outside` es público para la prueba. Sin la E4, ninguna huella cambia (E-M36, 200 pares).

### Iria, segunda vuelta (26-12)

**Visto bueno histórico** a la segunda vuelta: nada anacrónico; el lazo sigue como [RECONSTRUCCIÓN] y las cifras como del juego.

1. **La frase del voto de la 115 (P1705).** «Que cada casa mire por lo suyo.» no está mal de época, pero dice otra cosa: es la casa que no quiere poner en común por carácter, no la que dice que le piden demasiado. Una casa generosa a la que se pide su tope saldría hablando como la celosa. Pido una frase propia (razón «solidaridad», en contra, solo cuando se le pide algo, `share_asked`), a programar por Antía; mientras, vale la celosa como provisional:
   - «Nos pedís más de lo que nos sobra.» (la principal)
   - «Eso sale de la boca de los míos.»
   - «Lo que sobra en mi casa no llega a tanto.»
   - Si solo lleva (el −0,1): «No es mucho, pero también cuesta llevarlo.»
2. **«Los de Vecius ya no podían».** Sigue haciendo falta solo cuando el núcleo guarde quién podía al votar; con lo que hay, «Sale menos de lo acordado: hoy no sobraba tanto.» es verdad y suficiente. No bloquea: queda como deseo para cuando se guarde, no como petición abierta.
3. **El códice** (`docs/codice/el-regalo-a-otro-castro.md`), corregido por mí: las cifras decían 0,6 y «algo más de la mitad, un poco más con convite», pero los datos tienen `robo_regalo` 0,5 y `robo_convite` 0,5 (ya «la mitad, igual con los dos, no se suman»); cotejado *Germ.* 15 con su latín, con el aviso de que Tácito habla de caballos, armas y adornos, no de comida. Quito «pendiente de revisión».


## Tercera vuelta (Antía, 27-12; P1750–P1752 de Roi, `economia.md` §19.18, y la frase de Iria)

Rama `claude/economia-e4a-3` (sobre `claude/economia-e4a-2`, `claude/roi-e4a-2` y `claude/iria-e4a-2`).

**Lo programado:**

1. **P1750, lo pedido en días de su propia comida.** `GiveOutHouse::asked_kcal` (las cabezas por su carne, `head_kcal`) y `need_day` (la casa a ración entera) salen del reparto; en la 115, la casa a la que se pide suma −`peso_aporte` × mín(1, `asked_kcal` / `need_day` / `aporte_dias_tope`); la que solo lleva, −`peso_aporte` × 0,1. Parámetro nuevo `aporte_dias_tope` (`asamblea.json`, gemelo en el validador, 0–30 días). Con **0** vale la regla de P1705 (lo pedido / lo que puede dar): es el valor que queda en los datos, porque con 3–6 AS1 no cumple (abajo); cambiarlo es una cifra.
2. **La frase de Iria.** Solo cuando a la casa se le pide algo (y su razón de solidaridad queda en contra), su «cual» deja de ser «celosa»: `pedida`, `pedida_2` y `pedida_3` («Nos pedís más de lo que nos sobra.», «Eso sale de la boca de los míos.», «Lo que sobra en mi casa no llega a tanto.»), por turno entre las casas pedidas de una misma votación (la primera, la principal), y `lleva` («No es mucho, pero también cuesta llevarlo.») para la que solo lleva. Códigos `assembly_code::kAsked`…`kCarries`; la partida guardada acepta «cual» < `kWhichEnd` (6). Las cuatro frases son obligatorias en contra (cargador y validador) y no valen a favor.
3. **E-M30-c (P1752)** en `--e4`: tanda «convida» (las mismas semillas, un convite a los de abajo en la víspera de cada otoño en lugar del regalo) frente a «nunca».
4. **El códice:** «la mitad con un regalo y algo más con un convite, el lazo más fuerte porque se come juntos; si hay los dos, vale el que más baja», con `robo_convite` 0,4. El latín, sin tocar.

**AS1 con P1750 no cumple con ningún valor de 3 a 6** (20 × 10, `--e4`):

| `aporte_dias_tope` | Grande (55–80 %) | Pequeño (≥ 85 %) |
|---|---|---|
| 0 (regla de P1705) | 59 % (60 × 10: 67 %) | 74 % |
| 3 | 2 % | 6 % |
| 4 | 2 % | 8 % |
| 5 | 3 % | 10 % |
| 6 | 3 % | 12 % |
| 10 (fuera de rango) | 3 % | 36 % |
| 20 | 4 % | 60 % |
| 30 | 4 % | 66 % |

El porqué, medido en las casas a las que se pide: «cuatro días de comida» del regalo grande son cuatro días de **los de abajo** (Meira, unas 40 personas: unas 320 000 kcal), repartidos entre una a tres casas de unas 5 personas (4 000–14 000 kcal al día). A cada una se le piden entre 5 y 45 días de su propia comida; el regalo pequeño (medio día de los de abajo, 40 000 kcal) aún le pide 3 o más. Así el término llega casi siempre a mín(1, …) = 1, el castigo entero, y antes nunca pasaba de `aporte_tope` (lo pedido ≤ el tope de lo que puede dar). Con 3–6 votan en contra 1 110 de 1 129 casas pedidas (grande) y 957 de 1 131 (pequeño). **No he tocado el objetivo ni el valor de diseño: la tabla, para Roi.** Dos salidas que vería yo (diseño, no mías): medir los días contra la comida de los de abajo que se les da por boca de la casa (los días del regalo ÷ las casas que ponen), o contar «días» sobre lo que le sobra a la casa, no sobre lo que come.

**Medido** (release, `galsim_economy_criteria --e4 --semillas 60`, con `aporte_dias_tope` 0, es decir, lo de la segunda vuelta, que da las mismas cifras bit a bit):

| Criterio | 60 × 10 |
|---|---|
| E-M30, «regala» / «nunca» | 39 / 54 (−28 %): cumple; los demás 439 / 437 (+0 %) |
| **E-M30-c, «convida» / «nunca»** | **38 / 54 (−30 %): cumple (−28 a −45)**; los demás 439 / 437 (+0 %, ± 10); 600 propuestos, 320 salen, 307 van |
| AS1 | grande 67 % (cumple), pequeño 74 % (no cumple, 20 × 10) |
| AP1–AP8, E-M31, E-M32, E-M37 | cumplen |

El convite baja algo más que el regalo (−30 % frente a −28 %) aunque sale menos en la asamblea (53 % frente a 67 %): con 0,4 no se pasa del −45 %.

**Pruebas:** un caso nuevo en `test_outside.cpp`: con una copia de los datos con `aporte_dias_tope` 4, la postura de cada casa pedida cambia exactamente −0,8 × (mín(1, días / 4) − lo pedido / lo que puede dar) frente a 0, y sus frases son `pedida` por turno (o `lleva`) y existen en los datos. Sin la E4, ninguna huella cambia (E-M36: 0 de 200 pares). `test_assembly` cuenta 27 frases (antes 23). En debug: ctest sin `galsim_tests`, 168 de 168; `galsim_tests`, 521 casos (el único fallo de la primera pasada era esa cuenta, ya puesta). El sanitize no lo he pasado en esta vuelta. E-M37 dio +28,9 ns en la tanda 20 × 10 con otras compilaciones en la máquina; en la de 60 × 10, −1,3 ns.
