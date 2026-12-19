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
