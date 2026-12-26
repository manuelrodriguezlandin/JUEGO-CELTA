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
