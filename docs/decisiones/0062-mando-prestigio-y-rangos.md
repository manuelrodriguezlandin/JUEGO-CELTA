# 0062 · El mando de El común: prestigio, rangos, Mandar e Imponer (27a)

- **Tipo:** técnica (aplica la decisión 0058 §4, pregunta 27 → a, y las provisionales P444–P447). Lo añadido al programar y medir va como provisional (P650–P655) y está preguntado a Roi; sus respuestas, en P656 (umbrales 65 y 85), P657 (casa cargada) y P658 (prueba y criterio de Imponer).
- **Fecha:** 2026-12-17
- **Estado:** aceptada (Antía); los valores de equilibrio, pendientes de Roi
- **Relacionadas:** 0028 (asamblea y confianza), 0055 (zonas y encargos), 0041 (fluidez), 0060 (orden de programación: prestigio y conflictos primero), `diseno/modos-de-juego.md` §4.10 y §7.6, `diseno/conflictos.md` §6.2 (zanjar)

## Contexto

El director eligió la 27a: el mando se gana cuidando a las casas y se gasta al imponer. Hacía falta, antes que los conflictos (C1), una reserva de prestigio, los cuatro rangos, el «Mandar» de cada «no» y lo que zanjar (P597) necesitará: leer el rango y gastar prestigio con su motivo.

## Decisión

1. **`PrestigeSystem` (`prestige.hpp`, `data/mando.json`, `load_prestige`)**, registrado **el último** (detrás de las zonas; los bloques guardados son posicionales). Apagado y sin estado hasta `enable`: `FoundingOptions::prestige` (por defecto `false`, así que **ninguna huella de antes cambia**); lo encienden el texto (`GameOptions::founding.prestige = true`) y `galsim --agenda` (para que `texto_repeticion` cuadre). **Nunca en «Una vida»** (las órdenes 750–759 las veta el modo).
2. **Prestigio 0–100** por castro, empieza en `prestigio_inicial` (30). Al cerrar cada estación (el primer día de la siguiente), con las casas de la asamblea (`AssemblySystem::houses`):
   - **casa mal** (−`prestigio_casa_mal`, 2): alguien de la casa pasó hambre en la estación (una mirada semanal a `FoodSystem::hunger_of` ≥ `hambre_baja_dias`), sin techo al cerrar el invierno, o **cargada** de encargos: 2 o más (`encargos_casa_cargada`) aceptados en la estación **y por encima de la media** (P657; antes, solo la más cargada con 3 y el doble de la media; si todas llevan lo mismo, ninguna se queja);
   - **casa bien** (+`prestigio_casa_bien`, 2): ni mal, ni sin techo, y sin más encargos aceptados que la media (redondeada hacia arriba).
   Los encargos se cuentan del registro del día (sucesos 43 con «sí», «después» o mandado). Los aciertos, mediar, defender, banquetes y repartos llegarán con sus sistemas (las causas ya están reservadas, `prestige_code`).
3. **Gastar con su motivo (lo que usará zanjar):** quien ejecuta el mandato comprueba `can_spend(mundo, castro, cantidad, rango_mínimo)` y anota el suceso **48 `kPrestigeSpent`** (castro, persona u orden, `prestige_value(cantidad, causa)`); el prestigio lo resta en su `on_day` del mismo día. `available()` descuenta lo ya anotado hoy, así que dos mandatos el mismo día no gastan dos veces lo mismo. Nadie escribe en otro sistema. Causas: 1 casas bien, 2 casas mal, 3 mandar, 4 imponer, **5 zanjar** (reservada para C1).
4. **La confianza se mueve (P650).** La confianza sigue siendo la de la asamblea (0028). El prestigio guarda un **desplazamiento por persona** (escrito en todos los miembros de la casa, como hace la asamblea) que la asamblea suma a la suya (`effective_trust`, acotado 0–100) al votar y en `trust_of` (lo que leen las zonas para el «sí» de un encargo y el texto). Sin el prestigio encendido el desplazamiento es 0 y todo da **bit a bit lo de antes**. Cambia: +`confianza_casa_bien` (1) y −`confianza_casa_mal` (2) al cerrar la estación; −`confianza_mandar` (6) × (1 + lo ya mandado a esa casa en la estación) a la casa a la que mandas (P653); −`confianza_imponer` (5) a cada casa que votó en contra de lo que impones. Lo que resta insistir sale de la confianza propia de la asamblea, no del desplazamiento. Cada cambio es un suceso 13 `kTrustChange` con su causa nueva (`trust_cause` 2–5).
5. **Rangos (P445, P652).** Del **promedio de la confianza de las casas ponderado por su peso**, como en la votación, al cerrar cada estación, con los umbrales de `mando.json` (30, 65, 85; P656, antes 55 y 75): «Te oyen», «Te escuchan» (Mandar), «Te siguen» (zanjar, P597), «Mandas» (Imponer). **Un escalón por cierre como mucho, y nunca hacia arriba en el primer año** (P652: las casas llegan con la confianza de antes, sorteada 40–70 por la asamblea, media ≈ 55; sin esta regla 18 de 20 partidas estaban en «Te siguen» en el primer cierre). Al fundar se empieza, como mucho, en «Te escuchan». Suceso **50 `kRankChange`**.
6. **Mandar (orden 750, `kCommandErrand`; la reclaman las zonas).** Mismos parámetros que el encargo (710). Solo vale si esa persona dijo **que no a ese encargo en la última semana** por una razón de voluntad (P651: «No lo veo», «ya dimos bastante», la siega); no se manda a nadie en cama, con un niño de pecho, con un enfermo en casa, demasiado joven o mayor, ni a una segunda persona de una casa que ya tiene a alguien fuera. Si hoy le pasa algo de eso, se rechaza con su razón; si no, **va porque lo mandas**: respuesta nueva `zone_code::kCommanded` (3) en el suceso 43 y se paga. **Precio** = `mandar_min` + (100 − confianza de su casa) × (`mandar_max` − `mandar_min`) / 100, +`mandar_razon_fuerte` (3) si la razón era «ya dimos bastante» o la siega, entre 5 y 15 (P444). Desde «Te escuchan» y con prestigio suficiente; si no, `kNotPossible`.
7. **Imponer (orden 751, `kImpose`; la reclama la asamblea).** Sujeto: el número de la orden de una propuesta del castro del jugador que **se aplazó o no salió** en la asamblea de **esta estación** y que no se ha impuesto ya. Solo con «Mandas». **Precio** = `imponer_min` + parte del peso en contra × (`imponer_max` − `imponer_min`), 20–40 (P444). Se añade una decisión nueva (la misma, «sale adelante» con las cantidades de la opción) con el día de hoy y el número de la orden 751, así que la comida y la construcción la ejecutan como cualquier norma sin tocar el formato.
8. **Voz rival (P446, P655).** Tras `estaciones_voz_rival` (2) cierres seguidos en «Te oyen», la cabeza de la casa con más peso en la asamblea habla por las casas (suceso **51 `kRivalVoice`**, valor 1); se apaga tras otros tantos cierres fuera de «Te oyen» o si muere o se va (valor 0). **Sus efectos** (proponer por su cuenta, que algunas casas la sigan en los encargos) esperan al diseño de Roi: hoy solo existe, se ve y se mide (R11). La fisión (ADR 0010) no está en este paso.
9. **Sucesos 48–51 y órdenes 750–759.** `modos-de-juego.md` proponía 720–729 para el mando y `monte.md` usa la 720 para quemar: **720–749 quedan para el monte**, el mando va en **750–759** (`order_kind::is_command`). Zanjar irá con los conflictos (820–827, `conflictos.md`), gastando con la causa 5.
10. **Bloque guardado:** huella de `mando.json`, castros (prestigio, rango, confianza media, estación abierta, cierres en «Te oyen», rival, cuentas de la estación y de la anterior, contadores) y, solo lo que no es cero, los desplazamientos de confianza y lo de la estación por persona (hambre, encargos, mandados). Vacío sin mando, así que una partida de antes carga. Lo rechaza si los valores salen de rango, los ids no van en orden o sobra o falta algo (`test_robustness.cpp`).
11. **Texto (`command_text.cpp`):** en el parte, «Prestigio: 46 · Te escuchan» (y la voz rival si la hay); bajo cada «no» de un encargo, **Dejarlo · Pedírselo a otra casa: «encargo 7 explorar monte 3» (Reburrus) · Mandar · 10: «mandar 43»**, con «te falta prestigio (tienes N)» o «con «Te oyen» no te escuchan» cuando no se puede; la línea del mandado («sale … porque lo mandas (−10 de prestigio; su casa te escucha menos). Ayer te dijo: «No lo veo»»); la cuenta de cada cierre, el cambio de rango con lo que abre o cierra y, tras perder una votación con «Mandas», «Imponer · 30: «imponer N»». Órdenes `mandar <persona>` e `imponer <n.º>`.

## Criterios (`galsim_prestige_criteria --comprobar`; `--largo` para R11 con 100 partidas)

Tres jugadores desde la misma fundación (detalle en la cabecera de la herramienta): **cuida** (zonas sugeridas, un encargo por estación a la casa con menos), **descuida** (sin zonas, un encargo a la semana a cualquiera) **tirano** (zonas, un encargo a la semana a cualquiera y manda cada «no» que puede; propone en cada asamblea e impone si llega a «Mandas») y **cuida e impone** (R9e, P658: cuida como el primero y, desde «Mandas», sondea cada opción de cada propuesta en cada asamblea, propone la primera que las casas rechazarían e impone lo que pierda).

| | Qué | Medido (17-12, con P656 y P657) | Pide | |
|---|---|---|---|---|
| R9a | Mandatos que permite al año el prestigio ganado con las casas (cuida; precio de referencia 10) | 5,3 | 5–8 | cumple |
| R9b | Lo mismo, descuida | 1,1 (antes 2,9); 4,8 casas bien y 3,1 mal por estación | 0–2 | cumple |
| R9c | «Te siguen» en el primer año (cuida) | 0 de 20 | 0 | cumple |
| R9d | «Te siguen» del 3.º al 5.º año (cuida) | 16 de 20; año medio 3,6 (1 nunca en 6 años) | la mayoría | cumple |
| R9e | Cuida e impone, 20 partidas de 15 años: llega a «Mandas» · impone antes de bajar de «Mandas» · extinguidos | 18 de 20, año medio 9,2 · **0** (ninguna votación se pierde con «Mandas») · 0 | mayoría, 7.º–11.º · 1–3 · 0 | **no cumple** con las propuestas de dentro; se mide de nuevo en C1, etapa 5 (P659) |
| R11a | Voz rival con un tirano, 100 partidas de 20 años | 94 % (96 caen a «Te oyen»; antes 72 %) | > 50 % | cumple |
| R11b | Castros extinguidos | 0 | 0 | cumple |

Tiempos (release, 4 núcleos): `--comprobar` 34 s (R9e, 11 s); `--comprobar --largo` 1 min 37 s.

- **R9b (P657):** con «casa cargada = 2 o más encargos y por encima de la media», el que descuida tiene 3,1 casas mal por estación y baja a 1,1 mandatos al año; quien cuida no cambia (reparte un encargo por estación a la casa con menos). Riesgo (Roi): la confianza que hunde quien descuida no vuelve sola hacia su base.
- **R9d (P656):** con «Te siguen» en 65 y «Mandas» en 85, ver la tabla.
- **R9e (P658): Imponer no se usa nunca.** El jugador «cuida e impone» sondea (`AssemblySystem::probe`, idéntico a la votación real) todas las opciones de todas las propuestas sin vecino en cada asamblea, también antes de «Mandas», para contar cuántas perdería: con «Te escuchan» 387 de 2 323 (16,7 %), con «Te siguen» 64 de 3 226 (2,0 %) y con «Mandas» **0 de 3 291**. Con la confianza media ≥ 85 el apoyo triplica el umbral (≈ 4,5 frente a 1,5 en la semilla 3), así que en el rango que permite imponer no hay nada que imponer. Las propuestas con vecino (alianzas…) no se probaron. Es diseño: va a Roi (en el tablón). **Respuesta de Roi (P659):** Imponer se queda en «Mandas» (27a) y vive en la propuesta 113 de los conflictos, donde las casas del pleito y sus parientes votan por su interés y no por su confianza; R9e se mide en la etapa 5 de C1 con CF22. La prueba `test_prestige.cpp` sí ejercita Imponer con el gancho `set_test_rank` (precio 20–40 lineal con el peso en contra, −5 a cada casa en contra, la comida lo ejecuta desde ese día, no se impone dos veces).
- **R11:** con P657 sube al 94 % (el tirano también carga casas). El tirano agota su prestigio y manda unas 41 veces en 20 años (precio medio ≈ 11); nunca llega a «Mandas», así que no impone.

## Tras la QA 1 (Uxía, `qa/mando-qa1.md`; Roi, 17-12 noche): P685–P691, por programar

- **Mandar (P685, P686):** vale el último «no» de voluntad de la semana **si después no dijo que sí, «después» ni fue mandada** y hoy no está de encargo; un mandato que falla no anota otro «no». El texto comprueba al escribir persona, «no» vigente, rango, razón y prestigio, y cita la frase del parte.
- **Cierre (P687, P688):** una línea por casa mal y por casa neutra con su motivo; la cuenta dice lo que cambia de verdad en el tope; la barra y el cierre enseñan la confianza media frente al siguiente umbral; `--pruebas` da las cifras.
- **El tirano (P689):** casa mandada en la estación, neutra (dos veces, mal); mandar resta la mitad a las casas parientes; **la voz rival nace también de una casa resentida** (< 30 dos cierres seguidos), con aviso en el primero. Parámetros nuevos en `mando.json`: `confianza_mandar_parientes` (50 %) y `voz_rival_rencor` (30).
- **Arriba (P690):** sin tope ni desgaste antes de C1; «a rebosar» en 100; R18 en la etapa 5 de C1.
- **Criterio nuevo R17 (tirano corto),** en `galsim_prestige_criteria --comprobar`: 40 tiranos de 3 años: voz rival antes del 3.er año en **≥ 50 %** y alguna casa resentida antes del 2.º en **≥ 60 %**; 20 que cuidan, 6 años: voz rival en **≤ 10 %**; 20 que descuidan, 6 años: **≤ 50 %**. R9 y R11 deben seguir cumpliendo. Medido por Roi con un parche de prueba ((2) y (3) de P689, sin (1)): 68 % y 62 %; 5 %; 35 %; R9 y R11 sin cambios (R11a 100 %).
- **Sondeo (P691):** agrupa las frases por bando; las del otro lado, con «aunque» en la línea de la casa.

## Coste (ADR 0041)

`galsim_bench --fundacion --zonas --mando --perfil --years 10` (opción nueva `--mando`), tres veces: **10,3–10,5 ns por persona-día** (69 vivas de media contando Alto do Castro; unos 24 por persona del castro), el 0,8 % del núcleo; sin mando, 0,6. Presupuesto en 0041: ≤ 50 ns. Lo que pesa es leer el registro del día y el cierre de cada estación (las casas de la asamblea, una vez cada 91 días).

## Encaje histórico (Iria, 17-12-2026; detalle en `diseno/modos-de-juego.md` §4.10.7)

- **Prestigio que se gana sirviendo a las casas:** [DEBATIDO]/[RECONSTRUCCIÓN]. Estrabón III 3, 7 solo dice que comen sentados «por edad y rango»; la idea de un ascendiente que se gana y se pierde viene de la lectura segmentaria de Sastre (2004: 109), construida sobre castros leoneses y que él liga a los grandes castros tardíos, y, por analogía lejana, de Tácito, *Germania* 11 («más con la autoridad de persuadir que con el poder de mandar»). Otros autores ven jerarquías más marcadas, sobre todo en el sur y en la fase final (`historia/04-hierro-castreno/cooperacion-y-conflicto.md` §7).
- **«Te oyen», «Te escuchan», «Te siguen»:** [RECONSTRUCCIÓN] con esa analogía. «Mandar» un encargo rechazado no es una orden con fuerza de ley: es insistir con tu crédito, y por eso la casa te escucha menos.
- **Zanjar (desde «Te siguen»):** [RECONSTRUCCIÓN]; es un arreglo que las casas aceptan por el peso de quien lo propone, no un juicio ni una sentencia, y una casa que no se fía puede negarse (29c, 0060).
- **«Mandas» e Imponer una votación perdida:** **licencia creativa** (§4.10.7), sin base en las fuentes para el 300 a. C.; va al códice en «¿Quién mandaba en un castro?».
- **La voz rival:** [RECONSTRUCCIÓN] (la autoridad que pierde quien abusa pasa a otro cabeza de casa); la fisión del castro, cuando llegue, también.
- **El icono del prestigio es una fíbula de bronce**, no un torques: hacia el 300 a. C. no hay torques en Castrolandín (P72, `indumentaria-y-aspecto.md` §1 y §6).

## Lo que falta

- Las demás causas de prestigio (aciertos de una propuesta, mediar, defensa, banquetes, repartos) con sus sistemas; zanjar con C1 (causa 5, `can_spend(…, kFollowed)`).
- Los efectos de la voz rival y la fisión (P668, P669) y lo de la QA 1 (P685–P691).
- Mandar en la oferta de un campo (P514 ya tiene «ofrécelo a otra casa»).
- En Una vida, el prestigio de tu persona (§4.10.2): con las conversaciones (M2).
