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

## E1c (19-12-2026, rama `claude/economia-e1c`; §15.15 de Roi, P1014–P1023, con las frases de Iria de §15.16)

**Qué entra**
- **Lo justo descuenta lo sembrado por lo bajo (P1015).** `FoodSystem::sown_floor`: habas y mijos con área en el campo y siega antes de la próxima siega de invierno (habas del 1 al 10-VIII, mijos del 1-VIII al 30-IX; nunca escanda ni cebada), con `FoodSystem::crop_yield`, la misma función que ahora usa la siega (una sola definición: área, rendimiento, lo que se guarda de simiente, la primera siega de un campo con zarzas), el factor del tiempo `umbral_anio_malo` y sin ruido. La despensa lo guarda en `LarderHouse::sown_floor` y `sown_crops` y lo vuelve a leer cuando cambian el área, la gente o la siega, o cada 7 días (`Fixed::ratio` es caro).
- **Simiente que cubre la comida (P1017):** si lo que falta de una simiente en rojo cabe en la comida de la casa **sin la bellota** por encima de su lo justo, la simiente queda en ámbar (`seed_covered`, `seed_short_g`); varias simientes, en orden de cultivo, cada una con lo que dejó la anterior. Histéresis como antes.
- **Un aviso por casa y día (P1018):** `kWarnBoth` (4) cuando comida y simiente pasan a rojo el mismo día; dos simientes el mismo día van en uno (`LarderWarning::crops`).
- **Rumor (P1021):** el día que sale un aviso de una casa, y solo ese día, la despensa lee la confianza de las casas que avisan con `AssemblySystem::house_trust` (la misma regla que `open_session`, sin abrirla: abrir una sesión costaba ~10 ns por persona-día) y marca `rumour` si es menor que `confianza_una_cifra` del escalón «realista». El texto lo dice con «Se dice que a la casa de…»; nunca en Una vida ni en el aviso del castro.
- **Texto:** la ficha con «ya descontados … que darán por lo bajo {las habas y el mijo} del campo» y «faltan unos N kg; saldrán de su comida» (con sus singulares); el color sabido de una simiente cubierta, ámbar como mucho (tabla, ficha y barra); `--pruebas` da lo sembrado por lo bajo en kcal y lo que falta de cada simiente. Bellota (`zones_text.cpp`): «Bellota guardada: unas N semanas / una semana / menos de una semana» y el suceso 47 con la **segunda variante** de Iria, «este otoño ya no hace falta salir a cogerla»: una orden del jugador (encargo «recoger», una zona de recolección en el robledal, el modo persona) sí puede mandar a alguien de esa casa a recoger al robledal, aunque nada de lo que coja vaya a la bellota guardada (`zones.cpp`: ni en un encargo ni para una casa llena).
- **Criterios** (`galsim_economy_criteria --e1`): E-M3 nuevo (P1014; la tanda de años malos pasa a 4 años para llegar al 31-VII siguiente), el de antes como informe; E-M14; E-M2c el 1-III, el 1-IX y el 1-XII; E-M13 por tipo y con rumor. `--sin-e1c` (`LarderSystem::set_e1c_for_test`) da el antes con el mismo binario.
- **Ajuste:** `parte_de_fuera` 0 → 0,1 → **0,2** (§15.15, punto 7). Con 0,2 E-M14 sigue sin cumplir por la cláusula de agosto (+6,0 puntos sobre marzo, objetivo ≤ 5): **parado y pasado a Roi**, como pide el encargo.

**Medidas** (100 semillas × 10 años y 100 × 4 de años malos, release)

| N.º | Antes (E1, `--sin-e1c`) | E1c, `parte_de_fuera` 0 | E1c, 0,2 (lo entregado) | Cumple |
|---|---|---|---|---|
| E-M2 | 100 % de 2 612 | 100 % | 99,9 % | Sí |
| E-M2b | 0 % de 4 631 | 0 % | 0 % de 5 428 | Sí |
| E-M2c 1-III / 1-IX / 1-XII | 44,8 / **24,0** / 51,1 % | 44,8 / 29,0 / 51,1 % | 63,0 / 44,3 / 81,8 % | Sí |
| E-M3 (verde < ámbar < rojo) | 38,1 < 70,5 < 90,1 % (112 ámbar) | igual | 53,9 < 85,5 < 91,4 % (145 ámbar; diferencia 31,6) | Sí |
| E-M10 | 1,9 / 5,4 | 1,6 / 4,9 | 1,2 / 6,3 | Sí |
| E-M13 (castro y año normal) | **9,6** | 4,6 | 3,9 (comida 2,4, simiente 1,2, juntos 0,1, castro 0,7; 14 de 3 666 con rumor) | Sí |
| E-M14 rojo / peor mes / ago−mar | **32,5 / 57,7 / +29,0** | **30,5 / 45,6 / +16,9** | 19,9 / 26,1 / **+6,0** | **No** (la última) |
| E-M9 (`galsim_bench --fundacion --perfil --despensa`, mismo momento) | 56–58 ns | — | 63–68 ns; tabla 0,024 ms, ficha 0,019 ms | Sí |

E-M1, E-M11 y E-M12 cumplen en las tres columnas. El E-M3 de antes (informe): ámbar el 1-XI, 0,9 % de 223.

**Por qué agosto sigue alto:** lo sembrado por lo bajo es poco frente a un año de necesidad (solo habas y mijos, al 60 % de un año normal), y el 1-VIII lo justo salta de unos días a 365. Lo que queda de pico es de las casas que salen de la siega de invierno con menos de un año de grano. Las salidas siguientes ya no son parámetros de la despensa: o la comida de fuera de E2 (leche, carne, bellota como entradas previstas), o aceptar el pico (agosto 26 % no pasa del 35 %).

## Calidad 0082: la despensa con una sola voz (P1292–P1296, Antía, 22-12-2026)

- **Una medida para todas las pantallas.** «Llega a la siega» o «se acaba a {primeros/mediados/finales} de {mes}» es la cuenta del semáforo de la casa: lo guardado (con la bellota), lo sembrado por lo bajo y la leche y la carne previstas, a ración entera (`TextGame::food_verdict`). La casa está en ROJO si y solo si la cabecera la pone en «se acaba antes de la siega»; si la histéresis o el mínimo de 14 días la dejan en rojo con fecha después de la siega, va aparte como «muy justa». La cabecera del parte, la tabla, la ficha («baja 3 kg al día · se acaba a mediados de mayo») y la barra usan esa función; las semanas desaparecen de la cabecera (en días donde quedan: el apartado para un año malo, la bellota de la ficha, la línea de «ven que no llega»).
- **El caso 4c de Uxía era un fallo, no un rótulo.** La fecha del castro salía de `FoodLedger::stores()`, que suma la reserva apartada y la bellota, entre la flecha de los últimos 7 días (en otoño, con las pérdidas del almacén, decía febrero con las casas en verde). Ahora `LarderCastro::runs_out` es la suma de lo que cuentan las casas (comida con bellota y lo que vendrá) entre su necesidad: la misma cuenta que las luces. La fila del castro enseña su comida y su bellota, la flecha en los mismos kilos (factor del castro) y dice «a ración entera y con lo que darán lo sembrado, la leche y la carne». El aviso «la comida del castro ya no llega» sale de esa misma fecha. Nada de esto es estado: ninguna huella cambia.
- **«Vive al día».** Con menos de `casi_nada_kg` guardado y sin rojo, la celda dice «vive al día (la leche)» (o la bellota, lo del monte); «casi nada» solo en ROJO.
- **La barra separa comida y simiente** y cuenta las casas de la columna que se ve; la leña dice sus días.
- **«La siega del año que viene»** desde el día de la siega (incluido) hasta el 31-XII, en avisos, barra, tabla y ficha. Las cinco siegas de invierno entran en `FoodSystem::on_day` antes de que la despensa (registrada la última) mire el día, así que ningún aviso del día de la siega es de una casa sin segar.
- **Criterios:** `galsim_economy_criteria --ds [--semillas N] [--anios Y] [--detalle S] [--comprobar]` lee el texto día a día (100 × 2 años, 35 s): DS1 (cabecera, tabla y barra), DS2 («casi nada» fuera del rojo) y DS3 («la siega» sin «del año que viene» desde la siega): 0, 0 y 0.
