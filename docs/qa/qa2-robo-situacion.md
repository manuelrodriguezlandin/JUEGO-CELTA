# QA 2 · El robo según la situación (Uxía, 23-12-2026)

Jugado sobre `claude/vigilant-euler-9wrezh` en `0a78b06`, con los arreglos de la QA 1 (ADR 0063 §21.5–§21.7, Roi P1441–P1453, frases de Iria §21.6). No informo de lo que ya está cambiando Antía por §21.9: «lo que se sabe del robo de {casa}», «vendrán a por ganado» sin motivo, «Mañana Veroblius irá a preguntar…» en tercera persona y la línea larga de la ayuda. Tampoco de las cifras de Roi en §21.8 (P1454–P1459).

**Qué he jugado:**
- `--pruebas` solo para `robo-forzado`, y lo demás como jugadora.
- **El común, robos forzados:**
  - semilla 12, en el cercado;
  - semillas 5 y 11, sin oír y en seco;
  - 59 semillas más (13–71) para buscar alcances, con «ya» y con `encuentro dejarlos-ir` / `ir-tras-ellos`: 31 robos y 6 alcances (7 con la semilla 5).
- **El común, robo natural:** semilla 42, el 13-IV, sin oír, con lluvia y de los de fuera (los del norte). Lo he jugado tres veces:
  - con `juntar 4`, `preguntar` y una acusación a quien nadie señalaba;
  - con «dejar» siempre y 450 días sin hacer nada;
  - con `preguntar` y `seguir hasta aviso`.
- **La investigación, en la semilla 11:** dos ramas sobre el mismo robo. En una acuso a la primera. En la otra pido ver el ganado a dos vecinos y después acuso.
- **Una vida, semilla 9:**
  - llevando a Veroblius: el robo de la noche del 21 (oído, natural) y el forzado del 22 (sin oír, con lluvia); `robos`, `preguntar` yendo yo, `ver-ganado`, `acusar` y `dormir`;
  - llevando a Caturo, de otra casa: 19 días.
- **En total:** 9 robos jugados a fondo y unos 30 más solo hasta la persecución.

Gravedad: **crítico**, rompe la promesa del sistema o bloquea; **medio**, se nota y confunde; **bajo**, pulido.

## Puntos

### 1 · La persecución nombra al ladrón que el castro no sabe (crítico)
- **Reproducir:**
  - `--seed 42`, `seguir hasta aviso` (robo del 13-IV, sin oír, con lluvia), `perseguir juntar 4`, `dia`, `robos`.
  - `--seed 11 --pruebas`: `robo-forzado Mearus`, `dia`, `perseguir ya`, `dia`, `robos`.
  - `--seed 9 --modo vida --pruebas`: `llevar Veroblius`, `seguir`, `seguir`, `perseguir dejar`, `seguir`, `robo-forzado Veroblius`, `seguir` ×3; en la parada del alba, `perseguir ya`, y luego la noche del 23.
- **Qué sale:**
  - Semilla 42: la respuesta a la orden dice «van más, pero **los del norte** les sacan más ventaja». El parte dice «Llegaron tarde: … **los del norte** ya estaban en su tierra con la vaca». Y justo después `robos` dice «no se sabe quién fue».
  - Semilla 11: «Llegaron tarde: **los de Alto do Castro** viven muy cerca y ya estaban en su tierra con la vaca». `robos` sigue sospechando de tres.
  - Semilla 9 (Una vida): de noche, «Llegasteis tarde: los de Alto do Castro viven muy cerca…». Al día siguiente `acusar 2 1` contesta «aunque nadie ha dicho nada de ellos en este robo».
- **Esperaba:** que si no los alcanzan no se diga quiénes eran: «Llegaron tarde: con la lluvia perdieron el rastro y volvieron sin la vaca». Y en la orden, «les sacan más ventaja» sin nombre.
- **Por qué importa:** el juego te da la solución en la primera línea del parte, y luego te pide investigarla. Y la contradicción con «nadie ha dicho nada de ellos» se ve a la primera.
- **Para:** Antía. Las frases van a Iria.

### 2 · En Una vida, `dormir` se queda atascado tras «perseguir dejar» (crítico)
- **Reproducir:** `--seed 9 --modo vida`: `llevar Veroblius`, `seguir`, `seguir`, `perseguir dejar`, `dormir` (amanece el 22), y luego `dormir` ×3.
- **Qué sale:**
  - La primera vez: «Si te echas ahora, dejas: moler… vigilar de noche…».
  - Después, siempre: «Te echas a descansar hasta mañana. Sales con los que van tras el ganado: hoy no puedes quedarte para otra cosa.»
  - El tiempo no avanza. Lo he repetido 8 veces y solo sale de ahí con `seguir` o con `dias`.
  - Ese día nadie sale tras el ganado: dijiste «dejar», y la tarde es acarrear en el bosque.
- **Lo correcto, con «perseguir ya»:** el mismo mensaje tiene sentido, porque estás fuera. Aun así, «Te echas a descansar hasta mañana» seguido de «no puedes» se contradice.
- **Esperaba:** que con «dejar» te eches de verdad. Con la partida fuera, solo «Sales con los que van tras el ganado: hoy no puedes echarte.»
- **Para:** Antía.

### 3 · En Una vida no se sabe cómo investigar (medio)
- **Reproducir:** `--seed 9 --modo vida --pruebas`, como en el punto 2, con el robo forzado del 22. Ya en la mañana del 23, `robos`, `ayuda` y `preguntar Veroblius 2 1`.
- **Qué sale:**
  - `robos` enseña el caso, pero no las órdenes (`acusar`, `ver-ganado`, `preguntar`, `dejarlo`) ni la lista numerada de vecinos. Sin esa lista no sabes qué número es cada vecino.
  - `ayuda` de Una vida no las nombra.
  - `preguntar Veroblius 2 1` (la forma de El común) contesta «No hay ningún robo sin averiguar con ese número», con el robo 2 en pantalla.
  - La forma buena es `preguntar 2 3`, y solo la encontré leyendo el código.
- **Esperaba:** en Una vida, `robos` con las mismas dos líneas de pie que en El común, adaptadas («preguntar <robo> <vecino>: vas tú»), y un mensaje que diga «En Una vida vas tú: preguntar <robo> <vecino>».
- **Para:** Antía.

### 4 · El cercado: «huyeron sin el ganado» y luego «devolvieron la vaca» (medio)
- **Reproducir:** `--seed 12 --pruebas`: `robo-forzado Reburrus cercado`, `dia`, `robos`, `dia`, `robos`.
- **Qué sale:**
  - El parte dice «hubo golpes a oscuras y huyeron sin el ganado».
  - `robos` abre «1 · La casa de Mearus · **la vaca** · … se sospecha de…» como robo sin averiguar.
  - Al día siguiente pasa a «acabó: **devolvieron la vaca**». Nadie devolvió nada, porque la vaca nunca salió del cercado.
- **Esperaba:** o no abrir caso (no falta nada), o abrirlo como intento («quisieron llevarse la vaca; no se sabe quiénes eran») y cerrarlo con «no se llevaron nada».
- **Lo bueno:** la pelea del cercado ya sale, se lee bien y deja a Albura con un golpe. Es la primera «pelea en directo» que he visto.
- **Para:** Antía (texto y caso) y Roi (si el intento merece investigación).

### 5 · Investigar sale peor que acusar a la primera, y negarse a enseñar el ganado no cuenta (medio)
- **Reproducir:** `--seed 11 --pruebas`, `robo-forzado Mearus`, `dia`, `perseguir dejar`, `dia`. Desde ahí, dos ramas:
  - a) `acusar 1 1`, `dia`;
  - b) `ver-ganado 1 1`, `dia`, `ver-ganado 1 3`, `dia`, `acusar 1 1`, `dia`.
- **Qué sale:**
  - a) Los de Alto do Castro «no reconocen nada, pero devuelven la vaca».
  - b) Los dos vecinos contestan lo mismo («Nadie viene a mirar lo nuestro»), el culpable igual que el inocente. Las sospechas no cambian. Luego, al acusar al culpable, «lo niegan… lo juran… y se van ofendidos», y queda «os miran mal».
- **Esperaba:** que negarse a sacar el ganado pese algo: más sospecha sobre quien se niega, o que el inocente acepte más a menudo. Y que preparar la acusación no la empeore.
- **Por qué importa:**
  - Es una sola semilla, pero es justo lo que un jugador prueba primero, y aprende que investigar no compensa.
  - En Una vida (semilla 9), en cambio, `preguntar` sí acotó a un solo sospechoso. Ahí funciona.
- **Para:** Roi.

### 6 · Al alcanzarlos nunca sueltan el ganado: `dejarlos-ir` / `ir-tras-ellos` no se puede probar (medio)
- **Reproducir:** `--pruebas`, `robo-forzado Mearus`, `dia`, `perseguir ya`, `encuentro dejarlos-ir` (o `ir-tras-ellos`), `dia`, en las semillas 13–71.
- **Qué sale:**
  - 7 alcances (semillas 5, 21, 30, 38, 46, 62 y 67). En todos: «Los alcanzaron; X habló con ellos y la devolvieron.»
  - Las dos opciones del encuentro dan lo mismo, palabra por palabra.
  - `robo-forzado` siempre usa al vecino más cercano: se reconocen y hablan, así que la rama de soltar (P1410, CF27) nunca llega.
- **Esperaba:** poder forzar a un vecino lejano o de fuera (`robo-forzado <persona> [cercado] [lejos]`) para jugar la rama de soltar. Y, si con el vecino de al lado nunca sueltan, que la parada no ofrezca `dejarlos-ir | ir-tras-ellos` o que diga «si son de aquí, hablaréis».
- **Para:** Antía (herramienta) y Roi (si con vecinos cercanos debe poder pasar).

### 7 · Una pista que señala a uno solo no da el caso por sabido ni para el tiempo (medio)
- **Reproducir:** `--seed 42`: `seguir hasta aviso`, `perseguir juntar 4`, `encuentro ir-tras-ellos`, `dia`, `preguntar Vecius 1 4`, `seguir hasta aviso`.
- **Qué sale:**
  - El 21-IV sale «Alguien vio pasar ganado al alba después del robo de la casa de Vecius: iba **con los del norte**», pero el tiempo no se corta (tramo de 59 días).
  - `robos` sigue diciendo «se sospecha de los del otro lado del río, y de gente de fuera: los del norte».
  - La parada nueva «LO QUE SE SABE DEL ROBO» (P1441) solo me ha salido siguiendo el guion `se_ve/robo_pista_corta.txt`. En tres partidas jugadas a mi manera con la misma semilla, nunca.
- **Esperaba:** que «iba con los del norte», que no deja dudas, se cuente como pista fuerte («ya no dudan»), con su parada. O, si es una vista lejana que puede fallar, que la frase lo diga («le pareció que iba con…»).
- **Para:** Roi (cuándo es fuerte) y Antía (la parada).

### 8 · Un caso abandonado desaparece sin pasar a «Sabidos y acabados» y se da por perdido dos veces (medio)
- **Reproducir:** `--seed 42`, `seguir hasta aviso` y `perseguir dejar` repetidos (450 días), y luego `robos`.
- **Qué sale:**
  - El 12-VII-300: «En la casa de Vecius, de la vaca: «Lo damos por perdido.»»
  - El 14-IV-299: «Pasado un año, en la casa de Vecius ya no cuentan con volver a ver la vaca.»
  - El 13-VI-299, `robos` dice «Ninguno…» y no enseña el bloque «ROBOS SABIDOS Y ACABADOS» aunque el caso se cerró hace dos meses.
- **Esperaba:** un solo cierre («lo dan por perdido») y que el caso quede en «Sabidos y acabados · del último año» con «acabó: lo dieron por perdido».
- **Para:** Antía.

### 9 · `robo-forzado` falla en silencio (medio, herramienta de QA)
- **Reproducir:** `--pruebas`, `robo-forzado Mearus`, `dia`, en las semillas 3, 15, 19, 25, 28 y 39.
- **Qué sale:**
  - Responde «(pruebas) Esta noche roban a la casa de …» y luego no pasa nada: ni robo, ni parada, ni caso.
  - En la semilla 3 la noche llueve; en las otras es seca.
  - Aparte, en las semillas 17, 20, 22 y 23, que no tienen ningún Mearus, sale la línea de uso en lugar de «no hay nadie que se llame Mearus».
- **Esperaba:** que el robo forzado ocurra siempre, o que diga por qué no («esa noche el castro vela y no se acercan…»).
- **Para:** Antía.

### 10 · El mismo día, las consecuencias salen antes que lo que las causa (bajo)
- **Reproducir:**
  - `--seed 12 --pruebas`, `robo-forzado Reburrus cercado`, `dia`: «el castro se pone atento» y «Albura salió de la pelea con un golpe» salen antes de la pelea del cercado.
  - `--seed 5 --pruebas`, `robo-forzado Mearus`, `dia`, `perseguir ya`, `dia`: «La casa de Mearus reclama a los de Alto do Castro la vaca» sale antes de «Los alcanzaron; … la devolvieron». Es una reclamación de algo ya devuelto.
  - Una vida, Caturo (semilla 9), noche del 22: «reclama a los de abajo» sale antes de «Veroblius salió tras ellos».
- **Esperaba:** dentro de un día, el orden de la historia: robo, pelea o persecución, consecuencias. La reclamación de algo ya devuelto no debería salir.
- **Para:** Antía.

### 11 · En Una vida, el título del robo sin oír se contradice (bajo)
- **Reproducir:** `--seed 9 --modo vida --pruebas`, el robo forzado del 22 (como en el punto 3); la parada del alba del 23.
- **Qué sale:** «la lluvia borra las huellas (nadie lo oyó: las huellas se han visto al alba)». En El común ya salía bien: «nadie lo oyó; al alba: la lluvia borra las huellas».
- **Esperaba:** el mismo título que en El común.
- **Para:** Antía.

### 12 · «Sabidos y acabados» incluye un caso que no ha acabado (bajo)
- **Reproducir:** `--seed 9 --modo vida`, `llevar Veroblius`, `seguir` ×2, `perseguir dejar`, `dormir`, `robos`.
- **Qué sale:** bajo «ROBOS SABIDOS Y ACABADOS» aparece «1 · Tu casa · las dos vacas · … · lo dan por sabido: los de abajo; la reclamación sigue».
- **Esperaba:** un bloque «Sabidos, la reclamación sigue», o titular el bloque «Sabidos».
- **Para:** Antía.

### 13 · Tras hacer las paces, `robos` sigue diciendo «os miran mal» (bajo)
- **Reproducir:** `--seed 42`: `seguir hasta aviso`, `perseguir juntar 4`, `dia`, `preguntar Vecius 1 4`, `dia` ×2, `semana`, `acusar 1 3`, `dia`, `seguir hasta aviso`, `robos`.
- **Qué sale:** el 26-V, «La casa de Vecius dio comida para cuatro días a los de más allá de Alto do Castro, y quedaron en paz». En `robos` sigue «Desde que los acusasteis, los de más allá de Alto do Castro os miran mal».
- **Esperaba:** si la fama dura un año, que lo diga: «Quedasteis en paz, pero no lo olvidan.»
- **Lo bueno:** acusar a quien nadie señalaba ya avisa: «Acusarlos así es buscar pelea». Ese punto de la QA 1 está resuelto.
- **Para:** Antía. La frase va a Iria.

### 14 · En Una vida, el día de preguntar no se vive (bajo)
- **Reproducir:** `--seed 9 --modo vida --pruebas`, con el robo forzado del 22; en la mañana del 23, `perseguir dejar`, `preguntar 2 3`, `seguir` ×4.
- **Qué sale:**
  - El 24 pasas el día «explorar y vigilar fuera… sin novedad».
  - Por la noche sale «Veroblius volvió de donde viven los de más allá de Alto do Castro: «Allí dicen…»», en tercera persona, siendo tú Veroblius.
- **Esperaba:** que la franja diga «preguntar donde los de más allá de Alto do Castro» y que la respuesta llegue al volver, en primera persona («Vuelves de…»). Si la tercera persona entra ya en el cambio de §21.9, quedaos solo con lo de la franja.
- **Para:** Antía.

### 15 · Desde otra casa, el robo no entra en las charlas (bajo)
- **Reproducir:** `--seed 9 --modo vida`, `llevar Caturo`, `seguir` hasta el 25-III y `dias 15`.
- **Qué sale:**
  - En 19 días, con dos vacas robadas a los Veroblius, la noche cuenta la reclamación y la devolución, pero nadie lo comenta.
  - La única línea cercana es la de Reburrus, «Esta noche, las terneras y los corderos dentro.», y se responde con las respuestas del tiempo («Habrá que tener leña a mano / Peor sería en la siega / Ya pasará»).
- **Esperaba:** algún chisme del robo en la velada, y respuestas que encajen con la frase del ganado.
- **Para:** Roi (charlas) e Iria (frases).

## Lo que ya funciona (de la QA 1)
- `preguntar` responde («Vecius volvió…: «Allí nadie sabe nada.»») y queda en `robos`.
- A los de fuera no se les acusa, y `robos` explica por qué.
- `robos` resume cada acto en una línea corta y, si la vaca vuelve, dice que vuelve.
- Con lluvia, la parada explica «Sin huellas que seguir, solo los alcanzarán si aciertan…».
- El cercado da pelea con un herido.
- En Una vida, quien encabeza la casa robada ya puede investigar, y la investigación acota.

## Impresiones como jugadora

1. **La situación ya se nota, pero el parte la estropea.** La parada de cada robo es distinta y se entiende: lluvia, cercado, de fuera, cuántos eran. Y el cercado por fin da una pelea de verdad. Pero cuando la partida llega tarde, el parte suelta el nombre del ladrón (punto 1), y desde ahí la investigación es teatro. Es lo primero que arreglaría: con eso solo, el resto ya se siente como una situación de verdad y no como un menú.
2. **Investigar todavía no compensa en El común; en Una vida, sí.** En El común, acusar a la primera me devolvió la vaca, y pedir ver el ganado no distinguió al culpable del inocente (punto 5). En Una vida, ir yo a preguntar y volver con «allí no ha entrado ganado nuevo» acotó las sospechas a un solo vecino. Ese momento engancha: es la investigación que pedía el director.
3. **Paradas: faltan las buenas y sobra un atasco.** La pista que señala a uno solo pasa sin parar el tiempo (punto 7). En Una vida, `dormir` me dejó atascada en el mismo día (punto 2), y sin la lista de vecinos ni las órdenes en `robos` no sabía qué escribir (punto 3). Cuando todo encaja, la secuencia robo → parada → pista → acusar se lee como una historia, y casi lo es.

## A quién le toca

- **Antía:** 1, 2, 3, 4 (texto), 6 (herramienta), 7 (parada), 8, 9, 10, 11, 12, 13 y 14.
- **Roi:** 4 (si un intento se investiga), 5, 6 (si los cercanos sueltan), 7 (cuándo es fuerte) y 15.
- **Iria:** nada que vetar. Pasan por ella las frases nuevas de 1, 13 y 15.

Recuento: 2 críticos, 7 medios y 6 bajos.
