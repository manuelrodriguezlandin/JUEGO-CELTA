# 0041 · Fluidez: presupuesto por sistema, perfil y rendimiento en la CI

- **Tipo:** técnica
- **Fecha:** 2026-12-16
- **Estado:** aceptada (en la rama `claude/rendimiento-ci` hasta que Breogán la integre)
- **Relacionadas:** 0029 (rendimiento de la demografía y los nombres), 0040 (prioridades del director: fluidez)

## Contexto

Tras 0040 el director quiere centrarse en gráficos, ambientación, mecánicas y **fluidez**. Faltaba saber cuánto tarda el juego de texto con todo encendido (fundación con agenda, comida y habilidades), qué sistema se lleva el tiempo y cuánto margen hay para Unreal, con un objetivo orientativo de **un año de juego en menos de 2–3 s en el PC**. `ESTADO.md` tenía además pendiente «la prueba de rendimiento en la CI».

## Lo que se encontró

1. **La prueba de rendimiento ya corría en la CI**, sin que se viera: la tarea de Linux GCC usa el preset `release` y la de Windows el `windows` (Release), y `ctest` sin filtro también ejecuta la etiqueta `lento`. En la CI de main (19848f3), `rendimiento_castro_15000` tardó 1,68 s en Linux y 1,88 s en Windows, con un tope de 20 s.
2. **El juego de hoy va sobrado.** Un año de la fundación (28 personas que suben y 68 vivas contando Alto do Castro) cuesta 22 ms.
3. **Pero había tres costes al cuadrado** que no se veían con 28 personas y que sí se notan en cuanto crece un castro: con agenda, comida y habilidades, un castro de 6 000 personas tardaba **51,6 s por año**.
   - Agenda: cada huérfano que se queda solo buscaba pariente entre **todas** las personas vivas del mundo, y si no lo encontraba volvía a recorrerlas para dar con la familia con más adultos. Lo mismo para cada familia sin hogar ni brazos (P83): cada miembro miraba a todas las mujeres que pueden ayudar, y si no había parienta, a todas las familias.
   - Habilidades: cada aprendiz preguntaba «¿es de la familia?» a todos los maestros de su grupo hasta encontrar uno (P129).
   - Como `provisional_households` lo llaman la agenda y la comida, el coste del huérfano se pagaba dos veces al día.

## Decisión

1. **Perfil sin tocar la simulación.** `World::set_observer(SystemObserver*)`: un observador del bucle diario que ve qué sistema corre (y la aplicación de las órdenes), no ve el estado y no cambia nada; sin observador, el bucle es el de siempre. Lo usa `galsim_bench --perfil`. Una prueba de `test_world.cpp` comprueba que la huella es la misma con y sin él.
2. **`galsim_bench` ampliado:** `--fundacion` (la partida del juego; solo se cronometran los años de partida), `--sistemas` (castro con agenda, comida y habilidades), `--perfil` (tiempo por sistema, por día y por persona-día) y `--texto` (lo que tardan las órdenes `dia`, `semana` y `seguir` de `galsim_texto`, con el parte incluido).
3. **Fuera los costes al cuadrado, con el mismo resultado:**
   - Parientes por descendencia (`Descendants` en `agenda.cpp`): dos personas emparentadas dentro de `Ancestry::kMaxDepth` generaciones comparten un antepasado del que la otra desciende; basta bajar desde los antepasados de la primera, en vez de mirar a toda la población. Lo usan el huérfano y el hogar de apoyo (para este, solo hasta `parentesco_maximo_hogar` generaciones en total).
   - La familia con más adultos de cada asentamiento se calcula una vez al día (solo los huérfanos, sin adultos, cambian de familia en ese bucle).
   - La familia que apoya con menos bocas sale de un conjunto ordenado por (asentamiento, bocas, índice) que se actualiza al añadir invitados.
   - Habilidades: la familia del aprendiz (su casa, por su lista de posiciones en el grupo con un cursor que salta a los maestros ya llenos; padres, abuelos, tíos y hermanos, por un índice de hijos) se busca en el grupo; el primer maestro con sitio, con un cursor y una búsqueda binaria del nivel.
   - **Mismas huellas.** Comprobado contra un `galsim_bench` compilado sobre `origin/main`: fundación 1, 20 y 3 años (también con 700 → 280 personas), castro de 150 con sistemas 20 años, de 1 500 y de 6 000 con sistemas un año y castro de 15 000 sin sistemas. Las huellas de oro no cambian. En debug, cada atajo se compara con el recorrido completo antiguo (`assert`), como en 0029; se han pasado los castros de 1 500 (un año) y de 150 (20 años) y la fundación de 700 en debug sin ningún fallo.
4. **CI:** paso propio «Performance (ctest -L lento)» en Linux GCC y Windows MSVC (en Windows tarda lo mismo: 1,9 s frente a 1,7 s), con salida detallada para que los tiempos queden en el registro. El resto de pruebas corre con `-LE lento`. El sanitize es Debug y no registra las pruebas lentas.
5. **Tres pruebas de rendimiento** (etiqueta `lento`, solo en compilaciones optimizadas):

   | Prueba | Qué | Medido (nube) | Tope |
   |---|---|---|---|
   | `rendimiento_castro_15000` | 15 000 fundadores, 100 años, solo demografía | 1,4–1,7 s (CI: 1,7 Linux, 1,9–2,3 Windows) | **8 s** (antes 20) |
   | `rendimiento_sistemas_6000` | 6 000 fundadores con agenda, comida y habilidades, 1 año | 4,2–4,4 s (antes 51,6 s); CI: 3,8 s Linux, 6,7 s Windows | **20 s** |
   | `rendimiento_texto` | un año de `galsim_texto` con sus órdenes y partes | 0,03 s (CI: 0,03 Linux, 0,05 Windows) | **1 s** |

   El tope del castro de 15 000 baja a 8 s porque con 20 s solo cazaba la vuelta del coste al cuadrado entero (42 s); 8 s deja más de 3 veces de margen sobre la CI. El de 6 000 con sistemas queda en 20 s porque Windows tarda casi el doble que Linux (6,7 s); sigue cazando la vuelta de lo cuadrático (51,6 s).

## Medidas (release, GCC, contenedor de la nube de 4 núcleos compartido; lo mejor de 3)

**El juego de texto (semilla 42, fundación de 28):**

| Orden | Tarda | Qué hace |
|---|---|---|
| `dia` | 0,08–0,1 ms | un día y su parte |
| `semana` | 0,13–0,45 ms | una semana |
| `seguir` | 4–6 ms | hasta la víspera de la siguiente asamblea (unos 90 días) |
| un año entero | 22 ms de núcleo, ~30 ms con los partes | |

Con una fundación 10 veces mayor (700 → 280; 687 vivas): `dia` 1 ms, `seguir` 47–75 ms, 272 ms por año.

**Qué sistema se lleva el tiempo** (fundación de 28, un año; 880 ns por persona-día):

| Sistema | µs por día | ns por persona-día | Parte |
|---|---|---|---|
| agenda | 37,5 | 549 | 63 % |
| habilidades | 12,4 | 182 | 21 % |
| comida | 9,5 | 140 | 16 % |
| demografía, nombres, asamblea y órdenes | 0,3 | 4 | 0,5 % |

**Crecimiento con el castro** (con agenda, comida y habilidades; un año, medido seguido con el `galsim_bench` de `origin/main` y el de la rama, misma huella):

| Castro | Antes (main) | Después | ns por persona-día, después |
|---|---|---|---|
| 150 (158 vivas; media de 20 años) | 81 ms | 84 ms (ruido) | ~1 500 |
| 1 500 | 2,42 s | 0,95 s | 1 790 |
| 6 000 | 51,6 s | 4,4 s | 1 930 |
| 15 000 | sin medir (minutos) | 14 s | 2 560 |

Queda algo por encima de lo lineal de 6 000 a 15 000 (caché y la ventana de solteros de 0029), nada al cuadrado.

## Presupuesto por sistema (para Unreal)

Objetivo: **un año de juego en menos de 2 s de núcleo** en el PC (el PC del director será, como poco, tan rápido como la nube; se medirá allí con `galsim_bench --perfil`, `docs/tareas-pc.md`).

| Sistema | Presupuesto por persona-día | Hoy (castro de 1 500) |
|---|---|---|
| agenda | ≤ 1 000 ns | 700 |
| habilidades | ≤ 800 ns | 640 |
| comida | ≤ 600 ns | 450 |
| demografía, nombres, asamblea | ≤ 100 ns entre todos | 6 |
| construcción (0043) | ≤ 150 ns | 103 (fundación, 50 años; 66 a 10 años) |
| necesidades (0047) | ≤ 100 ns | 36 (fundación, un año; 84 por persona con necesidades) y 44 en un castro de 6 000 con sistemas ; con A2a (0049, mojarse y salud): 59–62 en la fundación, **153 ns por persona con necesidades, objetivo ≤ 150 pendiente** (150 en la última medida, con la máquina cargada), y la agenda pasa de 620 a 645 con la lluvia |
| zonas y encargos (0055) | ≤ 100 ns | 68 en la fundación con la propuesta de `zona sugerir` (dos años; 0,7 sin zonas marcadas), y la agenda pasa de 608 a 694 (tras la revisión de Roi, P519–P521; con la máquina cargada) |
| mando: prestigio y rangos (0062) | ≤ 50 ns | 10,5 en la fundación con las zonas sugeridas (diez años; 69 vivas de media contando Alto do Castro, unos 24 por persona del castro), 0,6 sin mando; casi todo es leer el registro del día y el cierre de cada estación |
| vecinos y robo (0063, etapa 2) | ≤ 15 ns (CF20, P682; dentro de los 100 de CF14) | 8–9 en la fundación (diez años, 69 vivas con Alto do Castro): un flujo al día, diez vecinos y los pares de cercanos |
| reclamación de los robos (0063, etapa 3a) | vecinos más conflictos ≤ 25 ns (CF20 de la 3a, P719) | 2,7–2,8 los conflictos y 8,7–8,9 los vecinos (11,5 juntos) en la fundación (`galsim_bench --fundacion --perfil --conflictos --mando --zonas --years 10`): solo los conflictos abiertos (unos pocos) y el registro del día anterior; las casas de la comida solo el día que un conflicto da un paso |
| causas de dentro (0063, etapa 3b) | vecinos más conflictos ≤ 35 ns (CF20 de la 3b) | 24,6–24,8 los conflictos y 9,0–9,6 los vecinos (≈ 34 juntos) en la fundación (`galsim_bench --fundacion --perfil --conflictos --mando --zonas --years 10`): una pasada al día por las personas del castro (dos franjas de la agenda), listas de trabajo como miembros sin reservar memoria cada día, un flujo al día por disparador, los vecinos que existen una vez al año y los miembros de una casa apartada una vez por semana; sin la pasada, 3,6 |
| vida: charlas con tema de Una vida (0070, M2) | ≤ 100 ns («el resto») | **203–205 en la fundación en Una vida (excepción, P933; optimización pendiente)**: solo trabaja para la persona llevada (14 µs por día, sin depender del tamaño del castro), así que en un castro grande la cifra por persona-día baja; en El común, 0,7. Total de la fundación: 1 630 en Una vida y 1 330–1 360 en El común (`galsim_bench --fundacion --perfil [--vida]`) |
| el monte que vuelve (0075, M1a) | ≤ 20 ns (MV8) | 12–14 en la fundación (`galsim_bench --fundacion --perfil --monte`, un año, 68 vivas de media con Alto do Castro; 0,6 sin monte): una pasada al día por unos 40 nodos y la carga una vez al mes; los rozadores van en la agenda, solo con un campo por rozar |
| la despensa a la vista (0076, E1 de la economía) | ≤ 80 ns (E-M9; dentro de «el resto») | 48–51 en la fundación (`galsim_bench --fundacion --perfil --monte --mando --despensa`, 5 años; 69 vivas de media con Alto do Castro; 0 sin despensa: solo la encienden el texto y `galsim --agenda`): una pasada al día por los grupos que la comida ya hizo (`houses_processed`), la superficie prevista una vez por semana; la tabla de `despensa` 0,02 ms y la ficha 0,02 ms (`--texto`) |
| comida por clases y previsión (0079, E2a–E2b de la economía) | dentro de la comida (≤ 600) y de la despensa (≤ 80) | la comida pasa de 188 a 207 ns por persona-día (las ocho clases de cada parte: sumar, quitar y repartir con división entera exacta); la despensa de 62 a 73 (`galsim_bench --fundacion --perfil --despensa`, el mejor de tres; 64 en `galsim_economy_criteria --e2`): la previsión se calcula una vez por estado de lo visto del año y castro (caché derivada), lo justo con ella una vez por semana, el día de un suceso del tiempo o si cambia el ganado, y el plan del ganado una vez por semana solo con un sacrificio antes de la siega |
| despensa v2 (0084, D1–D2: cinco estados, raya C e historia) | ≤ 80 ns (+5 lo semanal; DV8) | **842 instrucciones por persona-día frente a 983 en main y unas 1 450 antes del arreglo** (callgrind de `galsim_bench --fundacion --despensa --years 20`, 506 374 personas-día; misma huella que main): en reloj, 94–115 ns el mejor de seis en la nube cargada (main 105–122), unos 77–80 en una máquina sin carga a ~0,09 ns por instrucción. Lo que queda: lo diario ~720 (la suma de las casas de la comida, los estados de cada cosa, la historia de D2 ~90, `pile_demand` de la construcción ~44 a los 20 años porque recorre todas las obras) y lo semanal ~120 (lo que se suele dar de E3b, ya en main). Arreglos (DV8): el producto `Fixed` en línea (`fixed_detail::mul_raw`) y la división `Fixed` sin bucle bit a bit cuando cabe (bit a bit iguales; prueba de anchos en `test_fixed.cpp`), constantes de los datos una vez, el suelo de la previsión compartido entre J y C, superficies previstas por grupos de cultivos, y los vectores del día reutilizados. **Pendiente de medir en el PC**; si pasa de 80 allí: un índice de obras abiertas en la construcción (−40) y la tasación semanal desde el trueque de la semana (−60) |
| casas grandes y pares de casas (22-12; ayuda entre parientes E2c-2, niños nunca solos P505, cuidar §28.3) | sin presupuesto propio: dentro de la agenda, la comida y las necesidades | **`rendimiento_sistemas_6000` pasó de 4,4 s a 372 s y luego a 40–45 s; hoy 7,9 s** (nube cargada; tope 25 s), con la misma huella (296566a991b41a13; también fundación con y sin vida, despensa, conflictos, monte y mando, y castro de 150 a 20 años, contra el binario de antes). Tres costes al cuadrado: (1) `house_bond` por cada par de casas con dos `head_of`, cuatro `kinship` de la asamblea y cuatro más del grado 2: ahora `FoodSystem::Bonds` saca las cabezas una vez y, por casa, los parientes subiendo a los antepasados y bajando por el índice de hijos (una fila por casa y semana; en debug cada par se compara con `house_bond`); lo usan la ayuda (pasos 2 y 3), el trueque y la previsión de las órdenes; (2) en la agenda, el castro de la prueba tiene una casa con un tercio del castro (los huérfanos fundadores van a la casa con más adultos): cuidar recorría la casa por cada miembro y los niños la recorrían por niño y franja; ahora los enfermos en cama de la casa una vez, quién está en cama una vez por persona y día (`in_bed`), y en las casas de 24 o más los primeros capaces de cada franja y sitio (en debug se compara con el recorrido); (3) en las necesidades, la casa de cada persona se buscaba en una lista: ahora por índice. Por persona-día en el castro de 6 000: agenda 7 999 → 1 312, comida 7 593 → 1 050, necesidades 1 697 → 233, habilidades 1 179 → 973 (siguen por encima del presupuesto en ese castro; en la fundación no cambian) |
| duelo de la casa y reuniones (P854–P856, P1546, P1548, P1584, P1587; ADR 0026) | dentro de la agenda (≤ 1 000 ns) | **unas 6 instrucciones por persona-día** (callgrind de `galsim_bench --fundacion --years 5`, solo `AgendaSystem::on_day`: 1 317 896 044 frente a 1 317 130 447 con `dias_duelo` 0, unas 128 000 personas-día con Alto do Castro; menos de 1 ns): la captura lee el registro desde el último plan, y la puerta y las visitas tras un nacimiento (`Descendants`) solo el día que toca. La agenda entera, unas 10 300 instrucciones por persona-día en esa partida |
| **total del núcleo** | **≤ 2 500 ns** | **1 800** |

- Con 2,5 µs por persona-día, 2 s por año dan para **unas 2 200 personas simuladas al detalle** (hoy, con 1,8 µs, unas 3 000). Más allá, el mundo vivo tiene que ir **por niveles de detalle** (agregado lejos del jugador), como dice la visión.
- En Unreal: con 2 000 personas un día cuesta 4–5 ms; a la velocidad más rápida (un año en 2 s, 5,5 ms por día) el núcleo cabe si corre **en su propio hilo** y da días enteros a la capa gráfica, nunca dentro del fotograma de 16,6 ms.
- Un sistema nuevo trae su línea en esta tabla; si se sale, se mira con `galsim_bench --perfil` antes de integrarlo.

## Consecuencias

- Cuesta lo mismo en el juego de hoy y mucho menos en castros grandes; las huellas no cambian.
- Las compilaciones de depuración son algo más lentas en castros grandes por las comprobaciones de equivalencia.
- El perfil por sistema es una orden (`galsim_bench --perfil`) que puede correr el director en su PC.
