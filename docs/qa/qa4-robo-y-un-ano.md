# QA 4 · El robo (cuarta ronda) y un año de El común (Uxía, 25-12-2026)

Jugado sobre `main` en `825de0e`, con la QA 3 del robo arreglada y la orden 804 («ir a por el ganado»). Compilado en `build/uxia` (debug, solo `galsim_texto`).

**Qué he jugado:**
- **Los 10 puntos de la QA 3** (`docs/qa/qa3-robo-situacion.md`), con sus mismas órdenes.
- **La 804:** semilla 5 con `robo-forzado Mearus`, `res-vista 1` e `ir-a-por 1` (con `dia`, `semana`, `seguir` y `seguir hasta aviso`).
- **El común, semilla 23, como quien llega nuevo:** `meta 1`, `zona sugerir`, y luego solo `seguir` y `seguir hasta aviso`, sin propuestas, durante unos 9 años (el primero y el segundo leídos línea a línea). En el día 128 (26-VII, antes de la siega), `despensa` y sus vistas, `grafica comida` (castro y casa), `grafica castro`, `zonas`, `gente`, `ganado`, `trueque`, `deudas` y `obras`.
- **Una vida, semilla 9:** Veroblius, con un segundo robo forzado a su casa y `preguntar 2 1` yendo yo; y Caturo, de otra casa, para la charla 10g.

No he mirado el equilibrio de los choques (Antía está con §21.24).

Gravedad: **crítico**, rompe la promesa del sistema o bloquea; **medio**, se nota y confunde; **bajo**, pulido.

## Los 10 puntos de la QA 3

| # | Qué era | Estado | Nota |
|---|---|---|---|
| 1 | Dos robos la misma noche: la orden va al otro | **arreglado** | «ESTA NOCHE, DOS ROBOS», un bloque numerado por robo; `perseguir ya` sin número contesta «di cuál con su número». El parte dice «tras los que robaron a la casa de Veroblius». Ver el fallo nuevo 1 (la partida por defecto). |
| 2 | Reclamación antes que persecución en la noche de Una vida | **arreglado** | Semilla 9, Caturo: primero «Veroblius salió tras ellos…», luego «La casa de Veroblius reclama…». |
| 3 | «Devolvieron» cuando la sueltan y huyen | **arreglado** | «acabó: soltaron la vaca al verse seguidos, y volvió a casa; no se supo quién fue». |
| 4 | La marca de «se negaron» parece de uno | **arreglado** | La marca va detrás de cada uno. |
| 5 | 10g: «se ha arreglado» con otro robo abierto, y dos veces | **arreglado** | Una sola línea: «Lo de las dos vacas de los de Veroblius se ha arreglado», y la respuesta ya es «¿Y en qué ha quedado?». |
| 6 | La pista fuerte y la débil, la misma frase | **arreglado** | «21 de abril: Otra persona vio pasar ganado…», con fecha. |
| 7 | «Sabidos y acabados» con casos sin saber | **arreglado** | «ROBOS ACABADOS · del último año»; «acabó: se dio por perdido» desde el día en que se deja; «los del norte no devolvieron la vaca; con ellos ya no hay trato». |
| 8 | `robo-forzado` sin cercado nunca se oye | **arreglado** | La ayuda lo dice: «sin cercado, nadie lo oye (ni con vigía…)». |
| 9 | Tercera persona y tiempos | **arreglado** | «26 de marzo: fuiste a preguntar…»; parte y parada dicen las dos «Esta noche». Queda un resto (fallo nuevo 9). |
| 10 | Los alcanzados con los que se habla | **arreglado** | «Alcanzaron a los de Alto do Castro; Medamus habló con ellos…», y en `robos`, «los de Alto do Castro devolvieron la vaca». |

Recuento: 10 arreglados. Buen trabajo.

## La 804, «ir a por el ganado»

Funciona y se entiende. Con el robo sabido, `ir-a-por 1` avisa del precio sin rodeos («lo tomarán como un ataque: a menudo hay golpes… Ellos son más, y defienden su casa») y ofrece la otra vía («esperar: la reclamación sigue sola»). `robos` dice hasta cuándo se puede ir («Hasta el 20 de abril…») y los dos caminos con su precio. El parte del día es bueno: «"Vamos a por lo nuestro." Medamus fue con otros seis… Los recibieron a golpes y tuvieron que volverse sin nada. Eso no lo van a olvidar.», con heridos de los dos lados y la reclamación de ellos. Fallos, en los puntos 2–4 de abajo.

## Fallos nuevos

### 1 · Con dos robos y sin órdenes, la misma pareja sale tras los dos, y no la que dijo la parada (medio)
- **Reproducir:** `--seed 41 --pruebas`: `robo-forzado 10`, `dia`, `dia`.
- **Qué sale:** la parada dice, para el robo 1, «Nicer sale tras ellos al alba con Veroblius» y, para el 2, «Nicer sale tras ellos al alba con Caturo». El parte: «Nicer salió con Veroblius tras los que robaron a la casa de Veroblius…» y, debajo, «Nicer salió con Veroblius tras los que robaron a la casa de Caturo…». Las mismas dos personas, el mismo día, en dos persecuciones hacia sitios distintos; Caturo, el robado, se queda en casa.
- **Esperaba:** una persona en una sola partida. Si Nicer encabeza la primera, la segunda la encabeza otro (o la casa robada), y la parada lo dice así desde el principio.
- **Para:** Antía.

### 2 · La 804 no corta el tiempo, y su resultado no queda en `robos` (medio)
- **Reproducir:** `--seed 5 --pruebas`: `robo-forzado Mearus`, `dia`, `perseguir dejar`, `dia`, `res-vista 1`, `ir-a-por 1`, `seguir hasta aviso`.
- **Qué sale:** si se avanza con `dia`, el parte cuenta la ida (golpes, un corte, un golpe, uno de ellos malherido y su reclamación). Con `seguir hasta aviso`, nada para: es un choque con heridos de los dos lados y una reclamación contra nosotros, y el tiempo corre. Después, `robos` solo dice «El 23 de marzo fueron a buscarla a su castro: no lo olvidan.»: ni que volvieron sin nada ni que ahora los reclaman a ellos.
- **Esperaba:** que el día de la ida corte como el robo («Fueron a por la vaca: …»), y que `robos` diga el resultado y la reclamación abierta contra la casa: «El 23 de marzo fueron a buscarla: los recibieron a golpes y volvieron sin nada. Los de Alto do Castro reclaman por los golpes.»
- **Para:** Antía (el corte, si Roi lo ve bien) e Iria (la frase).

### 3 · `ir-a-por` la noche del robo, con la res vista: «ya no queda nada que reclamar» (bajo, herramienta de QA)
- **Reproducir:** `--seed 5 --pruebas`: `robo-forzado Mearus`, `dia`, `perseguir dejar`, `res-vista 1`, `ir-a-por 1` (todo en la parada, sin pasar el día).
- **Qué sale:** «De ese robo ya no queda nada que reclamar.» y la orden no se da (en `mis-ordenes` no está). Pasando un `dia` antes, va bien.
- **Esperaba:** «Hasta mañana no se sabe a quién reclamar» o que se acepte. Solo pasa con `res-vista` en la parada, así que es menor.
- **Para:** Antía.

### 4 · La pista del día y la reclamación ya cerrada, en el mismo parte (medio)
- **Reproducir:** `--seed 23`: `meta 1`, `zona sugerir`, `seguir` y `seguir hasta aviso` hasta el 5-X-299 (unas 10 veces).
- **Qué sale:** en Novedades, «5 de octubre: Los de Alto do Castro devolvieron a la casa de Cilenus la vaca; lo hablaron los parientes.». Justo debajo, la parada «LO QUE SE SABE DEL ROBO» dice «La casa de Cilenus lo reclamará a los de Alto do Castro, ahora con la vaca vista.». El mismo día, «lo reclamará» y «ya la devolvieron». Además, ese caso corta el tiempo cuando ya no queda nada que decidir.
- Algo parecido el 7-VIII-299 con la casa de Reburrus: el 30-VII «Lo damos por perdido» y «se queda así: no han vuelto»; el 7-VIII la parada dice que «vuelve a reclamárselo», cuando nunca lo había reclamado.
- **Esperaba:** si se devuelve el mismo día, que la parada lo cuente como final («La han visto entre el ganado de los de Alto do Castro, y la devolvieron») y que no corte. Y «se lo reclama» en lugar de «vuelve a reclamárselo» si no hubo reclamación antes.
- **Para:** Antía.

### 5 · El parte corta por «comida para dos semanas» a pocos días de la siega, y se contradice con la despensa (medio)
- **Reproducir:** `--seed 23`: `meta 1`, `zona sugerir`, `seguir`, `seguir hasta aviso` (26-VII-300), y otra vez `seguir hasta aviso` (28-VII). Con `despensa Viriatus` el 26-VII.
- **Qué sale:**
  - Corta el 26-VII («a la casa de Viriatus le queda comida para dos semanas») y otra vez dos días después por Clutosus. La siega del cereal es el 31-VII.
  - Novedades: «A la casa de Viriatus no le llega la comida hasta la siega.» Pero `despensa Viriatus`: «JUSTO POR AHORA · baja 2 kg al día · justo para la siega», «hasta la siega, en 5 días». Si le quedan dos semanas y la siega es en cinco días, sí le llega.
  - En la cabecera del mismo día, la comida se dice de tres maneras: «muy justa para la siega: Viriatus», «1 casa va justa por ahora» y, en la concordia, «a los de Viriatus no les llega hasta la siega».
- **Esperaba:** que no corte si la siega llega antes que el hambre, y una sola palabra para el estado de una casa en todo el parte (la de la despensa). Si «la siega» de una línea es la del mijo, que lo diga.
- **Para:** Antía (DS1–DS3 no lo cubren: las frases del parte y de la concordia van por otro lado). La palabra, Roi.

### 6 · «Lo justo» de una casa da dos cifras distintas el mismo día (medio)
- **Reproducir:** `--seed 23`, el 26-VII-300 como arriba: `despensa Viriatus` y `grafica comida Viriatus`.
- **Qué sale:** la ficha dice «lo justo: cerca de 1 kg (la bellota ya cuenta)… el margen: unos 12 kg». La gráfica, «lo justo hoy: unos 44 kg · el margen: unos 55 kg». La misma casa y el mismo día.
- Además, en `grafica comida` (castro y casa), el mes que viene cuadruplica la comida (de 950 a 3400–3900 kg) y la etiqueta baja de «sobra» a «en un mes: justo por ahora». Sé que tras la siega lo justo pasa a ser un año, pero quien lo mira ve que hay cuatro veces más y que «va peor».
- Y la ficha pone «Últimas 8 semanas: 160 · 150 · … · 43 kg» debajo de la bellota: no se sabe si es la bellota o la comida con bellota (coincide con la gráfica: es lo segundo).
- **Esperaba:** una sola cifra de lo justo (o que cada vista diga de qué es: «hasta la siega» o «para hoy»). Y en la previsión, una nota cuando cambia la raya: «tras la siega, lo justo es para todo el año».
- **Para:** Antía.

### 7 · La meta «techo para todas las casas» se da por cumplida con tres cabañas a medias (medio)
- **Reproducir:** `--seed 23`: `meta 1`, `zona sugerir`, `seguir`.
- **Qué sale:** el 20-VI, «Meta del año: techo para todas las casas · 8 de 8 casas bajo techo», y en la tabla de las casas, Colupata, Clutosus y Apana «en su cabaña a medias · le falta mantear el barro». El 1-XI, «meta cumplida»; el 20-XII, Colupata sigue «en su cabaña a medias».
- **Esperaba:** si la meta cuenta la cubierta, que lo diga («8 de 8 casas con cubierta») o que la tabla diga «bajo techo, sin acabar». Ahora la cabecera y la tabla se contradicen.
- **Para:** Antía. Si «techo» debe ser la cabaña entera, Roi.

### 8 · Las zonas que la ayuda sugiere: rechazos que se ven 3 meses tarde y consejos circulares (medio)
- **Reproducir:** `--seed 23`: `zona sugerir`, `zonas`, `seguir`, y `zonas` el 26-VII.
- **Qué sale:**
  - Justo después de `zona sugerir`, `zonas` dice «Sin zona… nada»: las zonas se marcan mañana, pero no se ve nada de lo que viene.
  - El día 1, 4 de los 8 campos se rechazan («Ese campo queda lejos», «No lo veo»). No corta: lo leo el 20-VI, con la siembra pasada.
  - Los consejos dan vueltas: Vecius rechaza el campo 10 de la vega («queda lejos») y se aconseja ofrecérselo a Viriatus. Viriatus rechaza el 11, y se aconseja ofrecérselo a Vecius, que acaba de decir que la vega le queda lejos. El 26-VII, los campos 10–13 siguen sin nadie.
  - La zona 6 es «de la casa de Talavia», cuando en todas las demás pantallas esa casa es «la casa de Cilenus».
  - «(el campo de cada casa, en «monte»)» no se entiende.
  - Las cuatro casas sin campo comen igual («donde caiga» trabaja 865 h de campo), así que no se sabe qué ha costado el rechazo.
- **Esperaba:** que `zonas` enseñe lo que se marca mañana, que el rechazo de un campo en siembra corte (o salga en la siguiente parada), que no se aconseje a una casa que ya dijo que no a ese sitio, y que la casa se llame igual en todas partes.
- **Para:** Antía. Si el rechazo debe cortar, Roi.

### 9 · Una vida: lo de hoy en la noche, y la parada después del plan (bajo)
- **Reproducir:** `--seed 9 --modo vida --pruebas`: `llevar Veroblius`, `seguir` ×6, `robo-forzado Veroblius`, `seguir` ×7, `preguntar 2 1`, `seguir` ×5, `robos`.
- **Qué sale:**
  - La noche en que vuelves de preguntar, `robos` aún no apunta lo que oíste («Allí nadie sabe nada»); sale a la mañana siguiente.
  - «Hoy has hecho: preguntar donde viven los de Alto do Castro · preguntar donde viven los de Alto do Castro · cuidar.»: la misma tarea dos veces.
  - Al alba del robo que nadie oyó, primero «Haces: perseguir. Se espera de ti: perseguir.» y después la parada para decidir si persigues.
  - En la parada de tu propio robo, «ya: casi seguro que **llegan** tarde; si los alcanzan, **irían**…». Encabezas tú: «llegáis», «iríais».
- **Esperaba:** lo de hoy en `robos` ya por la noche, «preguntar donde viven los de Alto do Castro (todo el día)», la parada antes del plan del día y la primera persona del plural.
- **Para:** Antía. Los tiempos verbales, Iria.

### 10 · El orden de las Novedades dentro de un bloque (bajo)
- **Reproducir:** `--seed 23` como arriba; 23-V-299 y 1-V-299.
- **Qué sale:**
  - «Colupata salió de la pelea con un golpe» va antes de «Lo de la casa de Colupata y la casa de Apana acabó a golpes».
  - La noche del robo del 1-V-299, «Arquius pidió ir con los que salían, y Nicer dijo que no» va antes del robo, cuando la partida aún no ha salido (sale mañana) y el jugador todavía no ha decidido.
  - En la semilla 42, el 21-IV, las fechas del mismo bloque van 15, 17, 16 / 15, 16, 21.
- **Esperaba:** que la historia de la pelea y la del robo vayan en su orden (como ya hace `NewsLine::step` con el robo), que «pidió ir» se diga al salir la partida y, dentro de un bloque, las fechas en orden.
- **Para:** Antía.

### 11 · El trueque: todo «baja» a la vez (bajo)
- **Reproducir:** `--seed 23`, el 26-VII-300, `trueque`.
- **Qué sale:** «10 kg de escanda → unos 6 kg de cebada · baja» y «10 kg de cebada → unos 7 kg de escanda · baja». Si la escanda vale menos cebada, la cebada vale más escanda: las dos no pueden bajar.
- **Esperaba:** la flecha según de qué lado se mira, o solo una fila por par.
- **Para:** Antía.

### 12 · Restos menores (bajo)
- Cifras que no casan por poco: el 26-VII, `despensa` da «unos 910 kg», `despensa tabla` «700 kg y 205 kg de bellota» y `grafica comida` «950 ← hoy».
- La bellota de Viriatus sale «unos 43 kg» y la de las demás casas, redondeada («unos 30 kg»).
- «duerme en un abrigo» sale casa por casa en días seguidos (25-III: dos líneas sueltas, una por casa); solo se juntan a partir de tres.
- La meta 3 de 299, «más ganado · +44 % de cabezas por boca… (la meta: +8 %)»: parece cumplida antes de elegirla.

## Lo que ya funciona

- **El robo ya es un sistema redondo.** Los 10 puntos de la QA 3, arreglados. Dos robos en una noche se leen bien, la pista nueva lleva fecha y «Otra persona», `robos` separa sin averiguar, sabidos y acabados, y los tres (ahora cinco) caminos llevan su precio al lado.
- **La 804 tiene el tono justo:** avisa del riesgo, ofrece esperar, y el parte («Vamos a por lo nuestro… Eso no lo van a olvidar») suena a castro.
- **La despensa resumida** (`despensa`) es lo más cercano a un panel de Manor Lords que tenemos: cinco filas, una palabra de estado y lo que baja al día. `despensa tabla` cabe en una pantalla y se entiende.
- **Las obras dicen por qué se paran** («falta gente: están con la siega y la molienda»).
- **La asamblea** enseña con «·» lo que harían sin ti, y la del otoño explica el ganado en una frase («Sin norma, guardará las terneras…»).
- **Los catarros, los agotados y los techos** se juntan en una línea con fechas («del 25 de marzo al 28 de mayo: 20 catarros nuevos…»), y `novedades` los abre.

## Impresiones como jugadora

1. **El robo, bien; ahora lo que chirría es la comida.** Llego nueva, miro la cabecera y leo «muy justa para la siega», «1 casa va justa por ahora» y «no les llega hasta la siega», todo sobre la misma casa. Abro la despensa y me dice «justo para la siega». Abro la gráfica y «lo justo» es otra cifra. Para que «se vea profesional», cada cosa necesita una sola voz en todas las pantallas. La despensa v2 ya la tiene; el parte y la concordia, todavía no.
2. **El ritmo del año es: mucho silencio y alguna parada sin motivo.** El primer `seguir` se come 92 días: la muerte de una niña de 4 años al octavo día, cuatro campos rechazados en plena siembra y tres obras. A partir del tercer año, solo paran las asambleas (93 días seguidos sin nada). En cambio, sí paran dos avisos de comida a cinco días de la siega y una pista de un robo ya devuelto. En Manor Lords lo que te para es lo que pide una decisión; aquí sobra lo segundo y falta lo primero (el campo rechazado, la simiente que no llega, la ida a por el ganado).
3. **Los avisos dicen el problema, pero no qué hacer.** «A la casa de Viriatus no le llega la simiente de escanda, cebada y habas» es justo el momento de `prestar`, y el parte no lo nombra. Una coletilla con la orden («prestar <casa> Viriatus») bastaría, como ya hace la zona rechazada con «zona ofrecer 10 57».
4. **Como jugadora pasiva no hay nada que hacer:** el prestigio se queda en 66 durante años («lo que llega solo ya está en su techo») y las asambleas se repiten iguales. Está bien que el juego no me castigue, pero tampoco me tienta. Las metas ayudan; se ofrecen en una línea fácil de pasar por alto.

## A quién le toca

- **Antía:** 1, 2 (el resultado en `robos` y el corte), 3, 4, 5 (no cortar si la siega llega antes; una palabra), 6, 7, 8, 9, 10, 11 y 12.
- **Roi:** si la 804 corta el tiempo (2), qué palabra manda en la comida del parte (5), si «techo» es la cabaña entera (7), si el rechazo de un campo en siembra corta (8), y la idea de la coletilla con la orden en los avisos (impresión 3).
- **Iria:** nada que vetar. Pasan por ella las frases de 2, 4 y 9.

Recuento de los fallos nuevos: 0 críticos, 7 medios y 5 bajos.
