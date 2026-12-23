# QA 1 · El robo según la situación (Uxía, 23-12-2026)

Jugado sobre `main` en `663804f` (ADR 0063 §21–§21.3; diseño `conflictos.md` §17). No incluye aún los cambios de Antía de §21.3.8 ni las frases de Iria de §21.4: lo que ya está pedido ahí no lo repito como fallo.

**Qué he jugado:**
- Los tres guiones: `se_ve/robo_investigacion.txt`, `robo.txt` y `robo_vida.txt` (semilla 9, Una vida).
- Semillas 1–8 con `seguir hasta aviso` y `robos` en cada parada, de 3 a 9 años según la semilla: 30 robos contra el castro, 8 de ellos oídos. Ninguno ha llegado al cercado.
- Casos jugados a mano:
  - Semilla 42: preguntar en dos castros, acusar en falso dos veces (una a un vecino que ni siquiera era sospechoso), ver el ganado, guardar y cargar en mitad del caso.
  - Semilla 4: un robo sin saberse quién fue, acusar al culpable sin prueba, guardar tras la acusación y `dejarlo` de un caso ya cerrado.
  - Semilla 9 en Una vida: el robo de tu casa y la investigación.
- Guardar y cargar en mitad de un caso (semilla 42, día 33): sigue igual que de corrido, con las mismas pistas y la misma huella. Sin fallo.

Gravedad: **crítico**, rompe la promesa del sistema; **medio**, se nota y confunde; **bajo**, pulido.

## Puntos

### 1 · Las pistas fuertes no paran el tiempo (crítico)
- **Reproducir:** `--seed 4`, `seguir hasta aviso` repetido sin dar órdenes, con `perseguir dejar` en la parada del 3-X-298. El 28-VIII-297 sale «Esa vaca es nuestra. La han visto entre el ganado de los del otro lado del río» y la reclamación se reabre. El 16-XI-297 sale «ya no dudan de quién se llevó la vaca: fueron los de más allá del monte». Las dos líneas llegan dentro de un tramo de 93 y 43 días, enterradas en el parte de la asamblea.
- **Esperaba:** que la res vista y la pista que deja un solo sospechoso cortaran el tiempo, como dice `conflictos.md` §17 («Corta el tiempo solo una pista fuerte…»). En el código, `theft_code::clue_cuts_of` solo lo usan los criterios; el texto no corta con él.
- **Por qué importa:** es justo el momento de decidir de la investigación, y el jugador se lo pierde. Cuando lo lee, ya está resuelto sin él (punto 5).

### 2 · El verdadero ladrón suele estar fuera de la lista de vecinos (crítico)
- **Reproducir:**
  - `--seed 42` con `se_ve/robo_investigacion.txt`: las sospechas acaban en «los del norte», que no salen en la lista de `robos`. `acusar 1 norte` y `acusar 1 7` devuelven la lista de vecinos, sin ningún mensaje.
  - `--seed 1`: el robo del 3-IX-300 tiene huellas «hacia los del sur», que tampoco están en la lista.
  - `--seed 4`: el robo del 2-XI-297 apunta a «los del otro lado del río o los del norte».
- **Esperaba:** poder acusar, preguntar o pedir ver el ganado a todo sospechoso que nombre el juego. Si los de lejos no se pueden acusar a propósito, que `robos` lo diga («los del norte viven a días de aquí: no hay a quién reclamar»).
- **Por qué importa:** ahora la investigación lleva a un callejón. Descartas al vecino de la lista y el juego te dice que fue uno al que no puedes hacer nada. Iria ya lo avisó a Roi en §21.4. Lo confirmo como jugadora: es lo que más frustra.

### 3 · `preguntar` no da ninguna respuesta (medio)
- **Reproducir:** `--seed 42`. `seguir hasta aviso`, `perseguir dejar`, `dia`, `semana`, y después `preguntar Vecius 1 4`, `preguntar Burnus 1 1`, `dia`, `semana`.
- **Qué sale:** el parte solo dice «orden 2 («Preguntar en otro castro por un robo»): aplicada.». Vecius y Burnus pasan el día fuera y no vuelven con nada. La pista que llega después es la misma que sale sin preguntar (24-IV, la vaca nueva del otro lado del río).
- **Esperaba:** una línea al volver, aunque sea «Vecius volvió del otro lado del río: allí nadie sabe nada.». Por diseño, preguntar solo dobla la probabilidad durante 30 días, pero sin respuesta parece que la orden no ha servido. Gastas una jornada y no sabes si ha valido de algo.
- **De paso (bajo):** «orden 2 (…): aplicada» saca el número de orden sin `--pruebas`, en contra de lo de la QA 0082. Y `preguntar Medamus 1 7`, con un vecino que no existe, solo repite la lista, sin decir qué está mal.

### 4 · `ayuda` no menciona la investigación (medio)
- **Reproducir:** `ayuda` en cualquier partida.
- **Qué sale:** no aparecen `robos`, `acusar`, `ver-ganado`, `preguntar` ni `dejarlo`, ni `encuentro dejarlos-ir | ir-tras-ellos`. Solo salen en `robos` y en la parada del robo.
- **Esperaba:** una línea en la ayuda junto a `perseguir`/`encuentro`. Quien no lee el guion no sabe que hay investigación.

### 5 · Los casos se cierran solos y sin explicación (medio)
- **Reproducir:**
  - `--seed 4` (como en el punto 1): la reclamación reabierta por la res vista el 28-VIII-297 acaba el 2-IX con «Lo de la vaca de la casa de Veroblius se queda así: no ha vuelto.». Cinco días después de ver la vaca en su prado, sin que el jugador pueda hacer nada.
  - `--seed 42`: con «ya no dudan: fueron los del norte», el caso desaparece de `robos` («Ninguno: … o se sabe quién fue o ya no hay nada que reclamar») sin más línea.
- **Esperaba:**
  - Con la vaca vista, una parada o al menos una línea de por qué se queda así: niegan, no quieren pleito, está lejos…
  - Que `robos` siga enseñando los casos sabidos y los cerrados del año, con cómo acabaron. Ahora no hay ningún sitio donde ver una reclamación abierta de un robo sabido.

### 6 · Acertar al acusar se delata porque el caso desaparece; «devuelven algo» no dice qué (medio)
- **Reproducir:** `--seed 4`, 13 veces `seguir hasta aviso`, `perseguir dejar`, `dia`, `semana 3`, `acusar 1 4`, `dia`, `robos`.
- **Qué sale:** «no reconocen nada, pero devuelven algo: «Tomad esto, y que no se hable más.»» y `robos` queda vacío. En `gente`, la casa de Veroblius pasa de 3 a 4 vacas: le devuelven la vaca entera.
- **Esperaba:**
  - Que diga lo que vuelve («devuelven la vaca» o «una oveja por la vaca»).
  - Que no sea `robos` quien confirme que acertaste. Si acusas en falso, el caso sigue en la lista; si aciertas, se va. Eso es un chivato: la gracia de «no reconocen nada» se pierde.

### 7 · Acusar en falso no deja huella que se note (medio)
- **Reproducir:** `--seed 42`. `seguir hasta aviso`, `perseguir dejar`, `dia`, `semana 2`, `acusar 1 4`, `dia`, `acusar 1 6`, `dia`, `seguir hasta aviso`.
- **Qué sale:**
  - Acuso a dos castros inocentes en dos días. El juego avisa «es otra ofensa, y de las que no se olvidan».
  - El 5-V sale «Lo de la casa de Vecius con los del otro lado del río se ha quedado en nada» y el 7-V «lo arreglaron, con parientes de por medio». En una semana, olvidado.
  - Nada en `gente` ni en `robos` dice que esos vecinos estén ofendidos con nosotros.
- **Esperaba:**
  - Que la ofensa se vea en algún sitio, por ejemplo una línea en `robos` o en la ficha del vecino («desde que los llamasteis ladrones, no hay trato»).
  - Que no se apague antes que el propio robo.
  - Además, acusar a un vecino que nadie sospechaba (los de más allá del monte) no lleva ningún aviso. Ahora acusar a voleo sale casi gratis. Las cifras de RI4 (fama −15 un año) no se perciben jugando.
- **Para:** Roi (si es equilibrio) y Antía (dónde se ve).

### 8 · Con lluvia «no habrá huellas», pero la partida los alcanza igual (medio)
- **Reproducir:**
  - `--guion sim/tests/guiones/robo.txt` (semilla 42): la parada dice «la lluvia borra las huellas (nadie lo ha oído)», «ya: tanto pueden alcanzarlos como llegar tarde». Con `perseguir ya`, Alluquius «los alcanzaron».
  - En `--seed 4`, el 1-III-296, robo oído con lluvia: «ya: lo más probable es que los alcancen».
- **Esperaba:** que la lluvia sin oírlos bajara mucho la probabilidad de alcanzarlos, o que la parada lo explicara («sin huellas, solo si van por el camino de siempre»). Si no, la información del rastro no cambia la decisión, y el jugador lo nota a la primera.

### 9 · El cercado no se ve jugando (medio)
- **Reproducir:** semillas 1–8, de 3 a 9 años: 30 robos y 8 oídos.
  - Ninguna noche de cercado.
  - Cinco veces sale la línea vieja: «De noche se oyó al ganado de la casa de Camalus: alguien quiso llevárselo, pero huyó sin nada.» (semilla 1, 17-XII-300; semillas 2, 3 y 5 igual).
- **Esperaba:** con §21.3.1 (sin `oidos_se_llevan` cuando hay cercado) esas noches deberían ser del cercado: «salieron dando voces y acudió la gente». Lo vuelvo a mirar cuando entre. Mientras no esté `robo-forzado` (§21.3.5), el cercado no se puede probar a mano.
- **Lo que ve el jugador hoy:** la «pelea en directo» que pidió el director no sale en una partida normal.

### 10 · Las peleas que no decide el jugador no paran el tiempo (medio)
- **Reproducir:** `--seed 4`, `seguir hasta aviso` hasta el 1-III-296.
  - El 24-XII-297, «Los de la casa de Burnus y sus parientes fueron a por ella y la trajeron», con Burnus «herida honda, guarda cama».
  - El 28-II-296, «la reclamación acabó en pelea», con Caturo herido de gravedad y «vendrán a por ganado».
  - El 1-III, nuevo robo, este sí oído.
  - Todo sale en un solo parte de 71 días, sin parar.
- **Esperaba:** que «seguir hasta aviso» parara con una herida honda de una pelea con otro castro, o con «vendrán a por ganado». Es una escalada de tres pasos que el jugador solo lee al final. Ir a por la res (P1412) sigue fuera del texto, pero ya pasa sola, con heridos.

### 11 · En Una vida no puedes investigar el robo de tu propia casa (medio)
- **Reproducir:** `--seed 9 --modo vida`, `llevar Veroblius`, `seguir`, `seguir`, `perseguir dejar`, `robos`, `acusar 1 2`.
- **Qué sale:** «No entiendo «robos» en el modo persona.». Veroblius encabeza su casa y la partida de esa noche, pero no puede ni ver el caso.
- **Además:** con `dias 20` no sale nada de cómo va la reclamación; las noches no se enseñan.
- **Esperaba:** al menos `robos` de solo lectura en Una vida. Y, si encabezas la casa robada, las mismas órdenes que en El común: P1417 lo deja «sin jugador», pero aquí el jugador es esa cabeza.
- **Para:** Roi, porque es de diseño.

### 12 · El robo que nadie oyó se cuenta de noche con lo que se verá al alba (bajo)
- **Reproducir:** cualquier robo sin oír, por ejemplo `--seed 1`, 25-I-299: «ROBO DE ESTA NOCHE · … · se fueron hacia donde viven los de abajo (nadie lo ha oído: se sabrá al alba)».
- **Esperaba:** se entiende que es un atajo para decidir la partida del alba. Aun así, leer «nadie lo ha oído» y, en la misma línea, por dónde se fueron chirría. Propuesta: titularla «ROBO DE ANOCHE · lo que se verá al alba».

### 13 · Las novedades del caso salen desordenadas (bajo)
- **Reproducir:** `--seed 4`, parte del 1-III-296: «24 de diciembre: Los de más allá del monte reclaman… por los golpes» sale después del robo del 1 de marzo. Y en la semilla 42: 17-IV, después 16-IV; 24-IV, después 22-IV.
- **Esperaba:** en una investigación el orden es la historia. En `robos` sí van en orden, pero en el parte no.

### 14 · `robos` repite las frases enteras de las acusaciones (bajo)
- **Reproducir:** semilla 42, tras dos acusaciones: cada una ocupa una línea larga con las comillas y el juramento.
- **Esperaba:** un resumen en la lista («29 de abril: acusasteis a los del otro lado del río; lo juraron»), con la frase entera en el parte.

## Impresiones como jugadora

**Lo que pidió el director:** «depende de la situación, puede haber pelea en directo y si no se sabe hay una investigación».

- **Depende de la situación: sí, y es lo mejor.**
  - Lluvia, río, huellas que se abren en abanico, oído o no, cuántos eran, «hablaban como los de aquí». Cada robo se lee distinto y la parada dice por qué.
  - Lo que aún no pesa: lo que dice la situación casi no cambia lo que pasa al perseguir (punto 8).
- **Pelea en directo: casi no se ve.**
  - De 30 robos, 22 nadie los oye. Ninguno ha llegado al cercado.
  - Las peleas que hay se cuentan en una línea del parte, a menudo semanas después y sin parar el tiempo (punto 10).
  - En Una vida sales con la partida, pero el encuentro se resume por la noche.
  - Hoy no he vivido ninguna pelea «en directo». Con el cercado y `robo-forzado` debería llegar, y lo vuelvo a jugar entonces.
- **Si no se sabe, investigación: existe, pero hoy es más trámite que juego.**
  - El momento bueno: el rumor falso («una vaca que antes no tenían») te tienta, acusas, juran y se van ofendidos; pides ver su ganado y quedan limpios. Esa cadena engancha y se lee muy bien.
  - El resto falla:
    - Las pistas llegan solas y sin parar el tiempo (punto 1).
    - Preguntar no devuelve nada (punto 3).
    - El culpable suele ser alguien a quien no puedes tocar (punto 2).
    - Acertar o fallar al acusar casi no tiene consecuencias visibles (puntos 6 y 7).
    - El caso se cierra solo (punto 5).
  - Como jugadora, la decisión que noto es la de la noche (salir ya, juntar o dejar) y la de acusar. «Preguntar» y «dejarlo» no los noto.
- **Lo que no aburre:** la parada del robo es clara y corta, con lo que arriesga cada opción en una línea. Y guardar y cargar en mitad de un caso funciona sin fallos.
- **Lo que sobra o cansa:** la línea del día siguiente «Nadie sale tras ellos: la casa de X lo reclamará» repite lo que acabas de ordenar. Y la acusación entera repetida en `robos`.

**Mis tres prioridades:**
1. Parar el tiempo con las pistas fuertes y con las peleas.
2. Que se pueda actuar contra todo sospechoso que se nombra, o que el juego diga por qué no.
3. Que preguntar y acusar tengan una respuesta y una consecuencia que se vean.

## A quién le toca

- **Antía:** 1, 3, 4, 6 (qué vuelve y `robos` como chivato), 8 (lo que dice la parada), 10, 12, 13 y 14.
- **Roi:** 2 (decisión de los de lejos), 5, 7 (cuánto dura la ofensa), 8 (efecto de la lluvia), 11 (Una vida) y 9 (revisar cuando entre §21.3).
- **Iria:** nada histórico que vetar. Las frases que se añadan para los puntos 3, 5 y 6 pasarán por ella.
