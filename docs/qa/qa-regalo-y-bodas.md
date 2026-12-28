# QA · lo que pone cada casa, el regalo y el convite (E4a) y las bodas con los vecinos (CF18-a y CF18-b)

_Uxía (QA), 27-12-2026. `galsim_texto` de `claude/vigilant-euler-9wrezh` (ebc0069), compilado en `build/uxia2`. Sin `--pruebas` salvo donde se dice. Partidas:_
- _El común con la semilla 42 (regalo y convite, años 1 y 2), la 8 (la boda del caso «se ve»), la 14 (una boda que viene y otra que se va) y la 18 (la casa del que llega);_
- _30 partidas largas de El común (semillas 1–30, `guiones-regalo-bodas/comun_largo_100.txt`: 100 «seguir», unos 19 años cada una), dos veces: una sin `--pruebas` y otra con `--pruebas` y `bodas` al final;_
- _Una vida: 24 partidas de unos 12 años con «dias 30» (semillas 1–24, `elegir 1`) y 13 de 10–14 años vividas franja a franja («seguir» ×3 y «dormir»), para buscar las líneas de la boda en tu casa;_
- _`llevar` en El común el día de una boda (semillas 8 y 14)._

**Resumen.** El regalo y el convite funcionan sin fallos graves de cuentas y la asamblea se entiende: la tabla «Lo que pone cada casa» y las frases de cada casa («Nos pedís más de lo que nos sobra.», «Eso sale de la boca de los míos.») dicen por qué vota cada una. El problema es que **lo que se gana no se ve**. Tras el regalo, el convite y la vuelta, `postura` y `robos` dicen lo mismo que antes, y nada del parte cuenta que los de abajo os roben menos o que haya más bodas con ellos: solo `--pruebas` enseña «recelo -5» de un recelo que ya era 0. Las bodas salen con la frecuencia de la decisión 0097 (57 en 30 partidas, una cada 10 años). Están bien escritas: la ficha («Vino de los del otro lado del río (Montesandeu) al casarse con Viriatus, este año.») y «Tenemos parientes allí» en `postura` son de lo mejor. Pero en el parte son una línea entre veinte. En Una vida, la boda de tu casa pasa sin decirse si avanzas con «dias». Y cuando el que viene es él, la línea dice «Se casan Acca, de la casa de Nicer [190], y Nicer [190]».

## Fallos

| # | Grav. | Qué pasa | Cómo verlo | Lo que esperaba | A quién |
|---|---|---|---|---|---|
| R1 | **crítico** | **Lo que se gana regalando no se ve.** Regalo a los de abajo, entrega y vuelta (21-XII): `postura` da «Los de abajo: os habláis.» antes, después y tras la vuelta, y `robos` igual. Con `--pruebas`, la entrega dice «(… 0,7 días de su comida; recelo -5, fama +2)», pero el recelo ya era 0 (lo dice la vista `bodas`), así que no baja nada que se vea. El lazo de P1700 (os roban × 0,6 durante un año) y el ×2 de las bodas tras el convite (la vista `bodas` lo enseña: Meira pasa de 1,25 a 2,59) no salen en ninguna pantalla sin `--pruebas`. P1700 decía «y se ve en el parte» | `--pruebas --guion guiones-regalo-bodas/regalo_postura_igual.txt` (semilla 42); convite: `convite_porque.txt` | En `postura` y `robos`, la línea del vecino con el lazo mientras dura: «Les llevasteis un regalo en otoño: están en deuda con vosotros.» (o la palabra de Iria). Tras el convite: «Se habló de bodas con ellos.». Y al acabar el lazo, que se diga | Antía (texto); qué decir, Roi; frase, Iria |
| B3 | **crítico** | **En Una vida y con `llevar`, la boda de tu casa no corta «dias» ni se dice.** Llevando a Viriatus con «dias 4» por el 1-III-299, su hermano Veroblius se casa y se va para siempre, y solo sale la tabla de los días. Viviendo ese día franja a franja, sí sale la línea de la noche («Veroblius se ha ido hoy con los del otro lado del río: se ha casado allí. Se ha llevado una oveja.»). La línea del alba («Hoy viene a vivir con vosotros…») solo se escribe en Una vida (`vida()` en `person_mode.cpp`), y ni la boda ni la marcha están en `life_cuts`. En 24 partidas de Una vida con «dias 30» y 13 vividas franja a franja (unos 300 años en total) no he visto ninguna línea de boda. Puede ser azar (esperaba 2 o 3), pero con «dias», que es como se juega, no saldría nunca | `--seed 14 --guion guiones-regalo-bodas/boda_dias_calla.txt`; el mismo día por franjas, `boda_noche_franjas.txt` | Que «dias» se corte al alba de una boda de tu casa, como con una muerte (P1627), y diga quién viene o quién se va | Antía |
| R2 | media | **Un regalo que nadie puede poner sale adelante.** «sondear regalo xinzo 1 vaca»: todas las casas «nada: no se le pide» o «nada: no les sobra», «Con lo que sobra no llega: faltarían una vaca.», y aun así «Resultado probable: Va justo.». Sale «porque nadie se opone». Al día siguiente: «No sale lo acordado para los de la otra ladera (Xinzo): nadie podía poner. Habrá que avisarles.» No hay ninguna orden para avisar y, con `--pruebas`, no cambia nada (recelo de Xinzo 0 antes y después) | `guiones-regalo-bodas/regalo_nada_que_dar.txt` (semilla 42, 20-VI-299) | Que el sondeo y `proponer` lo paren: «Nadie puede poner una vaca: no hay de dónde.» (como «Ahora no hay de dónde» del convite en primavera). Si no, quitar «Habrá que avisarles» | Antía; frase, Iria |
| R3 | media | **La razón de la asamblea dice lo contrario de los pesos.** El convite sale con Alluquius, Burnus y Camalus en contra (1,0 + 1,6 + 1,1 = 3,7) frente a «Tu voz» 3,3, y dice «Sale porque pesan más las casas a favor que las que están en contra.». Ninguna casa está a favor: las que dudan te siguen. El regalo de dos ovejas se aplaza con 2,0 en contra frente a 2,2 y dice «Se aplaza porque pesan más las casas que están en contra.». La frase es fija para cada resultado (`text_game.cpp`, P1309) | `convite_porque.txt`; `regalo_aplaza_porque.txt` (semilla 42, 22-IX-299) | Una razón que salga de las cuentas: «Sale porque las casas que dudan se ponen de tu lado.» / «Se aplaza: las que dudan no se ponen de tu lado.» | Antía; palabras, Roi |
| R4 | media | **La tabla de la víspera no es la que vota ni la que sale.** En `regalo.txt`, la víspera dice «Medamus · suficiente · nada: no les sobra» y en el sondeo «no se decide». En la asamblea, Medamus vota «en contra «Eso sale de la boca de los míos.»» (se le pide), y al salir «han puesto: Deocena, unos 20 kg de cebada; Medamus, algo de cebada». En el convite, Veroblius es «brazos · dos ayudan a preparar la comida» y luego «Han puesto la comida … Veroblius y Medamus». Entiendo que el reparto se rehace con la comida del día (§19.2), pero entonces la víspera engaña | `sim/tests/guiones/regalo.txt`; `convite_porque.txt` | Que la asamblea enseñe la tabla con la que vota. Si al salir cambia, que se diga quién pone ahora lo que no ponía («Medamus pone algo que ayer no le sobraba.») | Antía |
| R5 | media | **«mucho · algo de cebada» y «algo» sin cantidad.** En la tabla: «Reburrus · sobra · mucho · algo de cebada» (¿mucho o algo?). Lo mismo con Alluquius, Camalus y Veroblius, frente a «Deocena · sobra · mucho · unos 10 kg». En la salida: «Medamus, algo de cebada». En la vuelta: «Han venido los de abajo (Meira) con un regalo…: algo de cebada.». No sé qué di ni qué me han devuelto. «poco · algo de grano» en el convite | `guiones-regalo-bodas/regalo_tabla_palabras.txt` (semilla 42, 20-VI-299); `regalo.txt` | Una cantidad siempre («unos 5 kg», «medio cesto»), como en la tabla de Iria («poco · medio cesto de mijo»). «algo» no es una cantidad: choca con «mucho» | Antía; palabras, Iria |
| R6 | media | **«nada: no se le pide» sin porqué.** Medamus «sobra · nada: no se le pide» y Boutius «para un año malo · nada: no se le pide», mientras Veroblius, «para un año malo», pone «mucho · una oveja». Supongo que no tienen ovejas de sobra, pero la palabra de estado dice lo contrario | `regalo_tabla_palabras.txt`; también el día 0 (`proponer para_fuera a meira 2 ovejas`) | «nada: no tienen ovejas que dar» (o la cosa que sea) | Antía; frase, Iria |
| R7 | media | **La cuenta no cuadra.** Convite del año 1: «Hace falta: unos 50 kg de grano. Con lo que sobra no llega: faltarían unos 40 kg de grano.», con Deocena como única casa que pone, «mucho · unos 20 kg de grano». 50 − 20 son 30. Supongo que es el redondeo de cada cifra por separado | `guiones-regalo-bodas/convite_cuentas.txt` (semilla 42, 21-IX-300) | Redondear lo que falta como la diferencia de lo que se dice | Antía |
| R8 | media | **No se dice si el regalo es pequeño o grande.** Propongo 80 kg, salen 20 («Sale menos de lo acordado: hoy no sobraba tanto.»). Con `--pruebas` son 0,7 días de su comida, un regalo «pequeño» (menos de 1 día, §19.4), pero el texto nunca lo dice. §19.4 pide enseñarlo con palabras («un regalo pequeño / bueno / grande para los de abajo») | `regalo.txt` | En el sondeo y en la salida: «Para los de abajo es un regalo pequeño.» | Antía; frase, Iria |
| B1 | media | **«Se casan Acca, de la casa de Nicer [190], y Nicer [190]».** Cuando el que viene es él, la casa de ella pasa a nombrarse por él el mismo día, y la línea nombra al recién llegado dos veces. Pasa en 4 de las 7 bodas en que viene él (semillas 5, 17, 18 y 23; «Se casan Reburra, de la casa de Mearus, y Mearus…», «Colupata [101], de la casa de Boutius, y Boutius…»; con `--pruebas` se ve que es el mismo: «Dovaecia [115], de la casa de Reburrus [180], y Reburrus [180]»). Además, su ficha dice «Vino él, porque ella llevaba la casa.», y en `gente` ya es «Casa de Nicer [190]» y vota: el que vino porque ella llevaba la casa la encabeza desde el primer día | `--seed 18 --guion guiones-regalo-bodas/boda_casa_del_que_llega.txt` (1-II-289) | Texto: la casa de antes de la boda («Se casan Acca, que lleva su casa, y Nicer, de los de la otra ladera.»). Regla: si viene porque ella lleva la casa, que ella la siga encabezando | Antía (texto); quién encabeza, Roi |
| B2 | media | **La ficha del que se fue dice «ningún sitio».** `oficios Veroblius` da «Veroblius, hombre de 26, ningún sitio» y debajo «Se fue a vivir con los del otro lado del río (Montesandeu) al casarse, este año.». Además va sin número cuando los otros dos Veroblius lo llevan ([55] y [133]) | `--seed 14 --guion guiones-regalo-bodas/boda_se_fue_ficha.txt` | «Veroblius [76], hombre de 26, vive con los del otro lado del río» | Antía |
| B5 | media | **Las noticias de bodas entre vecinos, siempre igual y casi siempre con Castrovite.** De 100 noticias en 30 partidas, las 100 son «Dicen que una de A se casa con uno de B» (Iria: «El sexo, al azar»). En 49 de las 100 está Castrovite («los de más allá del monte», a 21 km), que es el par más frecuente con los de abajo (14) y con los del paso (13). §18.4 habla de «pares de vecinos cercanos» | `comun_largo_100.txt`, semillas 1–30 | El sexo al azar, y Castrovite solo con quien tenga cerca, o mucho menos | Antía; los pares, Roi |
| B4 | baja | **Con `llevar`, el novio no ve su boda.** Llevando a Viriatus el día de su boda (1-III-296, semilla 8), no hay línea del alba, y en la velada sale «Estás en casa, con Medamus (Descansar), Albura [147] (Reunirse), Comea (Cuidar).», sin más. La línea de la noche de quien se va sí sale con `llevar` (B3). En Una vida, tu persona no se casa fuera (`kWhyLed`, CF18-d), así que solo pasa en El común | `--seed 8 --guion guiones-regalo-bodas/boda_llevar_novio.txt` | La línea del alba también con `llevar`, y para el novio: «Hoy viene a vivir contigo Comea, de los del otro lado del río: os casáis.» | Antía; frase, Iria |
| B6 | baja | **De noche, «seguir» repite la noche.** En el modo persona, de noche «seguir» vuelve a escribir la misma noche (con la línea de la boda) y no avanza: hay que escribir «dormir» | `boda_noche_franjas.txt` | Que «seguir» de noche sea «dormir», o que diga «Escribe «dormir».» | Antía |
| R9 | baja | «proponer regalo alto 2 ovejas» da «No conozco al vecino «alto».», y `postura` enseña «Los de Alto do Castro» y «Los de más allá de Alto do Castro» | `--guion` con esa orden el día 0 | «A Alto do Castro no se le lleva un regalo: son de los nuestros.» (o lo que decida Roi) | Antía |
| R10 | baja | **La ayuda.** Pone «lo que se pone para fuera (la 115, con los vecinos)»: el número no le dice nada al jugador. «ayuda regalo» da la ayuda general, y «regalo» o «convite» solos dan «No entiendo» | `ayuda` | «(con los vecinos; se vota en la asamblea)», sin el número | Antía |
| R11 | baja | «faltarían una vaca» | `regalo_nada_que_dar.txt` | «faltaría una vaca» | Antía |
| R12 | baja | **En el convite**, Reburrus y Alluquius dicen «No es mucho, pero también cuesta llevarlo.»: en un convite no se lleva nada, vienen ellos | `conv1` (semilla 42, año 1; `convite_cuentas.txt`) | «…, pero también cuesta prepararlo.» | Iria → Antía |
| R13 | baja | **La línea juntada no casa con las de cada casa.** «Tres casas (Alluquius, Burnus y Camalus): «Es mucho trabajo para los brazos que tenemos.»», pero en su línea Alluquius dice «Nos pedís más de lo que nos sobra.», y Reburrus, que no está entre las tres, sí dice «Es mucho trabajo…» | `convite_porque.txt` | La misma frase arriba y en la línea | Antía |
| B7 | baja | **La vista `bodas` (`--pruebas`)** escribe los pesos con punto («1.25») y pone «1-III del año 1» debajo de «1-VI del año 1» (es el año agrícola) | `bodas` con `--pruebas` | Coma decimal, y la fecha con el año a. C. | Antía |

**Cuenta:** 2 críticos (R1, B3), 10 medios y 8 bajos.

## Lo que he medido

| Medida | Resultado |
|---|---|
| Bodas con vecinos en 30 partidas de unos 19,5 años (unos 585 años de castro) | 57: **0,097 al año**, dentro del 0,08–0,3 de 0097. Entre 0 y 7 por partida; 5 partidas sin ninguna |
| Viene ella / viene él / se va alguien | 48 / 7 / **2** (Veroblius, semilla 14; Cloutia, semilla 4). La ficha de «quien se fue» casi no se ve |
| Con quién | del otro lado del río 15, del paso 14, de abajo 12, de la otra ladera 11, Castrovite 5 (9 % de las bodas con vecinos) |
| Trae cabezas | 36 de 55 («Trae una oveja para la casa.», hasta «una vaca, una oveja y una cabra») |
| Bodas que salen en el parte frente a la vista `bodas` (con `--pruebas`) | 57 de 57: ninguna se pierde en «… y N más» |
| Razón práctica (con `--pruebas`) | «Viene ella, porque él lleva la casa.» 14; «Viene él, porque ella cuida de su madre/padre.» 3; «… ella lleva la casa» 1; sin razón 22 |
| Noticias de bodas entre vecinos | 100 (unas 0,17 al año); 49 con Castrovite; las 100 con «una de … uno de …» |
| El convite y las bodas (semilla 42, `--pruebas`) | Meira pasa de 1,25 a 2,59 en la vista `bodas`. En el castro solo hay un soltero que puede (Reburrus, 38 años), y en los dos años siguientes no se casa |
| Regalos de la semilla 42 | Año 1: se proponen 80 kg de cebada, salen 20 y vuelve «algo de cebada» el 21-XII. Año 2: dos ovejas a Meira, aplazado; una vaca a Xinzo, aprobado sin nada que dar |
| Cuelgues o errores | Ninguno en 30 + 30 partidas largas, 37 de Una vida ni en los guiones |

## Impresiones de jugadora

**El regalo.** La víspera es buena: veo quién pone, quién lleva, quién no puede y por qué vota cada casa. «Nos pedís más de lo que nos sobra.» y «Eso sale de la boca de los míos.» suenan a gente de verdad, y el «insistir» tiene coste (cada casa «pierde 3 de confianza»), que se nota. Pero después del regalo no pasa nada que yo vea. Los de abajo «lo han recibido bien», tres meses después vuelven con «algo de cebada», y ya está. **No sé qué he ganado.** `postura` sigue en «os habláis», y no me entero de que me vayan a robar menos durante un año, que es justo lo que haría que volviera a regalar. **¿Se nota que los de abajo roban menos?** No. En una partida de pocos años hay uno o dos robos, y nada los relaciona con el regalo. Si el lazo no se dice, el jugador no lo descubrirá nunca.

**El convite.** «Vendrían a comer unos veinte de ellos.» y «Han venido a comer los de abajo (Meira), unos veinte. Han puesto la comida…» están bien. Me falta lo que lo distingue del regalo: que se hable de bodas. En El común no hay ninguna línea que lo cuente, y el ×2 solo se ve con `--pruebas`.

**Las bodas.** La línea del parte está bien escrita: quién se casa, de dónde, quién viene, qué trae. **No es un acontecimiento**: sale entre las quejas por el ganado en el sembrado y los catarros de la estación, y si no la buscas no la ves. Lo que sí funciona:
- `postura` con «Tenemos parientes allí: Veroblius se casó allí; Comea vino de allí.» da sentido a la relación con el vecino;
- la ficha de quien vino («Vino de los del otro lado del río (Montesandeu) al casarse con Viriatus, este año.»);
- con `--pruebas`, la razón práctica en el parte («Viene él, porque ella cuida de su madre.»).
**¿Se entiende quién se va y quién viene?** Cuando viene ella, sí. Cuando viene él, la línea lo enreda (B1). Y quien se va casi nunca se ve (2 de 57).

**Cómo encajan.** Sobre el papel, encajan muy bien: el convite dobla las bodas con ese vecino. En la partida es invisible, porque casi nunca hay alguien sin pareja dentro (en la semilla 42, un solo soltero en dos años), y nada me dice «después del convite se habló de bodas». La idea de 18.5, «una boda no se manda, se hace posible», necesita que el jugador vea que la ha hecho posible.

## Ideas (no son fallos)

- **Que la boda corte en El común la primera vez con cada vecino**, o al menos que vaya en el bloque 1 de Novedades: es lo que cambia la relación con ellos.
- **Que el convite deje una línea a los pocos días**, con la frase de Iria «Se ha hablado de bodas con los de abajo.» como rumor del castro. Y si en el año sale una boda con ellos, unir las dos: «Desde el convite…».
- **Que la ficha de la nuestra que se queda diga con quién se casó**: «Se casó con Nicer, de los de la otra ladera, este año.». Hoy solo lo dice la del que viene.
- **Que la vuelta del regalo diga cuánto toca a cada casa que puso**, como el reparto de la ida: así se ve que «la vuelta nunca cubre la ida».
- **Que todas las bodas no caigan el día 1 del mes.** En el parte de una estación salen todas el 1 de algún mes, y se nota que es un sorteo.

## Comprobado que cumple lo pedido

- **ADR 0092 (E4a):**
  - la tabla «Lo que pone cada casa» y sus palabras (mucho, algo, poco, brazos, «nada: van justos»);
  - el aviso «Ahora no hay de dónde. Después de la siega, sí.» del convite en primavera;
  - la salida con quién lleva, «Sale menos de lo acordado», la llegada el mismo día y la vuelta del regalo;
  - **no cumple** lo de P1700 «se ve en el parte» (R1).
- **0097:** 0,097 bodas al año.
- **ADR 0094 / §18.5:**
  - la línea del parte en el bloque 3, sin cortar;
  - la ficha de quien vino y de quien se fue;
  - «Tenemos parientes allí»;
  - nunca la palabra «dote» (0 veces en 60 partidas);
  - ninguna frase describe el rito;
  - la línea de la noche de Una vida existe, pero con «dias» no sale (B3).

## Frases de Iria (27-12-2026; P1790–P1798)

Huecos: {vecino} = el nombre del vecino tal como sale hoy («los de abajo», «los del otro lado del río»); {estación} = primavera, verano, otoño o invierno; {cosa}, {persona}, {casa}, {conflicto} como en el resto del texto. Nada de esto describe un rito ni dice «dote», «alianza», «paz» o «no os robarán». El regalo que ata y la boda entre castros vecinos son [RECONSTRUCCIÓN] (la reciprocidad del don, por analogía etnográfica, y la exogamia entre comunidades pequeñas; biblia, sociedad y parentesco): el texto lo cuenta como costumbre de la gente, sin cifras.

| Decisión | Frase | Dónde va | Notas |
|---|---|---|---|
| P1790/P1791 | «Les llevasteis {un regalo pequeño \| un buen regalo \| un regalo grande} en {estación}: hasta {la/el} {estación} que viene se lo pensarán antes de robaros.» | `postura` y `robos`, línea del vecino, mientras dura el lazo | El tamaño, el de lo que salió de verdad. Con recelo 0 no se añade nada más |
| P1790 | «Vinieron a comer aquí en {estación}: hasta {la/el} {estación} que viene se lo pensarán todavía más antes de robaros.» | Ídem, con convite | Si hubo regalo y convite en el año, solo la del convite |
| P1790 | «… y se habla de bodas con ellos.» | Coletilla de la anterior | Solo con alguien que podría casarse fuera (`kMay`) |
| P1790 | «El regalo no os ata mientras siga lo de {conflicto}.» / «El convite no os ata mientras siga lo de {conflicto}.» | En lugar del lazo, con conflicto abierto | |
| P1790 | «Este año les costará más robaros.» | Parte, día de la entrega (106), detrás de «lo han recibido bien» | Convite: «Este año les costará más robaros, y se ha hablado de bodas.» (misma condición) |
| P1790 | «Ha pasado un año desde el regalo a {vecino}: ya no os deben nada.» / «Ha pasado un año desde el convite con {vecino}: ya no os deben nada.» | Parte, fin del lazo, bloque 4, sin cortar | |
| P1790 | «Lo del regalo ya no les ata.» | Detrás de «{Vecino} no han devuelto el regalo. Los demás castros lo saben.» (107) | |
| P1790 | «Y eso que les llevasteis un regalo.» / convite: «Y eso que vinieron a comer aquí.» | Coletilla de la línea del robo durante el lazo | Una vez por robo; nunca en el robo de otro vecino |
| P1791 | «un regalo pequeño» · «un buen regalo» · «un regalo grande» | Sondeo y víspera: «Para {vecino} sería {tamaño}.»; salida: «… para {vecino} es {tamaño}.» si baja de escalón | Nunca «mediano» ni «regalo bueno» |
| P1792 | «nada: no le sobra {cosa}» · «nada: van justos» / «nada: van escasos» · «nada: con lo de las demás basta» · «nada: no tiene brazos libres» | Tabla «Lo que pone cada casa» (sondeo, asamblea, salida, vuelta) | {cosa} en plural de masa o de cabezas: «no le sobra cebada», «no le sobran ovejas». Fuera «no se le pide» |
| P1792 | «(cuánto pone de lo que le sobra · cuánto es)» | Cabecera de la tabla | «menos de 5 kg» por debajo del redondeo |
| P1793 (R2) | «Nadie puede poner {una vaca}: no hay de dónde.» | `sondear` y `proponer`, sin poner en cola | Al salir: «No sale lo acordado para {vecino}: nadie podía poner.» (sin «Habrá que avisarles») |
| P1793 (R3) | «Sale porque pesan más las casas a favor.» · «Sale porque las casas que dudan se ponen de tu lado.» · «Se aplaza: las que dudan no se ponen de tu lado.» · «No sale: pesan más las casas en contra.» | Razón de la asamblea, según los pesos | La cuarta, para el caso que faltaba; mismas reglas |
| P1793 (R9) | «A Alto do Castro no se le lleva un regalo: son de los nuestros.» | Respuesta a la 115 a Alto do Castro | Ídem para convite: «A los de Alto do Castro no se les convida: son de los nuestros.» |
| R12 | «No es mucho, pero también cuesta prepararlo.» | Frase de casa en el convite | Sustituye a «llevarlo» solo en el convite |
| P1794 | «Se ha hablado de bodas con {vecino}.» | Parte, 3–7 días tras el convite, bloque 4 | Solo con alguien que pueda casarse fuera |
| P1794 | «Desde el convite se hablaba de ello.» | Coletilla de la boda con ese vecino dentro del año | Va antes de «Ya tenemos parientes allí.» si salen las dos |
| P1798 | «Ya tenemos parientes allí.» | Coletilla de la primera boda con cada vecino | Una vez por vecino |
| P1798 | «Se casó con {persona}, de {vecino}, {este año \| hace N años}.» | Ficha de la nuestra (o el nuestro) que se queda | Con la pareja muerta: «Se casó con {persona}, de {vecino}, que ya murió.» |
| P1795 (B1) | «Se casan {ella}, que lleva su casa, y {él}, de {vecino}: él viene a vivir con ella.» · «Se casan {ella}, de la casa de {cabeza de antes}, y {él}, de {vecino}: él viene a vivir con ellos.» | Parte, bloque 3, la primera | La casa, como era antes de la boda; cada nombre una sola vez |
| P1796 (B4) | «Hoy viene a vivir contigo {persona}, de {vecino}: os casáis.» | Alba con `llevar`, si la llevada se casa y viene la otra | Misma función que la del alba de Una vida |
| P1796 | «Hoy te vas con {vecino}: te has casado allí.» | Noche, si la llevada se va | Si se lleva algo: «Te llevas {una oveja}.» |
| P1796 | «Ya no llevas a {persona}: vive con {vecino}.» | Al día siguiente, como `soltar` | |
| P1797 | (1) «Dicen que una de {A} se casa con uno de {B}.» (2) «Se ha casado uno de {A} con una de {B}: se va a vivir allí.» (3) «Hay boda entre {A} y {B}: una de {A} se va con ellos.» | Noticia entre vecinos, bloque 4; se elige con el día | El sexo, el que dé el núcleo en cada forma (cambiar una/uno según toque). Ninguna describe el rito |

**Vetos:** ninguno. Aviso a Antía: «convite» y «boda» son las palabras de la licencia del castellano (0020 §5); no añadir «banquete nupcial», «esponsales», «dote» ni «arras».
## Arreglos (Antía)

_27-12-2026, rama `claude/qa-regalo-bodas-arreglos`. Solo los fallos de código; R1, R5, R6, R8, R12, B4 y B5 esperan a Roi e Iria. Cada arreglo tiene su caso «se ve» en `sim/tests/guiones/se_ve/`._

| # | Qué se ha hecho | Caso «se ve» |
|---|---|---|
| B3 | «dias» se corta al alba de una boda de tu casa, en Una vida y con `llevar` (`wedding_dawn_cut`, junto a `dawn_death_cut` de P1627): «(Se corta el tiempo: se casa Veroblius y se va a vivir con los del otro lado del río.)». La mañana dice quién viene también con `llevar`, y la noche que no se vive sale con su día en «dias». La casa de antes de la boda cuenta: una boda puede partir la casa (Toutonus quedaba en otra casa el mismo día que Boutius se casaba). | `boda_dias_corta`, `boda_viene_corta` |
| R2 | El sondeo enseña la tabla y dice «Nadie puede poner una vaca: no hay de dónde.»; `proponer` añade «No se lleva a la asamblea.» y no la manda. La misma cuenta que la tabla (`give_out_plan`, `put_total` = 0). | `regalo_nadie` |
| R3 | La razón del resultado sale de la cuenta de la votación (`AssemblySystem::tally`, la que ya usaba P503): «Sale porque las casas que dudan se ponen de tu lado.» cuando las de a favor no pesan más que las de en contra; «Se aplaza: las casas que dudan no se ponen de tu lado.» y «Se aplaza porque las casas que dudan no se deciden.» | `asamblea_razon_pesos` |
| R4 | La víspera hacía el plan con su día y la asamblea con el siguiente: lo justo de cada casa baja un día y Medamus cruzaba la raya (435 565 kcal frente a un margen de 438 813 → 435 407). Ahora el sondeo y la propuesta pasan el día de la votación (`give_out_plan(…, día)`), así que la víspera, la votación y la salida dicen lo mismo. Lo que votó cada casa queda en `HouseVote::gives`. Si al salir pone alguien que no ponía, la línea dice «Los de X ponen algo que el día de la asamblea no les sobraba.» | `regalo_una_cuenta` |
| R7 | Lo que falta es lo que hace falta menos lo que pone cada casa, redondeado como se dice: «unos 50 kg… faltarían unos 30 kg». Cuenta con lo que pone cada casa (la tabla), no con su tope, también en la línea del parte de la votación. | `regalo_cuentas` |
| R9 | «A Alto do Castro no se le lleva un regalo: son de los nuestros.» (y «A los de Alto do Castro no se les convida…» para el convite) [→ IRIA]. | `regalo_ayuda` |
| R10 | La ayuda dice «(con los vecinos; se vota en la asamblea; «ayuda regalo»)»; «ayuda regalo», «regalo» y «convite» solos explican cómo se propone [→ IRIA]. | `regalo_ayuda` |
| R11 | «faltaría una vaca», «faltaría algo de grano». | `regalo_nadie` |
| R13 | En la línea juntada solo van las casas que no dicen nada más (también las que dudan); las que dicen dos cosas las dicen en su línea. | `asamblea_razon_pesos` |
| B1 | La casa se nombra con quien la encabezaba antes de la boda, sin el que llega: «Se casan Acca y Nicer [190], de los de la otra ladera (Xinzo).» | `boda_casa_antes` (unos 3 min en debug) |
| B2 | «Veroblius [76], hombre de 26, vive con los del otro lado del río». Quien se fue por una boda lleva el número si vive alguien con su nombre, en cualquier castro. | `boda_se_fue` |
| B6 | Con `llevar`, «seguir» de noche es «dormir», como en Una vida (P1300). | `boda_noche_seguir` |
| B7 | `bodas` (`--pruebas`): coma decimal y «1 de marzo de 299 a. C.». | `boda_vista` |

**Huellas.** Las de oro no cambian. Cambian las de las partidas con una 115, porque la votación guarda lo que pone cada casa y el plan cambia de día; las demás huellas quedan igual. Lo que pone cada casa se guarda al final del bloque de la asamblea, solo si hay una 115, y las partidas de antes cargan.

**Frases nuevas [→ IRIA]:** «Nadie puede poner {cosa}: no hay de dónde.» / «Nadie puede poner la comida del convite: no hay de dónde.» (+ «No se lleva a la asamblea.»); «Sale porque las casas que dudan se ponen de tu lado.»; «Se aplaza: las casas que dudan no se ponen de tu lado.»; «Se aplaza porque las casas que dudan no se deciden.»; «No sale porque pesan más las casas que están en contra.»; «Los de {casas} ponen algo que el día de la asamblea no les sobraba.»; «se casa {X} con alguien de {grupo}, que viene a vivir con vosotros» y «se casa {X} y se va a vivir con {grupo}» (el corte de «dias»); «A Alto do Castro no se le lleva un regalo: son de los nuestros.» y «A los de Alto do Castro no se les convida: son de los nuestros.»; el texto de «ayuda regalo».

**Queda:** R2 en el núcleo. Si la comida cambia entre la propuesta y la salida, sigue saliendo «nadie podía poner. Habrá que avisarles» (la frase es de Iria). La línea de R4 «ponen algo que…» no tiene caso «se ve»: no he encontrado una partida en que pase.

## Frases de Iria (segunda tanda)

Revisión del 27-12-2026 de las frases [→ IRIA] de «Arreglos (Antía)». Ninguna tiene anacronismos; los cambios son de claridad y concordancia.

| Frase (dónde) | Veredicto | Frase final |
|---|---|---|
| «Nadie puede poner {cosa}: no hay de dónde.» + «No se lleva a la asamblea.» (`outside_text.cpp` 190) | Vale | Igual. |
| «Nadie puede poner la comida del convite: no hay de dónde.» (189) | Vale | Igual. |
| «Sale porque las casas que dudan se ponen de tu lado.» (`text_game.cpp` 2586) | Vale | Igual. |
| «Se aplaza: las casas que dudan no se ponen de tu lado.» (2591) | Vale | Igual (se distingue bien de la siguiente). |
| «Se aplaza porque las casas que dudan no se deciden.» (2592) | Vale | Igual. |
| «No sale porque pesan más las casas que están en contra.» (2595) | Vale | Igual. |
| «Los de {casas} ponen algo que el día de la asamblea no les sobraba.» (`outside_text.cpp` 418, 431) | Vale con cambios | «Los de {casas} ponen también, aunque el día de la asamblea no les sobraba.» («algo» suena a que ponen otra cosa). |
| Corte de «dias»: «se casa {X} con alguien de {grupo}, que viene a vivir con vosotros» (`weddings_text.cpp` 315) | Vale | Igual. Neutra sobre la residencia tras la boda, que es [DEBATIDO]. |
| Corte de «dias»: «se casa {X} y se va a vivir con {grupo}» (321) | Vale | Igual. |
| «A Alto do Castro no se le lleva un regalo: son de los nuestros.» (`outside_text.cpp` 264) | Vale con cambios | «A los de Alto do Castro no se les lleva regalo: son de los nuestros.» (concordancia: el sujeto de «son» es la gente, no el lugar; y queda paralela a la del convite). |
| «A los de Alto do Castro no se les convida: son de los nuestros.» (265) | Vale | Igual. |
| Texto de «ayuda regalo» (`give_out_help`, `outside_text.cpp` 109) | Vale | Igual. Los kilos son convención de la interfaz, no del habla de los personajes. |
| «No sale lo acordado para {vecino}: nadie podía poner. Habrá que avisarles.» (397) | Vale con cambios | «No sale lo acordado para {vecino}: ya no hay de dónde ponerlo. Habrá que avisarles.» («ya» cubre el caso de que la comida cambie entre la asamblea y la salida, y no contradice lo que dijo el sondeo). |

## Arreglos, segunda vuelta (Antía)

_27-12-2026, rama `claude/qa-regalo-bodas-arreglos-2`, con las decisiones de Roi (P1790–P1798) y las frases de Iria (las dos tandas). Cada arreglo tiene su caso «se ve» en `sim/tests/guiones/se_ve/`._

| # | Qué se ha hecho | Caso «se ve» |
|---|---|---|
| P1790, P1794 (R1) | El lazo se ve. En `postura` y en `robos`, mientras dura: «Les llevasteis un regalo pequeño en otoño: hasta el otoño que viene se lo pensarán antes de robaros.» (convite: «Vinieron a comer aquí…» y, solo si alguien de Castrolandín puede casarse fuera, «…, y se habla de bodas con ellos»). Con un conflicto abierto con ellos: «El regalo no os ata mientras siga lo del robo a la casa de Vecius.». En el parte: «Este año les costará más robaros.» al entregar (convite: «…, y se ha hablado de bodas.», con la misma condición), «Ha pasado un año desde el regalo a los de abajo: ya no os deben nada.» al acabar (bloque 4; no sale si se renueva o si no lo devuelven), «Lo del regalo ya no les ata.» tras «no han devuelto el regalo», y «Se ha hablado de bodas con los de abajo.» entre 3 y 7 días tras el convite. La coletilla «Y eso que les llevasteis un regalo.» / «Y eso que vinieron a comer aquí.» va en la reclamación del robo, que es la línea que los nombra, una vez por robo y solo si esa noche el lazo valía (sin otro conflicto abierto con ellos). Nunca «no os robarán». Con `--pruebas`: «lazo x 0,80, quedan 362 días». | `regalo_lazo`, `regalo_convite`, `regalo_robo` |
| P1795 (B1) | `AssemblySystem::head_of` prueba primero la casa sin los hombres que vinieron por una boda con un vecino; si así hay cabeza por 0012 §3, es esa. La línea de la boda, con las frases de Iria: «Se casan Acca, que lleva su casa, y Nicer [190], de los de la otra ladera (Xinzo): él viene a vivir con ella.» (o «de la casa de {cabeza de antes}, …: él viene a vivir con ellos.»). | `boda_casa_antes` (semilla 18: «Casa de Acca» en `gente`) |
| P1797 (B5) | Cada par de vecinos pesa el menor de sus dos `peso_boda`; `boda_entre_vecinos_anio` 0,03 → 0,04. Las tres formas de Iria, elegidas por el día. | `boda_casa_antes` (salen las tres) |
| P1792, P1793 (R5, R6, R2, R3) | La tabla da siempre una cantidad («menos de 5 kg de cebada» por debajo del primer escalón; «algo» ya no es cantidad en la tabla, la salida ni la vuelta), la cabecera «(cuánto pone de lo que le sobra · cuánto es)», el estado de la cosa pedida («ganado para un año malo», «ganado de sobra») y los cuatro «nada: …» de Iria («no le sobra cebada», «no le sobran ovejas», «van justos/escasos», «con lo de las demás basta», «no tiene brazos libres»). «no se le pide» ya no sale. R3 se comprueba en `--e4`. | `regalo_lazo`, `regalo` |
| P1791 (R8) | «un regalo pequeño / un buen regalo / un regalo grande»: «Para los de abajo sería un regalo grande.» en el sondeo y la víspera; «Sale menos de lo acordado: hoy no sobraba tanto; para los de abajo es un regalo pequeño.» si baja de escalón; y en `postura`. El lazo según el tamaño: `robo_regalo_pequeno` 0,8 y `robo_regalo_grande` 0,5 (nuevos en `vecinos.json`, con su gemela en el validador) y `robo_regalo` 0,6 para el bueno; el convite sigue en 0,4. Una sola regla del tamaño: `outside_rules::size`. | `regalo_lazo` |
| P1796 (B4) | Con `llevar`: «Hoy viene a vivir contigo Tridia [153], de los de abajo: os casáis.» al alba; «Hoy te vas con los de abajo: te has casado allí.» (y «Te llevas …») por la noche, y al día siguiente «Ya no llevas a Reburrus [7]: vive con los de abajo.». | `boda_llevar_viene`, `boda_llevar_va` |
| P1798 | La boda de uno de los nuestros es la primera del bloque 3 y nunca se junta (`news_group::kWedding`); «Ya tenemos parientes allí.» en la primera con cada vecino, detrás de «Desde el convite se hablaba de ello.» si la hubo; la ficha de quien se queda: «Se casó con Medama [160], de los de abajo (Meira, «O Castelo»), este año.» (o «…, que ya murió.»). | `regalo_convite`, `boda_casa_antes` |
| R12 | «No es mucho, pero también cuesta prepararlo.» (frase nueva `prepara` en `asamblea.json`, para la casa que solo ayuda a preparar el convite). | `regalo_convite_preparar` |
| Frases de Iria, segunda tanda | «ponen también, aunque el día de la asamblea no les sobraba», «A los de Alto do Castro no se les lleva regalo: son de los nuestros.» y «ya no hay de dónde ponerlo. Habrá que avisarles.». | `regalo_ayuda`, `regalo_nadie` |

**Para las pruebas:** con `--pruebas`, `boda-forzada <persona> <vecino> [viene|va]` casa mañana al alba a esa persona, si puede (no se guarda ni se repite, como `robo-forzado`; la copia de `llevar` también la tiene). Los casos de las bodas ya no dependen de que el sorteo caiga en un día.

**Medidas (release):**
- `galsim_conflict_criteria --bodas --semillas 100 --anios 50 --pares 30 --convite 0`: B1 0 casas encabezadas por el que vino con su mujer viva y brazo; mujeres cabeza 19,6 % (17,5 % sin bodas); B5 1 117 noticias, 0,22 al año, Castrovite 14,7 %, la forma más dicha 34 %; CF18 0,093 al año; CF18b–CF18g, GF2, GF10 y 0093 cumplen. H1.4 con bodas y llegadas da AVISO con 30 pares (28 de 30, Wilson 79–98 %).
- 0093 dio 1 al principio: alguien que vino por una boda acabó en Alto do Castro y volvió como llegada por parentesco (semilla 3007). Ahora las llegadas nunca toman a nadie de una boda (`ArrivalsSystem::set_weddings`) y da 0.
- `galsim_economy_criteria --e4 --semillas 60 --pares 20`: E-M30 −24 % (42/55, igual que antes, porque la tanda «regala» da un regalo grande, 0,5); E-M30-p −16 % (46/55); R3 0 de 1 743 votaciones; AS1, AP1–AP8, E-M31, E-M32, E-M36 y E-M37 cumplen. **E-M30-c no cumple: −27 % (40/55; pide de −28 a −45)**, igual en la base de esta rama sin mis cambios (9e275f6), así que no viene de aquí; en el ADR 0092 daba −30 % (38/54).

**Pruebas:** `ctest` 242 de 242 en `debug` y en `sanitize` (ASan/UBSan); `python3 tools/validar_datos.py`, válidos.

**Huellas.** Las de oro no cambian. Cambian las partidas con bodas (quién encabeza, las bodas entre vecinos con otra probabilidad) y las que tienen un regalo que no es grande (el lazo de 0,5 pasa a 0,8 o 0,6). Ninguna partida guardada cambia de formato.

**Queda:** con ganado, una casa puede salir «ganado de sobra · nada: no le sobran cerdos» (el estado y lo que puede dar de esa especie se cuentan distinto: por cabezas enteras sobre la raya J). No lo he visto con ovejas ni con grano, que es lo que pide el criterio.

## Remate (Antía, 27-12-2026)

**1. P1800: E-M30-c y E-M30-p con Wilson.** En `galsim_economy_criteria --e4` (`e4.cpp`, `thefts_change` y `judge_change`) los robos de las dos tandas («convida» o «pequeño» frente a «nunca») se toman como binomial: el intervalo de Wilson al 95 % de la parte de la primera da el del cambio. Cumple dentro de la raya, AVISO si el intervalo la toca, NO CUMPLE solo si queda fuera entero. «Los demás» (± 10) se juzgan igual, y «menos que E-M30» de E-M30-p da AVISO si no se cumple pero los dos intervalos se tocan. Con `--semillas 60` (169 s):
- E-M30-c: 40 frente a 55, −27 % (de −28 a −45; Wilson −51 a +9 %) → **AVISO**; los demás, +2 % (Wilson −11 a +16 %).
- E-M30-p: 46 frente a 55, −16 % (de −5 a −30; Wilson −43 a +23 %), y E-M30 es −24 % → **cumple**.
- E-M30: 42 frente a 55, −24 % → cumple. Con 20 × 10, los tres dan AVISO por muestra corta, como antes.

**2. «ganado de sobra · nada: no le sobran cerdos».** El estado ya era el de la especie pedida. La contradicción venía de que el estado mira las cabezas con fracción frente a la raya S y lo que puede dar cuenta solo las cabezas enteras sobre la raya M (`spare_heads`). Con el grano pasa lo mismo: el estado es el de toda la comida y lo que puede dar es el de ese cultivo. No he cambiado ninguna cuenta (ninguna huella se mueve): la razón de un «nada» tiene ahora una sola definición, `outside_rules::nothing_why` (`outside.hpp`), que usan la tabla del texto y el criterio. Con «de sobra» ya no dice nunca «no le sobra …», sino:
- [→ IRIA] «nada: le sobra menos de un cerdo» (una vaca, una oveja, una cabra), con ganado;
- [→ IRIA] «nada: le sobra comida, pero no mijo» (cebada, escanda, panizo, habas, grano), con el grano y el convite.

**Iria (27-12):** las dos valen tal cual, también con sus variantes (vaca, oveja, cabra; cebada, escanda, panizo, habas, grano): sin anacronismos, claras y concordadas. Nada que aplicar.

**Comprobación.** RT1 en `--e4`: cada víspera de otoño de «nunca» se sondea la tabla con cada grano y cada especie (de solo lectura). Con 60 × 10: 142 828 filas, 45 152 «nada», **0** «de sobra» con «no le sobra …» y 1 124 con la frase nueva (antes del arreglo, 364 de 44 772 con 20 × 10; de ellas, 340 de ganado). Caso «se ve» `regalo_cerdo` (semilla 7, víspera de otoño del año 1, un cerdo a los de abajo): «Triteus · ganado de sobra · nada: le sobra menos de un cerdo».
