# Los vecinos de Castrolandín · Ficha para los vecinos simplificados (0060 §4)

> **Encargo:** decisión [0060](../../decisiones/0060-ronda-25-29-32-incursiones-conflictos-vecinos-y-fuego.md) §4 (31a): de 3 a 5 castros de la comarca y «los de fuera», cada uno como un registro con tamaño, hambre, parentesco, fama y cuentas pendientes. Primera pasada de Iria, 17-12-2026; **pendiente de revisión independiente**.
>
> **Qué no se repite aquí:** la tabla de los 14 castros de Cuntis (Ayán coord. 2002: 50–57) y la de vecinos posibles están en [`castrolandin.md`](castrolandin.md) §1.5; Alto do Castro tiene su propia ficha ([`alto-do-castro.md`](alto-do-castro.md)); la relación entre los dos castros, en [`../04-hierro-castreno/cooperacion-y-conflicto.md`](../04-hierro-castreno/cooperacion-y-conflicto.md) §8–§9; las distancias de boda, en [`../04-hierro-castreno/parentesco-y-parejas.md`](../04-hierro-castreno/parentesco-y-parejas.md).
>
> **Nota de verificación (17-12-2026).** Leídos antes y citados por las páginas que se leyeron: Ayán coord. (2002), Parcero Oubiña (2000), Cobas y Parcero (2006), Nión-Álvarez (2022). Nuevo de hoy: la posición de los lugares sale del **Nomenclátor Geográfico Básico de España** del IGN (servicio WFS, consultado el 17-12-2026), y el relieve entre castros, del **MDT25 del IGN** (ya descargado para los renders) y del **Copernicus DEM GLO-90** (para Castrovite, fuera del MDT25). Bloqueados desde la nube: el catálogo de patrimonio del PXOM de A Estrada (`www.aestrada.gal`), la web de turismo de A Estrada, *Cuadernos de Arqueología* (Navarra) y las actas del CHAM (Lisboa), donde está el estudio LiDAR de los castros de A Estrada; *Trabajos de Prehistoria* no respondió. Pendientes en [`../../tareas-pc.md`](../../tareas-pc.md) §4.

## 1. Resumen

- **Corrección importante [CONSENSO sobre la posición; cálculo propio la distancia]:** **Castrovite no está en la comarca inmediata.** El lugar de Castrovite (parroquia de Orazo, A Estrada) está a **unos 21 km al ENE** de Castrolandín, al otro lado de la sierra que cierra Cuntis por el nordeste y de los valles de A Estrada. La biblia lo llamaba «vecino» porque A Estrada linda con Cuntis, pero Orazo está en el otro extremo de ese municipio. A pie son unas 6–7 horas: es un **vecino lejano**, con quien casarse es raro y con quien no se comparten lindes ni monte.
- Los **vecinos cercanos** tienen que salir del inventario de Cuntis (Ayán coord. 2002: 50–57): castros catalogados **[CONSENSO]**, pero **ninguno excavado ni fechado [SIN VERIFICAR la cronología]**, así que su existencia hacia el 300 a. C. es **[RECONSTRUCCIÓN]**.
- **Propuesta:** cuatro vecinos cercanos (Meira, Xinzo, Montesandeu y Castroloureiro, a 2–4,5 km) más Castrovite como vecino lejano y documentado. Alto do Castro sigue simulado persona a persona (0060 §4). Sebil, el castro más alto, queda como **castro viejo en ruinas** o como sexto vecino opcional (§3.6).
- **«Los de fuera»:** cuatro direcciones con gente sin parentesco a 8–30 km: la costa de Arousa (oeste), el valle del Ulla (norte), el valle del Lérez (sur) y las tierras altas del este. Ningún nombre de pueblo sirve con seguridad para el 300 a. C. **[DEBATIDO]**.
- **Tamaños:** nadie ha medido ni estimado la población de ninguno; los rangos de §2 son **[RECONSTRUCCIÓN]** por analogía con Alto do Castro (Parcero 2000: 92) y con lo que dice el propio inventario («pequeño», «el más grande»).

## 2. Parámetros para la simulación

Distancias y rumbos: cálculo propio desde la croa de Castrolandín con las coordenadas UTM del inventario de Ayán coord. (2002) (sin datum declarado; la diferencia entre ED50 y ETRS89 mueve los puntos unos 200 m, pero casi igual a todos, así que apenas cambia las distancias entre ellos). Rumbos en 16 puntos, con el ángulo desde el norte (corregido el 17-12-2026 tras el cálculo de Xoán: Meira, Sebil y Castroloureiro se habían redondeado a 8 puntos). Castrovite, con la coordenada del lugar en el Nomenclátor del IGN (el castro está «en el punto más alto del lugar», según fuentes divulgativas: error de hasta 1 km). «Qué los separa»: perfil del MDT25 entre los dos puntos; un cauce es «río» si drena más de 20 km² y «arroyo» si drena unos 5–10 km² (mismo método que `tools/render/cauce.py`). El **tiempo a pie** es una cuenta propia (distancia × 1,3 por el camino, a 4 km/h, más algo por las cuestas), **[RECONSTRUCCIÓN]**.

| Vecino (nombre de hoy) | Cómo lo llama la gente (propuesta, guía §4.5) | Distancia y rumbo | A pie | Qué los separa | Altitud (inventario) | Población hacia el 300 a. C. | ¿Activo hacia el 300 a. C.? | Fuente |
|---|---|---|---|---|---|---|---|---|
| **Alto do Castro** (Laxos, Cuntis) | «el castro viejo» (ya en la guía) | 0,8 km SSE | 15 min | Un arroyo de unos 7 km² a mitad de camino; nada alto | 272 m (más alto que Castrolandín) | 60–70 en el apogeo (Parcero 2000: 92) | **Sí**, fase 2 (ss. IV–III a. C.) [CONSENSO] | Ficha propia. **Sigue persona a persona** |
| **Meira, «O Castelo»** (Cuntis) | «los de abajo» | 2,1 km SSO (210°) | 35–40 min | Ladera abajo hacia la villa y el valle del río; nada alto | 199 m (el más bajo) | 30–50 (rango 20–60) [RECONSTRUCCIÓN] | [RECONSTRUCCIÓN] probable | Ayán coord. 2002: 50–57 |
| **Xinzo** (Cuntis) | «los de la otra ladera» | 2,3 km S (178°) | 40–45 min | El arroyo del sur (unos 7 km²) y luego subida; Alto do Castro queda en medio | 305 m | 20–40 («pequeño»; rango 15–50) [RECONSTRUCCIÓN] | [RECONSTRUCCIÓN] probable | Ayán coord. 2002: 50–57 |
| **Montesandeu** (Cuntis) | «los del otro lado del río» | 3,3 km NO (306°) | 1 h | Un río de unos 26 km² a 1,5 km (por posición, el Gallo [SIN VERIFICAR]), a 162 m; luego subida a 300 m | 333 m | 20–40 («pequeño»; rango 15–50) [RECONSTRUCCIÓN] | [RECONSTRUCCIÓN] | Ayán coord. 2002: 50–57 |
| **Castroloureiro o A Aurela** (Cuntis) | «los del paso» | 4,5 km NNE (21°) | 1 h 15–1 h 30 | Lomas de unos 300 m y arroyos pequeños (menos de 5 km²); ningún río | 334 m | 50–90 («sen dúbida o máis grande»; rango 40–120) [RECONSTRUCCIÓN] | [RECONSTRUCCIÓN] | Ayán coord. 2002: 50–57 |
| **Castrovite** (castro de Santa Mariña, Orazo, A Estrada) | «los de más allá del monte» | **unos 21 km ENE** (rumbo 55–58°) | 6–7 h | La sierra de cerca de 500 m al NE de Cuntis (km 2–5), un valle a unos 190 m al este de A Estrada (km 10–11) y tierras altas de 300–450 m | unos 400 m (divulgativa); 465 m el punto más alto a menos de 1 km del lugar (GLO-90) | 40–80 [RECONSTRUCCIÓN]; ningún dato | **Hierro II [CONSENSO]**; justo el 300 a. C., [RECONSTRUCCIÓN] probable | Parcero 2000: 90, tabla I; Nión-Álvarez 2022: 493; IGN (NGBE) |

**Otros datos de partida para cada registro** (todos [RECONSTRUCCIÓN], equilibrio):

| Parámetro | Alto do Castro | Meira, Xinzo, Montesandeu | Castroloureiro | Castrovite | Base |
|---|---|---|---|---|---|
| Parentesco con Castrolandín al empezar | muy alto (de allí salen los fundadores) | bajo-medio: alguna boda en la generación anterior | bajo | casi nulo | `cooperacion-y-conflicto.md` §8; bodas a menos de 10 km = 20–23 % y a más de 10 km = 3,5–4,8 % en Terra de Montes, s. XVIII (Fernández Cortizo 2004: 91, en `parentesco-y-parejas.md`) |
| Bodas con los vuestros | las más | ocasionales | ocasionales | raras (1–3 % de las bodas) | Ídem |
| Lindes y monte compartido | sí (entornos de 15 min que se pisan) | Meira y Xinzo, sí en sus bordes; Montesandeu, solo río por medio | no | no | `territorio-del-castro.md`; isocronas de Fábrega como entorno de trabajo, no como límite |
| Puede llegarle un fuego escapado del vuestro | sí | Meira y Xinzo, sí; Montesandeu, solo si cruza el río (muy raro) | muy raro | **no** | Distancias de esta tabla |
| Robo de ganado entre ellos | raro (escala B) | posible (escala B) | posible (escala B) | escala C, raro por la distancia | `cooperacion-y-conflicto.md` §9.2–§9.3 |
| Puede mediar en un conflicto vuestro | sí | sí | sí, con más peso si es el más grande | no | César VI 23 («principes regionum»), analogía (`cooperacion-y-conflicto.md` §9.1) |

### 2.1 Sitios de Castrolandín que se comparten o lindan con otro castro (para `zonas.json`; petición de Roi, 17-12)

Los sitios de `data/zonas.json` son de equilibrio, sin MDT: no tienen posición real. Esta tabla los coloca con el relieve de §2 para que el fuego y los conflictos sepan con quién lindan. **Toda ella es [RECONSTRUCCIÓN]**: se rehará cuando los sitios tengan su sitio en el mapa.

- `compartido_con`: castros que usan el mismo sitio (pasto, leña, pesca); da conflictos de escala B y que su quema la decida la asamblea.
- `linda_castro`: castros cuyo monte o campo toca el borde del sitio; es por donde puede escaparse el fuego. Con `por_rio` el fuego tiene que cruzar agua (×0,1 en `monte.md` §3.6).

| Sitio (`zonas.json`) | Dónde lo pongo | `compartido_con` | `linda_castro` | Por qué |
|---|---|---|---|---|
| `agra_de_abajo` | Al pie del cerro, hacia el O | — | — | Campos propios, a 5 min |
| `ladera_del_sol` | Ladera S, hacia el arroyo del sur | — | `alto_do_castro` | El arroyo del SSE separa los dos castros a medio camino (§2) |
| `veiga_del_rio` | Vega del río, al O (875 m) | — | `meira`; `montesandeu` (por_rio) | Meira queda aguas abajo, hacia la villa; Montesandeu, al otro lado del río |
| `monte_del_castro` | Alrededor del recinto | — | `alto_do_castro` | A 750 m, los montes inmediatos de los dos se tocan (entornos de 15 min que se pisan, `territorio-del-castro.md`) |
| `brana_alta` | Alturas del SE, hacia la peña de Sebil (unos 500 m) | `alto_do_castro` | `xinzo` | Xinzo está al pie de esas alturas; Sebil, en ruinas, no cuenta |
| `collado` | Paso hacia el E/NE, en la sierra que cierra Cuntis (unos 500 m a 2 km) | `alto_do_castro` | — | Más allá solo está Arcos (3,8 km NE), que no es vecino simulado. Castroloureiro (NNE, 4,5 km) queda fuera de su alcance |
| `robledal_vaguada` | Vaguada junto al castro | — | — | Propio |
| `robledal_valle` | Bosque del valle, hacia el río | — | `meira`; `montesandeu` (por_rio) | Mismo valle que la vega |
| `aliseda_del_rio` | Ribera del río | — | `meira`; `montesandeu` (por_rio) | Ídem |
| `pozo_grande`, `vado` | En el río | `meira`, `montesandeu` | — (agua: no arde) | Pescan los de las dos orillas |
| `regato` | Arroyo junto al castro | `alto_do_castro` | — | El arroyo de entre los dos castros |
| `xabre_del_cerro`, `pena_suelta` | En el cerro y al pie del monte | — | — | Propios |

Coherente con `monte.md` §3.6: el fuego puede llegar a Alto do Castro, Meira y Xinzo; a Montesandeu, solo por el río; nunca a Castroloureiro ni a Castrovite.

### 2.2 Lo que le suele sobrar a cada vecino (`suele_sobrar`, para `vecinos.json`; petición de Roi, `diseno/economia.md` §19.6; 25-12-2026)

Para el trato con un vecino de la E4: lo que un vecino da como «sobra» si su hambre es < 30. **Solo cosas que ya existen en el núcleo** (cultivos de `cultivos.json` y especies de `ganado.json`); la sal, el metal y la piedra de molino van en la columna «Más adelante» y no se pasan a `data/` hasta que tengan uso. **Ninguno de estos castros está excavado salvo Castrovite (y Alto do Castro)**: lo que sobra se deduce del **sitio** (relieve y suelo), con el modelo de poblamiento del Lérez (Parcero 2000: 83–84 y 87–88, *leído*: en el Hierro II los castros bajan a laderas con buenos suelos de cultivo) y con lo que dice el inventario (Ayán coord. 2002: 50–57, *leído*). La geología no distingue a los cercanos: Cuntis es granito con bandas de esquisto (`castrolandin.md`, hoja MAGNA 152), así que no da a nadie piedra que los demás no tengan. **Todo es [RECONSTRUCCIÓN]**; donde no hay base, vacío (mejor un vecino que no ofrece nada que uno inventado). `certeza` en `vecinos.json`: `"reconstruccion"` en todos los que tienen algo.

| Vecino (`id`) | `suele_sobrar` | Por qué | Certeza | Más adelante (cuando tenga uso) |
|---|---|---|---|---|
| Alto do Castro (`alto_do_castro`) | — (no hace falta) | Simulado persona a persona: si un día trata, que use su propia despensa. Lo excavado es escanda y cebada desnuda (Cobas y Parcero 2006: 75–76, *leído*), lo mismo que Castrolandín | — | — |
| Meira (`meira`) | `cebada`, `espelta` | El castro más bajo (199 m), junto a las tierras del valle; molinos circulares en las fincas (inventario). Un castro de ladera baja con suelos de valle es el modelo agrícola del Hierro II (Parcero 2000). Los molinos giratorios dicen que molía grano, pero pueden ser tardíos ([DEBATIDO] su fecha, `economia-dieta-y-calendario.md`). Escanda y cebada, los cereales excavados en la comarca (Alto do Castro). **Corrige a §19.6**, que ponía «mijo y habas por la vega»: no hay nada que dé habas de sobra a nadie en particular | [RECONSTRUCCIÓN] | Piedra de molino: **no**, salvo que se demuestre una cantera; los molinos solo dicen que molían |
| Xinzo (`xinzo`) | `ovino` | Pequeño, a 305 m, con **antecastro** (inventario). Una de las lecturas del antecastro es un recinto para el ganado, pero es **[DEBATIDO]** (también se lee como ampliación o defensa) y **[SIN VERIFICAR]** en una fuente académica leída: `arquitectura-y-yacimientos.md` solo lo nombra. Débil: si Antía prefiere vacío, también vale | [RECONSTRUCCIÓN] débil, con la lectura del antecastro [SIN VERIFICAR] | — |
| Montesandeu (`montesandeu`) | — (vacío) | Pequeño, 333 m, con un río por medio. Nada en el sitio dice qué le sobraría de lo que hoy existe; el río daría pesca, que no está en el núcleo | — | Pescado del río, si un día hay pesca que se guarde |
| Castroloureiro (`castroloureiro`) | `vacuno` | El más grande y en un **paso entre dos valles** (inventario): el ganado mayor se mueve por los pasos entre pastos, y un castro grande tiene más cabezas que repartir. También con antecastro ([DEBATIDO] y [SIN VERIFICAR] su uso, como Xinzo). Débil | [RECONSTRUCCIÓN] débil | Sal y cuentas de vidrio **de segunda mano**: por el paso llegaría lo de la costa antes que a los demás (almacén §3.2) |
| Castrovite (`castrovite`) | `mijo`, `cebada` | Excavado: unos 40 kg de cereal carbonizado (mijo, trigo, cebada y avena) según fuentes **divulgativas**; el estudio de su agricultura (Carballo Arceo 1998) **no leído**. Tierras altas de 300–450 m: el mijo aguanta mejor que el trigo. Lejano: solo cuenta si un día se trata con él (6–7 h) | [RECONSTRUCCIÓN] con el dato [SIN VERIFICAR] | Hierro: entre los primeros castros con hierro del Noroeste (Nión-Álvarez 2022: 493, *leído*) |
| Los de la costa (`fuera_costa`) | — (vacío) | Lo que tienen de sobra es sal, marisco y pescado secos, que no existen en el núcleo. Nada de grano ni ganado con base | — | **Sal** (la única cosa segura: en el interior no se produce, solo llega de la costa; `oficios-y-artesania.md` §11), marisco seco, cuentas de vidrio de los barcos (González Ruibal 2004b: 39–41, en almacén §3.1) |
| Los del norte (`fuera_norte`) | — (vacío) | Valle ancho del Ulla, pero no hay ningún dato de sus castros en la biblia. Darles grano sería solo por el relieve de hoy | — | Revisar cuando la biblia tenga algo del Ulla |
| Los del sur (`fuera_sur`) | `espelta`, `cebada` | El valle del Lérez: 22 castros en unos 200 km² y el modelo de castros del Hierro II en laderas con buenos suelos (Parcero 2000: 76, 83–84 y 87–88, *leído*). Es el único «de fuera» con base publicada para el grano | [RECONSTRUCCIÓN] | — |
| Los del monte (`fuera_monte`) | `vacuno`, `ovino` | Tierras altas del este (A Estrada, Terra de Montes, 300–600 m), de pastos más que de cereal, por el relieve. Estrabón (III 3, 5) habla de montañeses de tierras pobres, pero es un **tópico romano** [DEBATIDO su valor]: la razón aquí es el relieve, no Estrabón | [RECONSTRUCCIÓN] | — |

- **Nada de esto es «siempre».** Solo pesa si su hambre es < 30 (§19.6); en un año malo de la comarca a nadie le sobra nada, tampoco a los de abajo.
- **El ganado del vecino que nos robó no pasa a «sobra»** (razones en `diseno/economia.md` §19.15): un castro que roba por hambre no tiene de sobra, y la res robada se reconoce: o se devuelve o se paga, no se cambia.
- **En el códice:** «Ninguno de estos castros está excavado. Lo que les sobraba es una deducción por su sitio: los de valle, grano; los de monte, ganado.»

## 3. Desarrollo

### 3.1 Por qué Castrovite no es vecino de la comarca

- **[CONSENSO]** Castrovite es un lugar de la parroquia de **Orazo** (A Estrada). El título del estudio de su agricultura lo dice: Carballo Arceo (1998), «Agricultura en Castrovite (Orazo, A Estrada) durante a Idade do Ferro», citado en Parcero 2000 *(no leído; título comprobado en la bibliografía de Parcero 2000)*.
- **[CONSENSO]** El Nomenclátor del IGN sitúa el lugar de Castrovite en 42,7456 N, 8,3441 O, y la parroquia de Orazo (San Pedro) en 42,7383 N, 8,3531 O. Castrolandín (lugar) está en 42,6384 N, 8,5550 O *(consultado en el WFS del IGN, 17-12-2026)*.
- **[RECONSTRUCCIÓN] (cálculo propio):** de un punto a otro hay **unos 21 km** con rumbo ENE. El castro estaría a menos de 1 km del lugar, así que la cifra vale con ±1 km.
- **Lo que esto cambia en la biblia.** `castrolandin.md` §1.5 decía «municipio limítrofe; distancia por medir» y otros documentos lo llamaban «vecino documentado». Lo de «documentado» se mantiene; lo de «vecino» de la comarca, no. Con 21 km de distancia, en la Galicia del s. XVIII solo un 1 % de las bodas se hacía entre parroquias tan separadas (Fernández Cortizo 2004: 91, a 20–30 km), y la Cuntis del Hierro estaba mucho menos poblada (`parentesco-y-parejas.md`).
- **Corregido hoy** en `castrolandin.md` §1.5 y en 0060 §4. **Hay que corregirlo también** (no son míos) en `docs/diseno/campanas.md` (fila de Castrovite: «Distancia y rumbo, [SIN VERIFICAR]») y en `docs/diseno/guerra.md` §4.2 (ejemplo de la incursión «a por las vacas de los de Castrovite»): con 6–7 horas de camino, una incursión allí es de dos días y de la escala C.

### 3.2 Castrovite: lo que se sabe

- **[CONSENSO]** Ocupado en el **Hierro I, el Hierro II y la época indígeno-romana** (Parcero 2000: 90, tabla I, a partir de Carballo 1998) *(leído)*.
- **[CONSENSO]** Tenía **hierro desde fases antiguas**; Nión-Álvarez (2022: 493), citando a Carballo Arceo (1987), lo pone entre los primeros castros con hierro del Noroeste atlántico *(leído)*.
- **[SIN VERIFICAR]** Según un estudio LiDAR de los castros de A Estrada, visto solo en el extracto del buscador, Castrovite es el único castro de ese municipio con **fechas radiométricas** (Picón 2008, no leído). Según la web municipal y la Wikipedia en castellano *(divulgativas)*: excavación en 1995, ocupación de los ss. VIII–I a. C. (la Wikipedia dice ss. V–I), unos 40 kg de cereal carbonizado (mijo, trigo, cebada y avena) en tres incendios accidentales de siglos distintos, cerámica de importación y una cuenta de pasta vítrea, y una ermita de Santa Mariña encima.
- **Ojo:** la Wikipedia en castellano explica el nombre «Castrovite» como «castro de Beltaine». Es una etimología fantasiosa, sin ninguna fuente, y no debe llegar al juego ni al códice.
- **No se sabe:** superficie, planta, número de casas ni población.
- **[RECONSTRUCCIÓN] probable:** activo hacia el 300 a. C., porque el Hierro II cubre esos siglos; no hay fecha de detalle leída.

### 3.3 Meira, «O Castelo» (Cuntis): «los de abajo»

- **[CONSENSO]** Castro catalogado, a 199 m, **el más bajo** de Cuntis; en los muros de las fincas del interior hay **restos de molinos circulares** (Ayán coord. 2002: 50–57) *(leído)*.
- **[SIN VERIFICAR]** Sin excavar ni fechar.
- **[RECONSTRUCCIÓN]** Los molinos circulares (giratorios) indican, como mínimo, una ocupación tardía: en la biblia, el molino giratorio es raro y local desde la segunda mitad del s. IV a. C. y general en la fase final **[DEBATIDO]** (`../04-hierro-castreno/economia-dieta-y-calendario.md`). No prueban nada para el 300 a. C. Un castro bajo, junto a tierras de valle, encaja con el modelo del Hierro II del valle del Lérez (Parcero 2000: 83–84 y 87–88) *(leído)*; por eso lo doy como probable.
- **Qué los separa:** nada alto; desde Castrolandín se baja hacia la villa y el valle. En el Nomenclátor del IGN hay un punto llamado **«Os Pasos de Meira»**, de tipo hidrónimo; *pasos* suele nombrar pasaderas de piedra en un río, pero es un nombre de hoy y no dice nada del Hierro **[SIN VERIFICAR]** que corresponda a un paso antiguo.
- **Nombre en boca de la gente:** «los de abajo». Encaja con el relieve: Meira está a 199 m y Castrolandín a unos 245 m. **Nunca** «los de abajo» para Alto do Castro, que está más alto (272 m).

### 3.4 Xinzo (Cuntis): «los de la otra ladera»

- **[CONSENSO]** Castro catalogado, pequeño, a 305 m, con **antecastro** al sur, cerámica de superficie y algún molino circular (Ayán coord. 2002: 50–57) *(leído)*.
- **[SIN VERIFICAR]** Sin excavar ni fechar.
- **[RECONSTRUCCIÓN]** Casi en la misma dirección que Alto do Castro (S frente a SSE), a 1,5 km más: para la gente de Castrolandín, es el castro que queda detrás del castro viejo. Con Alto do Castro tan cerca, es el más probable para tener parientes de los dos.

### 3.5 Montesandeu (Cuntis): «los del otro lado del río»

- **[CONSENSO]** Castro catalogado, pequeño, a 333 m, con **foso y muralla al norte** (Ayán coord. 2002: 50–57) *(leído)*.
- **[SIN VERIFICAR]** Sin excavar ni fechar.
- **[RECONSTRUCCIÓN] (cálculo propio):** entre los dos pasa, a 1,5 km de Castrolandín y a 162 m, un cauce de unos 26 km². Por su posición sería el río Gallo, que atraviesa la villa (`castrolandin.md` §1.1), **[SIN VERIFICAR]** con la red hidrográfica del IGN. Es el único de los cuatro cercanos con un río de verdad por medio: el candidato natural para «los del otro lado del río» de 0060.

### 3.6 Castroloureiro o A Aurela (Cuntis): «los del paso»; y Sebil, «la peña»

- **Castroloureiro [CONSENSO]:** «sen dúbida o máis grande» de Cuntis, con **antecastro** y un recinto amurallado de 4–7 m, en un **paso entre dos valles** por el que luego iría una vía romana (Ayán coord. 2002: 50–57) *(leído; la cifra de 4–7 m, tal como la da el inventario, sin decir si es alto o ancho)*.
  - **[SIN VERIFICAR]** Sin excavar ni fechar. Ser el más grande hoy no prueba que lo fuera en el 300 a. C.: pudo crecer en la fase final, como tantos castros grandes **[RECONSTRUCCIÓN]**.
  - **[RECONSTRUCCIÓN]** Para el juego: el vecino más numeroso y con más fama, por donde pasan los de fuera. Buen mediador y buen rival.
- **Sebil [CONSENSO]:** el castro **más alto** de Cuntis, a 545 m, con una **defensa natural de bloques de granito** al sur (Ayán coord. 2002: 50–57) *(leído)*; 2,2 km al SSE (147°), subiendo desde el arroyo del sur hasta casi 500 m en el MDT25.
  - **[RECONSTRUCCIÓN]** En el valle del Lérez, los castros del **Hierro I** ocupan lugares altos y dominantes, y los del **Hierro II** bajan a laderas con buenos suelos (Parcero 2000: 83–84) *(leído)*. Sebil encaja mejor con el primer modelo, así que lo propongo como **castro viejo en ruinas** hacia el 300 a. C. (como Penalba o Coto dos Mouros, `castrolandin.md` §1.5), visible desde lejos: «la peña». Si Roi necesita un sexto vecino vivo, puede serlo, con certeza más débil que los demás.

### 3.7 «Los de fuera»

Gente sin parentesco o casi, a más de una mañana de camino, con la que no hay bodas o casi nunca (escala C de `cooperacion-y-conflicto.md` §9.2). Todo **[RECONSTRUCCIÓN]**, con estas anclas:

| Quiénes | Dónde y a qué distancia | Qué traen o buscan | Nombre de pueblo | Base |
|---|---|---|---|---|
| **Los de la costa** | Ría de Arousa y bajo Umia, al O y SO; Caldas de Reis a 8,2 km OSO (cálculo propio, `castrolandin.md` §1.5); la costa, a unos 15–20 km | Sal, marisco seco, rumores de barcos del sur | En época romana, *Aquae Celenae* (Caldas) y los *Cileni* (Plinio IV 111–112; Ptolomeo II 6) | `castrolandin.md` §1.5; `../pueblos-y-onomastica.md` §2.6; la sal solo llega por intercambio desde la costa (`../04-hierro-castreno/oficios-y-artesania.md` §11) |
| **Los del norte** | Valle del Ulla, hacia Iria (Padrón), a unos 14 km al NO | Intercambio, bodas muy raras | En época romana, los *Capori* de Iria Flavia (`../pueblos-y-onomastica.md`) | `castrolandin.md` §1.5 |
| **Los del sur** | Valle del Lérez (Campo Lameiro, Pontevedra), a 10–15 km | Intercambio; rivalidad | Ninguno seguro | Parcero 2000: 76 y 84 (22 castros en unos 200 km² del Lérez) *(leído)* |
| **Los del monte** | Tierras altas del este (A Estrada, Terra de Montes), a 15–30 km; Castrovite es de ese lado | Ganado; son los candidatos a las incursiones de lejos | Ninguno seguro | Estrabón III 3, 5: los montañeses, con tierras pobres, empezaron el bandidaje porque codiciaban lo ajeno, **tópico romano** escrito tras la conquista [DEBATIDO su valor]; Diodoro V 34, 6, los más pobres saquean (lusitanos) (`cooperacion-y-conflicto.md` §6) |

- **[DEBATIDO]** Los nombres de pueblos (*Cileni*, *Capori*, grovios…) son de autores romanos, 350–400 años posteriores al 300 a. C., y no se sabe si esos grupos existían entonces ni qué eran (`castrolandin.md` §1.5; `cooperacion-y-conflicto.md` §9.2). En el mapa y en el códice pueden aparecer, explicados; **en boca de la gente, nunca**.
- **[CONSENSO] en lo hallado; [DEBATIDO] que sea del 300 a. C.** **Castro de Follente** (Caldas de Reis, municipio vecino de Cuntis): junto a él, suelo de cultivo enterrado a más de 1 m en un **bancal** de unos 50 m, con un **foso** de unos 5 m de ancho y más de 2 de hondo, y cerámica del Hierro II; **sin fecha absoluta** (Parcero-Oubiña, Nión-Álvarez y González-Álvarez 2025, *Spal* 34(1): 106–133, pp. 116–117, que citan a López Sáez et al. 2009, *Trabajos de Prehistoria* 66(2): 171–183; leído desde el PC el 26-12-2026, `../../informes/pc-fuentes-2026-12-26-a.md`, punto 19). Es el mejor apoyo cercano para campos en bancal junto al castro. Distancia y orientación desde Castrolandín, sin medir [SIN VERIFICAR].
- **[RECONSTRUCCIÓN]** Distancias: «de fuera» empieza donde ya no se va y se vuelve en el día con tiempo para trabajar, unos 8–10 km. Coincide con el límite de las bodas frecuentes de Terra de Montes (menos de 10 km).

## 4. Implicaciones para el juego

1. **Vecinos simplificados:** Meira, Xinzo, Montesandeu y Castroloureiro como vecinos cercanos; Castrovite como vecino lejano (bodas muy raras, sin lindes, sin fuego, incursión de dos días); Sebil como ruina visible (u opcional). Alto do Castro, persona a persona.
2. **En el mapa y en el códice,** los nombres de hoy, cada uno con «no excavado ni fechado; que estuviera habitado hacia el 300 a. C. es una reconstrucción», salvo Alto do Castro y Castrovite.
3. **En boca de la gente:** «los de abajo», «los de la otra ladera», «los del otro lado del río», «los del paso», «los de más allá del monte»; y para los de fuera, «los de la costa», «los del norte», «los del sur», «los del monte». Añadido a la guía de habla §4.5.
4. **El fuego escapado** solo puede llegar a Alto do Castro, Meira y Xinzo; a Montesandeu solo cruzando el río (muy raro), y nunca a Castrovite.
5. **Distancias para los viajes:** las de la tabla de §2; para Castrovite, un día de ida.

## 5. Lagunas

- **Coordenada del castro de Castrovite** (ficha del PXOM de A Estrada, `www.aestrada.gal`, bloqueado) y el estudio LiDAR de los castros de A Estrada (actas del CHAM, `livros.fcsh.unl.pt`, bloqueado): superficie y planta.
- **Carballo Arceo (1998)** y **Picón Platas (2008)**: fases y fechas de Castrovite.
- **Inventario de yacimientos de la Xunta** para Cuntis: si alguno de los cuatro tiene materiales con fecha.
- **Cotejar el río** entre Castrolandín y Montesandeu con la red hidrográfica del IGN (¿el Gallo?).

## 6. Fuentes

- Ayán Vila, X. M. (coord.) (2002). *Pasado e futuro de Castrolandín (Cuntis)*. TAPA 29. Santiago: CSIC. Inventario de castros de Cuntis, pp. 50–57 *(leído el 11-12-2026)*. https://digital.csic.es/handle/10261/6164 [`ayan_coord_2002`]
- Parcero Oubiña, C. (2000). «Tres para dos. Las formas de poblamiento en la Edad del Hierro del Noroeste Ibérico». *Trabajos de Prehistoria* 57(1): 75–95 (pp. 76, 83–84, 87–88, 90–92) *(leído)*. [`parcero_oubina_2000`]
- Nión-Álvarez, S. (2022). «The Metalworker as Social Agent…». *Cambridge Archaeological Journal* 32(3): 489–506 (p. 493) *(leído)*. [`nion_alvarez_2022`]
- Carballo Arceo, L. X. (1998). «Agricultura en Castrovite (Orazo, A Estrada) durante a Idade do Ferro». *A Estrada* 1: 9–25 *(no leído; citado en Parcero 2000)*. [`carballo_arceo_1998`]
- Instituto Geográfico Nacional. *Nomenclátor Geográfico Básico de España* (NGBE), servicio WFS `https://www.ign.es/wfs-inspire/ngbe` *(consultado el 17-12-2026; CC BY 4.0)*. [`ign_ngbe`]
- Instituto Geográfico Nacional. MDT25 (ya en `docs/licencias.md`) y Copernicus DEM GLO-90 (`docs/licencias.md`, teselas del Noroeste). [`copernicus_dem_glo90`]
- Fernández Cortizo (2004), Estrabón III 3, 5, Diodoro V 34, 6, César VI 23, Plinio IV 111–112 y Ptolomeo II 6: como se citan en los documentos de la biblia enlazados.
- *Divulgativas, solo como pista:* Wikipedia en castellano, «Castrovite» (consultada el 17-12-2026); web de turismo del Concello da Estrada (bloqueada; citada en `castrolandin.md`).
