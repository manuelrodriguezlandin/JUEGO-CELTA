# 0076 · Economía E1, la despensa a la vista (técnica)

- **Fecha:** 2026-12-19
- **Quién decide:** Antía (programación), sobre el encargo de Roi en `docs/diseno/economia.md` §15 (P900–P915) y la revisión de Iria (§15.13); decisiones 0064 (36a) y 0066 (37a).
- **Rama:** `claude/economia-e1`. Las dos etapas de §15.10 (E1a, el núcleo; E1b, lo que se ve) en una entrega.

## Qué entra

- **`LarderSystem`** (`sim/include/galsim/larder.hpp`, `sim/src/larder.cpp`) con `data/despensa.json` (`load_larder`, gemela `check_larder` y lista `LARDER_PARAMETERS` en `tools/validar_datos.py`; caso en `test_robustness.cpp`). Registrado **el último**, detrás del monte. **Nunca tiene estado** (`has_state() == false`): fuera de la huella; en la partida guardada es un bloque vacío. Encendido con `FoundingOptions::larder` (por defecto `false`; lo encienden el texto y `galsim --agenda`; `galsim_bench --despensa`).
- **Solo lectura:** no envía órdenes, no anota sucesos, no usa el azar de nadie. El único azar es la horquilla (flujo **`LRDR`**: semilla, casa y semana), función pura sin estado.
- **Lo justo, el margen y el semáforo** de §15.3 por casa (comida con bellota, simiente de cada cultivo de su siega a su siembra, cabezas por boca frente al nivel del castro) y de lo común (leñera con `lena_aviso_dias` de `zonas.json`, montón con `pile_demand`). Histéresis de §15.3 con el color de ayer.
- **La flecha** (§15.5): de cada casa, sin los días de siega (los de `harvested_today()`); del castro, del `FoodLedger` (entró: leche, carne, monte, bellota, llegados; salió: comido, perdido, fiestas, idos). «Se acaba» frente a la siega (`next_harvest_day`).
- **Avisos** (P913) en memoria de la despensa (los últimos `historia_dias` días): casa en rojo de comida o de simiente y castro que deja de llegar a la siega; uno por casa y cosa hasta `aviso_dias` fuera del rojo.
- **Nuevo en otros sistemas, derivado y de solo lectura:** `FoodSystem::planned_area` (la superficie de la siembra, con la misma función que siembra: `sowing_area`, una sola definición), `FoodSystem::next_harvest_day`, `FoodSystem::houses_processed` (los grupos que la comida ya hizo hoy, para no repetir la pasada por las casas provisionales) y `ConstructionSystem::pile_demand`.
- **Texto:** `despensa` (la tabla), `despensa <casa>` (la ficha, con la barra de dos marcas y las últimas semanas), `despensa castro` (lo común y la semana del castro), la línea «Despensa: …» en el parte y los avisos en el parte, sin cortar el tiempo. En Una vida, `despensa` es la ficha de tu casa, exacta, y los avisos son los de tu casa en tu voz. `--pruebas`: cifras exactas, kcal, histéresis, desvío de la horquilla.
- **Criterios:** `galsim_economy_criteria --e1` (E-M1, E-M2, E-M2b, E-M2c, E-M3, E-M9–E-M13). Prueba `texto_despensa` (guion `sim/tests/guiones/despensa.txt`: el año de `un_ano.txt` mirando la despensa cada estación; misma huella que `un_ano.txt`).

## Decisiones técnicas

1. **La memoria no se guarda** (§15.2 dejaba elegir): la flecha y la línea del tiempo empiezan de cero al cargar («aún sin flecha: N días de cuentas»). Motivo: así la despensa no tiene bloque que validar ni versión que subir, y `texto_guardar` sigue igual. El texto la vuelve a encender al cargar y llama a `observe` para tener la vista del día. Si Roi lo pide, se puede guardar en el sobre del texto (sube `TextGame::kSaveVersion`).
2. **Coste (E-M9):** la primera versión costaba 205 ns por persona-día (otra pasada por `provisional_households` y la superficie de siembra de cada cultivo cada día). Ahora: los grupos y las necesidades que la comida ya calculó (`houses_processed`), la superficie prevista leída una vez por semana o cuando cambia la gente de la casa (§15.9, «E-M9 alto»), la línea del tiempo solo cuando se pide la ficha. **48–51 ns por persona-día** en la fundación (tope 80). La tabla tarda 0,02 ms y la ficha 0,02 ms (`galsim_bench --fundacion --texto`; topes 2 y 1 ms).
3. **Hambre de los criterios:** la ración de una casa nunca baja del 80 % (racionan al 90 %), así que «ración < 80 % 7 días seguidos» no saldría nunca. Uso el contador de hambre de la comida (P106: un miembro que come menos de `umbral_hambre` 7 días seguidos), que es lo que el parte llama «pasan hambre».
4. **Los avisos usan el color exacto,** no el que ve el jugador: el color «sabido» depende de la confianza, que solo se pide al enseñar la vista (abrir una sesión de la asamblea cada día costaría más que toda la despensa). Para Roi: con poca confianza, un aviso dice algo que la tabla enseña con «?».
5. **Escalones de dificultad:** `confianza_dos_cifras`, `confianza_una_cifra` y `horquilla_ancho` de §15.7 viven solo en los `escalon` (el «realista» es el de E1), con `bajo` y `ancho_bajo` para el doble de ancho de «Sin ayudas»: una sola cifra para cada cosa.
6. **«Casi nada» de la simiente:** `casi_nada_simiente_kg` = 1 (propuesta de Iria, §15.13 punto 7), provisional mía hasta que decida Roi.
7. **Columnas de la tabla:** Casa, Comida, Ganado, Bellota y Simiente, en ese orden (la simiente, con varios cultivos, es la más larga y va al final para que la tabla no se descuadre).
8. **`aviso_dias` de 30 a 60** (§15.9, «E-M13 alto»): bajó de 11,3 a 9,6 avisos por castro y año; sigue por encima de 8 (ver abajo).

## Medidas (100 semillas × 10 años y 100 × 3 de años malos, 51 s en release)

| N.º | Resultado | Cumple |
|---|---|---|
| E-M1 | 0 fallos en 474 500 días (casas = libro; flecha = libro sin siega ni simiente) | Sí |
| E-M2 | 100 % de 2 302 hambres con rojo 30 días antes | Sí (ver riesgo 1) |
| E-M2b | 0 % de 4 631 verdes el 1-III con hambre antes del 31-VII (normales, escasos y malos: 0 %) | Sí |
| E-M2c | 44,8 % de 2 321 rojas el 1-III con hambre o ayuda (normales 44,8, escasos 40,7, malos 54,1) | Sí |
| E-M3 | verdes el 1-XI tras siega mala: 0 % de 30; **ámbar: 0 % de 90 (objetivo 30–60 %)**; rojas 42,3 % de 856 | **No** |
| E-M9 | 48–51 ns por persona-día; tabla y ficha 0,02 ms | Sí |
| E-M10 | 1,9 cambios al año de media, 5,4 en la peor casa | Sí |
| E-M11 | dos cifras ≤ 5 %, una ≤ 50 % y la horquilla con lo real: 100 %; color sabido = exacto con confianza ≥ 60: 99,4 % | Sí |
| E-M12 | 0 de 5 partidas distintas con la despensa encendida y apagada (cada día); `texto_despensa`, la huella de oro, la de la fundación y los guiones del texto, iguales; `galsim_food_criteria`, `galsim_herd_criteria --solo base`, `galsim_zone_criteria` y `galsim_conflict_criteria` (tandas cortas) dan la misma salida que main | Sí |
| E-M13 | 0,09 avisos por casa cada 30 días; **9,6 por castro y año normal (≤ 8)**; de ellos, simiente 5 161, comida 3 984, castro 736 en 1 000 años de castro | **No** |

## Riesgos y lo que queda para Roi

1. **El rojo de la comida es el estado normal de media despensa** (34 % de los días de casa; 62 % en agosto): lo justo salta el día de la siega a un año entero de necesidad, y casi ninguna casa guarda un año de grano tras la siega de invierno, porque el mijo, las habas, la carne, la leche y la bellota llegan después. Por eso E-M2 sale al 100 % (todo lo que pasa hambre estaba en rojo) sin decir mucho. Opciones de diseño (de Roi): contar como entradas las siegas de mijo y habas previstas (E2, con la previsión en horquilla), o `parte_de_fuera` > 0 (§15.9).
2. **E-M3 no se puede cumplir moviendo el margen:** una casa en ámbar tiene lo justo hasta la siega, así que no pasa hambre antes del 31-VII por definición (con `margen_comida` 0,10 sigue en 0 %). El criterio necesita otra ventana (el año siguiente a la siega) u otra definición de lo justo.
3. **Simiente:** más de la mitad de los avisos son de simiente: un nacimiento sube la superficie prevista de la casa (se siembra por persona, con los niños) y la simiente guardada en la siega ya no llega por unos kilos, que la comida pone en la siembra. Propuesta: avisar de la simiente solo si la casa no puede cubrir lo que falta con su comida, o contar la siembra por adulto (diseño).
