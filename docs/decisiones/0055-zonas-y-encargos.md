# 0055 · Zonas de trabajo y encargos en el núcleo y el texto

- **Tipo:** técnica (aplica 0052 §8, 0054 §2, provisionales P478–P480 y la propuesta de `docs/diseno/modos-de-juego.md` §7.5, §7.6, §11.1, §11.2 y §12, P428 y P429). El equilibrio del mando mixto es provisional (Roi) y los nombres, textos, temporadas y cupos esperan la revisión de Iria.
- **Fecha:** 2026-12-17
- **Estado:** aceptada (en main desde ce75c32); revisada con la QA de Uxía en `claude/zonas-qa`
- **Relacionadas:** 0022 (órdenes), 0026 (agenda), 0028 (asamblea, confianza), 0031 (comida), 0037 (habilidades), 0041 (fluidez), 0047 y 0049 (necesidades), 0050 (ayuda, orden 603)

## Contexto

El director pidió poder marcar zonas de pesca, caza, cultivos, leña… «para organizar y hacer que sean más eficaces» (0052 §8). Hasta ahora la agenda mandaba a cada uno a un lugar genérico (`bosque`, `pasto_monte`, `rio_fuente`…) y nadie decidía dónde.

## Decisión

1. **Una zona es un trozo de un lugar de la agenda** (`data/zonas.json`, esquema `zonas`): tipo (campo, pasto, leña, caza, pesca, recolección, piedra y barro), sitio con nombre (14 en Castrolandín, con minutos de camino, hectáreas y calidad), gente pedida por franja, casa (si es campo) y estado. La agenda la lee como un lugar más.
2. **`ZonesSystem`** (`zones.hpp`), registrado el último, detrás de las necesidades y del modo de juego (`LifeSystem`, 0053), para que las partidas guardadas de antes sigan cargando. Apagado y sin estado hasta la primera orden de zona o encargo (o `FoundingOptions::zones`), así que **ninguna huella de oro cambia**. Nadie escribe en otro sistema:
   - la agenda lee las zonas y los encargos al empezar el día (`set_zones`) y, tras la elección libre, manda gente a cada zona abierta: primero quien ya iba a eso, luego quien hacía algo movible (`movibles`: descansar, hilar, moler, recolectar, cazar, acarrear), con prioridad para las casas que dieron menos turnos; quien está en la siega, en una obra o con el ganado no se mueve. Si falta gente, cada franja dice por qué (`why`: fuera de temporada, cupo, aclarado, nadie libre, «en la siega no sobra nadie»…);
   - las zonas leen el plan de hoy y cuentan minutos efectivos, camino (1 o 2 viajes según las dos franjas) y rendimiento = horas × tasa (sorteo en su rango) × calidad × factor del mes × factor de la reserva × capacidad × habilidad;
   - la comida suma al día siguiente las kcal que trajo cada uno (`delivered_kcal`; `FoodLedger::wild`, que solo entra en la huella y en la partida guardada si no es cero).
3. **Límites (reconstrucción y equilibrio, caza-pesca-metodos §4.1):** la leña rebrota (un 25 % de K al año) y una zona por debajo del 30 % queda «aclarada» hasta que se recupere; caza y pesca son logísticas (θ = 2) con un **cupo** por temporada por debajo del cupo prudente r/2 de la biblia (caza 12 %, pesca 15 %) y fuera de él la agenda deja de mandar gente; la caza no se manda de abril a agosto. Cada zona dice en palabras cómo está («aguanta», «se resiente», «aclarado»).
   - **La temporada (QA de Uxía, punto 2):** el cupo cuenta desde el primer mes de los `meses` del tipo (caza, septiembre; pesca, noviembre) y se pone a cero el día 1 de ese mes, no el 1 de enero; el aviso sale una vez por temporada y dice cuándo vuelve.
   - **Fuera de temporada:** un encargo de cazar (o de piedra y barro, que no se saca en noviembre y diciembre) es «no», previsible y en gris (`kOutOfSeason`, 15); la pesca no se para en verano (Iria): la zona deja de mandar gente, pero un encargo de pescar sigue valiendo.
   - **La leña se quema (QA 4):** cada casa gasta de la leñera 1 carga al día de noviembre a marzo y 0,4 el resto (`consumo_casa_alto`, `consumo_casa_bajo`, equilibrio sin fuente). Con 8 casas son unas 1 900 cargas al año; sin zonas se traen unas 1 400 y con la propuesta unas 1 700 (criterios), así que la leñera se vacía en la primera primavera (la partida empieza en marzo con ella vacía) y el texto avisa de septiembre a febrero cuando no llega a 30 días: «La leña no llega al invierno: sube la gente de la zona N». El frío de las necesidades aún no la lee.
4. **Mando mixto (0054 §2, provisional):** las zonas comunes se mandan directamente; un campo se **ofrece** a una casa, que acepta o no (ya tiene campo, sin brazos, queda lejos o «no lo veo», según la confianza de la asamblea).
   - **Cuántos campos caben (QA 1):** las hectáreas del sitio entre `hectareas_campo_casa` (0,75 ha, equilibrio): 2 en las tierras de abajo, 2 en la ladera y 4 en la vega. Una orden de campo donde ya no cabe se rechaza (`kNotPossible`) y el texto lo dice antes de enviarla.
   - **La propuesta (`zona sugerir`, QA 1 y P545 de Roi):** un campo por casa sin campo, llenando primero los sitios más cercanos; para cada tipo comunal, entre los sitios con espacio para él (la mitad de sus `hectareas_utiles`, si tiene reserva) y a `minutos_zona_lejos` (30) o menos, el que más rinde por hora con el camino (calidad × 210 / (210 + 2 × minutos)); si no hay ninguno, el más cercano. Queda: leña en el robledal del valle, caza en el collado, pesca en el vado, recolección en el robledal del valle y piedra en la peña suelta. Cuando el jugador dice un lugar («zona leña bosque»), se coge el cercano (≤ 15 min) que valga: el robledal de la vaguada (QA 15).
5. **Encargos (§7.6)**, con la lógica de la ayuda (603): persona, lugar, qué (explorar, cazar, pescar, recoger, buscar piedra, vigilar) y días (1–10). Respuesta «sí», «sí, pero después» (siega, hasta 62 días) o «no», con su motivo en una frase. Fuera es un brazo menos; vuelve con lo que trae y una línea de lo que vio. «Volver» (711) la hace volver al final del día.
6. **Órdenes 700–703 y 710–711** (`is_zone`), **sucesos 40–44**. Flujo propio `ZONE` (propósitos 1–4) y en la agenda el propósito 6.
7. **Una vida** (0053) veta las órdenes de zona y encargo, como las demás del organizador.
8. **Texto (El común):** `zona <tipo> <lugar|sitio> [casa] [gente N]`, `zona sugerir`, `zona quitar|gente|ofrecer`, `zonas`, `encargo <persona> <qué> <lugar> <días>` y `encargo volver <persona>`, con palabras normales (río, monte, bosque, campo…), que se comparan con `folded()`, la misma función del modo persona.

## Criterios (`galsim_zone_criteria --semillas 50 --anios 2 --largas 20 --comprobar`, 24 s)

«Sin zonas» es la partida de siempre; «con zonas», la propuesta de `zona sugerir` el primer día; los encargos, uno cada 10 días a un adulto al azar de los que no salen en gris (P518). Cifras tras la revisión de Iria y de Roi (P514–P521):

| | Qué | Resultado (por año y castro) |
|---|---|---|
| Z1 | Camino a los campos por hora de trabajo | 6,0 → 4,3 min (−29 %; antes −68 %, cuando los 8 campos iban a las tierras de abajo) |
| Z2 | Leña por hora, camino incluido | 0,229 → 0,302 cargas (+32 %) |
| Z3 | Leña y piedra | 1 412 → 2 164 cargas (+53 %); piedra 0 → 966 cargas |
| Z4 | kcal por hora en caza, pesca y recolección; total (P519) | 85 → 100 (+18 %); 382 000 → 453 000 kcal (+19 %) |
| Z5 | Descanso medio | 88,6 → 87,8 |
| Z6 | Hambre (personas-día sin su ración) | 12,5 % → 12,4 % |
| Z7 | R4: encargos rechazados, sin los que salen en gris (P518) | 15 % (y 14 % «después») |
| Z8 | Zonas con menos gente de la pedida, con motivo | 38 % de las franjas; la siega, las obras o el ganado explican el 52 % |
| Z9 | R6 (1.ª parte): caza y pesca con cupo, 20 años | la reserva más baja, 71 % de K en la caza y 66 % en la pesca |
| Z11 | P514: campos de la propuesta cogidos a la primera | 70 % (276 de 392), justo en el listón: con los campos repartidos, los de la vega (18 min) pueden quedar lejos |

Con el sitio cercano en vez del bueno (QA 15 aplicado también a la ayuda), Z2 caía a +2 %; P545 (Roi) devuelve la ayuda al que más rinde a 30 min o menos.

Una zona de caza o pesca que ha llegado a su cupo no recibe a quien va por su cuenta: trabaja el resto del lugar. Antes la pesca libre vaciaba el tramo de la zona (0 % de K a 20 años).

R6 2.ª parte: con la zona no se puede cazar de más (el cupo para a la gente), así que queda para H1.5, con poblaciones por especie.

## Coste (ADR 0041)

`galsim_bench --fundacion --perfil --years 2 --zonas`: las zonas, 68 ns por persona-día (tope del resto, 100); la agenda pasa de 608 a 694 ns (tope 1 000). Sin zonas marcadas, 0,7 ns.

## Lo que falta

- La cosecha de los campos sigue saliendo de la superficie: la zona organiza y ahorra camino, pero no siembra más.
- ~~La leña la queman las casas (punto 3), pero el frío de las necesidades aún no depende de que haya; la piedra se acumula en el montón y la construcción aún no la gasta.~~ Hecho en ADR 0059 (28b): fuego pobre y sin fuego, la gente va a por leña, el barro sale del montón y la bellota se guarda.
- La caza da kcal continuas hasta H1.5 (poblaciones θ-logísticas por especie).
- Revisión de Iria: nombres de sitios, líneas de lo que se ve, temporadas y cupos. Equilibrio del mando mixto: Roi.
