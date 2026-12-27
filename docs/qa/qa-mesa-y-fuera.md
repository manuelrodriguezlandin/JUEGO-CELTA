# QA · la mesa del trueque, «cambiar», la gente de fuera y las Novedades juntadas

_Uxía (QA), 26-12-2026. `galsim_texto` de `claude/vigilant-euler-9wrezh` + `claude/economia-e3c-2` (unión en `claude/uxia-qa-mesa-fuera`; un conflicto solo de comentario en `test_text_lead.cpp`, juntado), compilado en `build/uxia`. Sin `--pruebas` salvo donde se dice. Partidas: Una vida con la semilla 5 (Vecius, Aetura y Corollea) y la 19 (Praenia); El común con las semillas 19 y 42; y 30 partidas largas de El común (semillas 1–30, `guiones-mesa-fuera/comun_largo_100.txt`: 100 «seguir», unos 16–20 años cada una) para las llegadas y los años malos._

**Resumen.** La mesa se entiende a la primera y tiene gracia: «¿Todo eso por una oveja? Eso no se le pide a un vecino.» y «Lo dejamos aquí.» le dan voz a la otra casa. Pero tiene dos fallos que cuestan ganado. `aceptar` cierra una contraoferta vieja después de que esa casa haya dicho «Lo dejamos aquí». Y una casa da una oveja por una vaca, cuando el castro suele pagar cinco o seis. La gente de fuera funciona: en 30 partidas han llegado unas 45 personas o familias. La víspera con la propuesta 116 y sus razones está muy bien, y la vuelta por hambre sale. Lo grave está en el día que llegan: si vives ese día como alguien de la casa que los acoge (Una vida, o `llevar` en El común), son «Sin nombre [153]». Las Novedades juntadas se leen bien. Solo falla la lista de casas cuando una lleva «el de …».

## Fallos

| # | Grav. | Qué pasa | Cómo verlo | Lo que esperaba | A quién |
|---|---|---|---|---|---|
| F1 | **crítico** | **«Sin nombre» el día que llega alguien.** En la casa que acoge, el día de la llegada, la copia del día vivido tiene a los recién llegados sin nombre. Sale «(Se corta el tiempo: Sin nombre [153] viene a hablarte.)», «Estás en casa, con Corollea (Descansar), Sin nombre [153] (Hilar y tejer), Sin nombre [154] (Descansar)», «Se te acerca Sin nombre [153]: «¿Me echas una mano con hilar y tejer?»» y, en `casa`, «Corollea (3 años): en casa, con Sin nombre [153].». Pasa en Una vida y en El común con `llevar`. Los días siguientes ya tienen nombre | `--seed 19 --modo vida --guion guiones-mesa-fuera/vida_sin_nombre.txt` (1-VI-300); `--seed 19 --guion guiones-mesa-fuera/comun_llevar_sin_nombre.txt` | Que la copia nombre a quien llega igual que el mundo (Aetura [152], Tridia, Louessa) | Antía |
| M1 | **crítico** | **`aceptar` cierra una contraoferta superada.** Burnus contraoferta («Por una oveja, una vaca; menos no.»). Después le ofrezco otras tres cosas y cierra con «Cebada no nos sobra. Lo dejamos aquí.». Aun así, `aceptar` da «Burnus: «Hecho. Mañana os llevamos la oveja.»», y Vecius da una vaca por una oveja. Lo mismo pasa si entre medias hablo con otra casa: Mearus contesta «Ovejas no nos sobran.» y el `aceptar` va a Burnus sin decir su nombre | `--seed 5 --modo vida --guion guiones-mesa-fuera/mesa_contraoferta_vieja.txt` | Que una vuelta nueva con la misma casa anule su contraoferta anterior, y que tras «Lo dejamos aquí» no quede nada que aceptar. Con una sola contraoferta viva de otra casa, que `aceptar` diga de quién es | Antía |
| M2 | media | **Una oveja por una vaca.** Ofrezco a Burnus una vaca por tres ovejas, luego por dos y luego tanteo: la respuesta es siempre una oveja. La mesa dice que, para ellos, una vaca vale «unos 28–60 días de su comida» y una oveja «unos 5–12». En El común, `trueque` da la vaca por «unos 100–120 kg de escanda» y la oveja por «unos 20», y en las Novedades de 30 partidas las vacas van por 60–100 kg de grano. Sospecho que lo que Burnus puede dar por encima de su suelo (una oveja) se presenta como su precio | `--seed 5 --modo vida --guion guiones-mesa-fuera/mesa_vaca_por_oveja.txt` | Si no pueden dar más, que lo digan («Más de una oveja no podemos darte.») y no lo ofrezcan como punto medio. O que añadan una segunda cosa, como dice §17.7 («Si añadís…») | Antía; el criterio, Roi |
| M3 | media | **La contraoferta de la 912 se lee al revés.** «Por una oveja, una vaca; menos no.» parece que piden una vaca por una oveja. La del tanteo, con el mismo trato, está bien: «Por una vaca, una oveja; más no.» | el mismo guion | El orden de la 915 también en la 912: «Por una vaca, una oveja; más no podemos.» | Iria (frase) → Antía |
| M4 | media | **La mesa remite a `trueque`, que en Una vida no existe.** El pie de la mesa dice «Lo que se suele dar en el castro: «trueque».», y `trueque` da «No entiendo «trueque» en el modo persona.». §17.7 dice que lo que se suele dar se ve igual que en El común | `--seed 5 --modo vida --guion guiones-mesa-fuera/mesa_dia0_y_trueque.txt` | `trueque` también en Una vida (solo lectura), o quitar la referencia | Antía |
| M5 | media | **Quien no encabeza no sabe qué ha pasado.** Con Corollea (13 años, casa de Alluquius), `ofrecer Camalus 1 oveja por 30 cebada` da «No puede ser: no estuvieron de acuerdo.». ¿Quiénes? Después, `aceptar` da «Eso lo decide Alluquius.». §17.7 dice «se lo dices a {cabeza}» y ella lo ofrece si a su casa le conviene | `--seed 5 --modo vida --guion guiones-mesa-fuera/mesa_no_encabeza.txt` | «Se lo dices a Alluquius: «Eso no nos conviene.»», o si lo lleva, la respuesta de Camalus | Antía (frase de Iria) |
| M6 | media | **Kilos, cestos y cargas sin equivalencia.** La mesa da lo tuyo en kilos («unos 100 kg de cebada»), la columna dice «(de cada uno o cada cesto)» y las respuestas hablan de «cesto y medio» y de «más de nueve cargas» (por 500 kg). Nunca se dice cuánto es un cesto. Además, las cinco filas de grano dan siempre el mismo valor («unos 3–7 días de su comida»), así que la columna no ayuda a elegir grano | cualquier `mesa <casa>` (semilla 5) | Una línea al pie: «un cesto, unos 10 kg; una carga, unos 30». Y en la columna, por 10 kg o por cesto, dicho una vez | Antía (palabras de Iria) |
| C1 | media | **`cambiar` con el mismo par al revés.** `cambiar Deocena Burnus …` y después `cambiar Burnus Deocena …` el mismo día: el texto acepta las dos («Mañana se lo propones…»), pero al día siguiente sale «orden 2 («Proponer a una casa que cambie con otra»): rechazada; hoy no es posible.». El aviso «Esta semana ya les propusiste un trato a esas dos casas.» solo salta con el mismo orden | `--seed 42 --guion guiones-mesa-fuera/cambiar_par_inverso.txt` | El mismo aviso al escribir, sea cual sea el orden del par (P686) | Antía |
| F2 | media | **Quien «no puede volver» vuelve.** «Ha llegado Arquius, de abajo (Meira, «O Castelo»). Cuentan que ha roto con los suyos y no puede volver.» No le dan sitio, y al día siguiente: «Arquius se va abajo. Aquí no le han dado sitio.». Lo mismo con Clutamus (semilla 12), Meiduena «se va al paso» (semilla 23) y Viriatus «se va al castro viejo» (semilla 22). Desde Alto do Castro se mueve de verdad (`move_person` de vuelta) | `--seed 5 --guion guiones-mesa-fuera/llegada_pleito_vuelve.txt` (23-IX-294) | La variante de §15.1 «{quien} se va. Aquí no le han dado sitio.» para el pleito. Desde Alto do Castro, decidir adónde va (¿sale de la partida?) | Antía; regla, Roi; frase, Iria |
| F3 | media | **Nombres repetidos sin número.** Con Aetura [83] viva en el castro: «Tridia. Vino … con su madre, Aetura.», «La asamblea le da sitio a Aetura.», «Darle sitio a Aetura y los suyos». En la semilla 24: «Ha llegado Mantia, del castro viejo, con su marido, Medamus, y sus hijos. … Duerme en la casa de Medamus» (la casa es de Medamus [16], otro) | `--seed 19 --guion sim/tests/guiones/llegada.txt`; semilla 24 de `comun_largo_100.txt` (1-IV-282) | `name_of` en las líneas de la llegada, la asamblea y `llegadas` | Antía |
| F4 | media | **«La casa de Toutonus les da para pasar hasta la siega.» suelta.** Sale sola en Novedades, sin decir a quién: es la ayuda a Triteus y Deocena, a quienes la asamblea acaba de dar sitio. Va lejos de la línea de la asamblea y no los nombra. Sale en 8 partidas de 30 | `--seed 22 --guion guiones-mesa-fuera/llegada_les_da.txt` (21-XII-294) | Nombrarlos: «La casa de Toutonus les da a Triteus y los suyos para pasar hasta la siega.», o ponerla bajo «La asamblea le da sitio…» | Antía (frase de Iria) |
| N1 | media | **La lista de casas con «el de …» no se entiende.** «A las casas de Vecius, el de Reburrus y Camala no les llega la simiente de habas» son dos casas, pero se lee como tres. En la cabecera pasa lo mismo: «2 casas en escasez (Vecius, el de Reburrus y Arquius)». Y sin la coma de cierre: «la casa de Aucalus, el de Burnus pidió grano a sus parientes…», «da una oveja a la de Camalus, el mayor a cambio de…» | `--seed 8 --guion guiones-mesa-fuera/novedades_el_de.txt` (julio-agosto de 287 y 286) | En una lista, el número entre corchetes, como en la tabla («Vecius [12] y Camala»). Si no, la coma de cierre («…, el de Burnus, pidió…») | Antía (palabras de Iria) |
| F5 | media (pendiente, GF-e) | **En Una vida te meten tres personas en casa sin una palabra.** Praenia (semilla 19) pasa del 31 de mayo al 25 de junio con «Estás en casa, con Corollea, Louessa». Nadie dice quién es Louessa, la madre no se acerca a pedirle que hable por ella, y la comida de su casa baja de «para unos meses» a «para unas semanas». Ya sé que GF-e no está hecho, pero hoy la llegada está encendida en Una vida y se nota el hueco | `--seed 19 --modo vida`, `llevar Praenia`, `dias 60`, `dias 10`, `seguir` ×4, `dias 25` | Mientras falte GF-e, al menos una línea al alba («Esta noche duermen en tu casa Aetura y sus hijos, que vienen de la otra ladera.») | Antía; Roi decide si va antes de GF-e |
| M7 | baja | **El día 0 de Una vida**, `mesa` da «La mesa es de «Una vida»: avanza un día si aún no se lleva la comida de las casas.». Mezcla dos mensajes, y ya estás en Una vida. En El común, `mesa` da lo mismo | `mesa_dia0_y_trueque.txt` (primeras órdenes) | «La mesa se abre mañana: hoy aún no se lleva la comida de cada casa.»; en El común, «La mesa es de «Una vida».» | Antía |
| M8 | baja | **La oferta sin respuesta se pierde en silencio.** Si a «Se te acerca Burnus: «¿Nos daríais cesto y medio de escanda por una oveja?»» contestas con `seguir`, ya no se puede responder y nadie dice nada | `--seed 5 --modo vida --guion guiones-mesa-fuera/mesa_oferta_sin_respuesta.txt` | Una línea esa noche: «Burnus se fue sin respuesta; probarán con otra casa.» | Antía (frase de Iria) |
| C2 | baja | **Líneas de orden sin nombre en Novedades.** «orden 1 («tipo 940»): aplicada.» (la 940 no tiene nombre) y, con `cambiar`, «orden 1 («Proponer a una casa que cambie con otra»): aplicada.» al lado de la línea del resultado, que ya lo dice | `sim/tests/guiones/llegada.txt` (semilla 19, parte del 21-IX); `cambiar_par_inverso.txt` | Nombre de la 940 y, para la 910, solo la línea del resultado | Antía |
| C3 | baja | `cambiar Deocena Burnus ovejas por 99999 cebada` da «Cuánto recibe: los kilos de grano o las cabezas, desde 1.»: el fallo es que es demasiado | `cambiar_par_inverso.txt` | «Es más de lo que tiene la casa de Burnus.» | Antía |
| C4 | baja | **La flecha de `trueque` dice «igual» cuando el jugador vio otra cifra.** El día 1 la vaca va por «unos 100 kg de escanda»; el día 24, por «unos 120 kg», y sale «igual». Es frente al día de trueque anterior, no frente a lo que vi | `--seed 42`: `dia`, `trueque`, `semana 4`, `trueque` | Pequeño; quizá «igual» solo si la cifra dicha tampoco cambia | Antía |
| F6 | baja | **`llegadas` antes de la asamblea** pone a Aetura bajo «De fuera:» con «La acogió la casa de Clutamus.», cuando aún no se ha votado (arriba está «Esperan la asamblea») | `sim/tests/guiones/llegada.txt`, el primer `llegadas` | Solo bajo «Esperan…» hasta que se vote, o «Duerme en la casa de Clutamus» | Antía |
| F7 | baja | **«con sus dos hijos», y en «De fuera» solo sale uno** (Tridia, 9 años). Louessa, de 6, ya es «de aquí» por la edad, pero nada lo dice, y su ficha no cuenta de dónde vino | `llegada.txt` | En `llegadas`: «Louessa, que llegó pequeña, ya es de aquí.» | Antía (frase de Iria) |
| N2 | baja | **«Tres casas cambian ganado por grano.»** no dice cuáles (22 veces en 30 partidas). En `trueque` sí salen | las partidas largas | «…: las casas de A, B y C.», como las demás juntadas | Antía |

**Cuenta:** 2 críticos, 11 medios (uno pendiente de GF-e), 8 bajos.

## Lo que he medido

| Medida | Resultado |
|---|---|
| Llegadas en 30 partidas de unos 16–20 años (El común sin tocar nada) | Unas 45 peticiones distintas, entre 0 y 4 por partida; 9 partidas sin ninguna. Unas 0,08 al año, por debajo del GF1 de Roi (0,122 en 40 × 50): mis partidas son más cortas y no las cuento de forma exacta |
| «Busca dónde quedarse» (sin causa) | 20 de 45: casi la mitad. Las demás, «Les robaron el ganado…» (13), «Allí pasan hambre» (9), «ha roto con los suyos» (6) |
| La asamblea dice que no | 7 veces; todas «Aquí no le han dado sitio» (4 de ellas con F2) |
| Vuelta por hambre | 2 («Alluquius vuelve abajo. Dicen que allí ya hay comida.», semilla 2; Cloutia, semilla 20) |
| «Se va antes de la asamblea» o «pasa a otra casa» (H5) | 0 veces |
| Juntadas de P1643 | «pidieron grano a sus parientes y nadie les dio» 18 veces; «buscaron quien les diera grano…» una; «están en escasez y no les llega…» ninguna (nunca hubo tres casas a la vez). Ningún parte con tres casas o más sin juntar (lo he contado con un guion de Python, sin subir) |
| « (dos veces)» | Sale bien: «la casa de Vereus pidió grano a sus parientes y nadie le dio (dos veces).» |
| Cuelgues o errores | Ninguno en 30 partidas largas ni en los guiones de la mesa |

## Impresiones de jugadora

**La mesa.** Se entiende enseguida. `mesa Camalus` con «aguantan 3 vueltas esta semana» dice lo importante en la cabecera, y las respuestas tienen carácter: «Ovejas tenemos.», «Mijo no nos sobra.», «Hecho. Mañana os llevamos la cebada.». Cuando el tanteo dice «es lo último, y vale solo para hoy», me tienta aceptar, que es justo lo que debe pasar. Lo que no funciona:
- **Se juega a ciegas.** La mesa enseña lo mío y cuánto vale para ellos, pero no lo que ellos tienen de sobra. Con Burnus gasté tres de sus cuatro vueltas en tres «no nos sobra» (mijo, escanda, cebada). Cada «no le interesa» quita una vuelta, así que preguntar castiga. Con Vecius, en cuatro intentos, no di con nada que le sobrase a Burnus salvo ovejas.
- **Los números no se tocan con las palabras** (M6): pido «30 cebada», me lo dice como «una carga» y me contestan «cesto y medio». Al final no sé si he ganado o perdido.
- **¿Aburre o engancha?** Engancha las tres primeras veces. Las ofertas que vienen a tu casa (Burnus el 15-XI, Camalus ocho semanas después) son buenos momentos: alguien se acerca con su necesidad («Nos falta grano hasta la siega.»). Con la espera de 56 días hay pocas, y está bien que sean pocas.

**`cambiar` en El común.** Hace lo que dice, y la ofensa contada en `trueque` («le pareció poco lo que le daba la de Medamus, y se ofendió contigo») se entiende. Pero desde El común no sé qué le sobra a cada casa sin abrir nueve fichas de la despensa. Elegir el par es adivinar.

**La gente de fuera.** **Sí es un acontecimiento**, sobre todo en la víspera. La tabla con «Lo tiene en su casa y responde por ellos», «Trae un pleito detrás» o «Vienen con hambre y son de los nuestros» es lo mejor de esta entrega: entiendo por qué vota cada casa. «Ha llegado Deocena, del castro viejo, con toda su casa, 6 personas. Les robaron el ganado…» da que pensar. Tres cosas le restan:
- **El día que llegan no corta el tiempo** (es lo decidido, P1530). Con `seguir` lo veo en la víspera, junto a todo lo demás, y casi siempre a la vez que la línea de la asamblea.
- **«Busca dónde quedarse» es casi la mitad**, y es la más sosa.
- **Lo que viene después apenas se ve.** En la semilla 19, la casa de Clutamus acoge a tres. El 31-VII ya «se acaba a finales de noviembre», y nada lo une a la llegada. Bonita la de «la casa de Acca ayuda con comida a la de Meiduena, que se había quedado sin nada» (semilla 25): ahí sí se ve la historia.

**Las Novedades juntadas.** En un año malo se leen bien. «del 24 al 31 de julio de 296 a. C.: pidieron grano a sus parientes y nadie les dio: las casas de Camalus, Aucalus y Adronus.» quita mucho ruido, y la línea suelta con coletilla («…: «prestar Aucalus Adronus».») sigue saliendo aparte, que es lo útil. Lo que echo en falta: en la juntada no sé si alguna de esas casas pasará hambre ni qué puedo hacer. Aquí, además, Aucalus pidió grano y una línea después es la que puede prestar a Adronus. Se entiende al mirar las fechas (pidió antes de la siega), pero el rango «del 24 al 31» lo esconde.

## Ideas (no son fallos)

- **Mesa:** una línea «Dicen que les sobra: ovejas y cabras; les falta: cebada» de oídas y en horquilla, como lo que se oye en `sabes` de §17.7. Saber de oídas lo que le sobra a otra casa es justo de su tiempo. Para Roi.
- **Mesa:** que un «no nos sobra» del tanteo no gaste vuelta. Tantear se presenta como la forma de saber sin ofender, y sale caro. Para Roi.
- **`cambiar`:** en `trueque`, una línea por casa con lo que le sobra y lo que le falta («Burnus: le sobran ovejas; le falta mijo»). Para Roi.
- **Llegada:** en la ficha de la casa que acoge, una línea «Come con ellos: Aetura y sus dos hijos» mientras sean de fuera, para unir la llegada con la despensa. Para Roi e Iria.
- **Juntadas:** en «pidieron grano… nadie les dio», la coletilla de una sola orden posible si la hay para alguna, aunque sea solo para la peor.
- **Fuera de esta QA:** la misma charla dos días seguidos y por dos personas distintas («Otra vez mojados hasta los huesos.», Aetura el 15-XI y Condisa el 16-XI; «Llueve y llueve…», el 5 y el 6-XI), semilla 5, Una vida, `mesa.txt`.

## Comprobado que cumple lo pedido (ADR 0083 E3c, ADR 0091, P1643)

- **Mesa (§17.7):** las cuatro respuestas, la paciencia por casa y semana (3 o 4, y el «Lo dejamos aquí»), la ofensa que gasta dos vueltas, el tanteo, «vale solo para hoy», la oferta a tu casa con 914 y la espera de 56 días. Sí, salvo M1–M6.
- **910 (§17.6):** los «no» seguros al escribir, la ofensa, uno por par y semana. Sí, salvo C1.
- **Gente de fuera (§7.1, §15.1):** la línea del bloque 2 con su orden, la 116 en la víspera con sus razones, «(de fuera)» en `gente`, la ficha («Vino de la otra ladera (Xinzo) en primavera del año 1. Buscaba dónde quedarse. La acogió la casa de Clutamus.»), «con su madre», la marcha y la vuelta. Sí, salvo F2–F4 y F6–F7. GF-e (Una vida) sigue pendiente (F1 y F5).
- **P1643:** juntadas desde tres casas, «(dos veces)» y la coletilla aparte. Sí, salvo N1.

## Frases de Iria (26-12)

Sin veto: nada de esto toca la historia salvo M6 (las medidas). Todas en el registro sobrio de la guía de habla.

| Fallo | Frase | Dónde va | Notas |
|---|---|---|---|
| M3 | «Por {lo tuyo}, {lo suyo}; más no.» → «Por una vaca, una oveja; más no.» | Contraoferta de la 912, como la de la 915 | Primero lo que das tú, después lo que dan ellos. Una sola plantilla para la 912 y la 915 |
| M5 (no conviene) | «{cabeza}: «Eso a la casa no le conviene. Déjalo.»» | Una vida, `ofrecer`/`tantear` de quien no encabeza, si a su casa no le conviene | Sustituye a «No puede ser: no estuvieron de acuerdo.» |
| M5 (lo lleva) | «Se lo dices a {cabeza}, y {cabeza} lo lleva a la casa de {B}.» y, debajo, la respuesta de {B} como siempre | Lo mismo, si le conviene | |
| M5 (`aceptar`) | «Cerrar el trato le toca a {cabeza}; ya se lo has dicho.» / sin nada que cerrar: «Cerrar un trato le toca a {cabeza}.» | `aceptar`/`rechazar` de quien no encabeza | Sustituye a «Eso lo decide Alluquius.» |
| M6 | «(Un cesto son unos 10 kg; una carga, unos 30.)» | Pie de la mesa, una vez, debajo de la columna «(de cada uno o cada cesto)» | Cesto y carga son medidas [RECONSTRUCCIÓN] (no hay unidades castreñas documentadas); por eso «unos». Cifras dentro de mi tabla (8–12 y 23–37 kg) |
| F2 (sin destino) | «{quien} se va. Aquí no le han dado sitio, y con los suyos no puede volver.» | Novedades, el día siguiente al «no», para quien «no puede volver» | Sin «a {sitio}» |
| F2 (con destino) | «{quien} se va {a_donde}, a ver si allí le dan sitio. Aquí no se lo han dado.» | Lo mismo, si Roi le da destino | {a_donde} nunca su castro de origen |
| F4 (1) | «La casa de {A} les da a {quienes} para pasar hasta la siega.» | Bloque 3, debajo de «La asamblea le da sitio…» | {quienes}: pareja «Triteus y Deocena»; con hijos «Triteus y los suyos» |
| F4 (2) | «La casa de {A} les da a {quienes} lo que puede; no les llega para la siega.» | Igual | |
| F4 (3) | «La casa de {A} no puede darles nada más a {quienes}: empiezan con lo que les queda de lo que traían.» | Igual | |
| F4 (4) | «La casa de {A} no puede darles nada a {quienes}: empiezan sin nada.» | Igual | |
| F4 (5, simiente) | «… y la simiente para su primer campo.» (añadido al final de la 1 o la 2, quitando el punto) | Si el suceso 165 lleva simiente | Solo si Antía lo distingue; si no, se omite |
| M8 | «{quien} se fue sin respuesta; probarán con otra casa.» → «Burnus se fue sin respuesta; probarán con otra casa.» | La noche de Una vida, si la oferta se cerró sin contestar | |
| F7 | «{nombre}, que llegó pequeña (pequeño), ya es de aquí.» | `llegadas`, bajo «De fuera:», el año en que pasa la edad; y en su ficha: «Llegó pequeña con {su madre / su padre / los suyos}, de {sitio}.» | |
| N1 (regla) | Quien lleva «el de …» va el último y con «de» repetido: «las casas de Camala y de Vecius, el de Reburrus». Con dos o más así, punto y coma: «las casas de Vecius, el de Reburrus; y de Aucalus, el de Burnus» | Toda lista de casas (Novedades juntadas, cabecera) | Sin números entre corchetes fuera de `--pruebas` (QA 0082) |
| N1 (cabecera) | «2 casas en escasez (Arquius y Vecius, el de Reburrus)» | Cabecera | |
| N1 (coma) | «la casa de Aucalus, el de Burnus, pidió grano a sus parientes…»; «da una oveja a la de Vecius, el de Reburrus, por …» | Toda frase con el inciso en medio | El inciso se cierra siempre con coma |
| Revisión M7 | «La mesa se abre mañana: hoy aún no se sabe lo que tiene cada casa.» | `mesa` el día 0 | «no se lleva la comida» se lee como «llevar» (acarrear); cambiada |
| Revisión C3 | «Es más de lo que tiene la casa de {B}.»; con cabezas: «Son más cabezas de las que tiene la casa de {B}.» | `cambiar` por encima de lo que hay | La de kilos, buena tal cual |

## Frases de Iria (26-12, segunda tanda: P1680–P1688)

Sin veto. Todas en el registro sobrio de la guía de habla; tratamiento «os» como en el resto de la mesa (la otra casa habla a tu casa).

| Decisión | Frase | Dónde va | Notas |
|---|---|---|---|
| P1680 (con segunda cosa) | «{lo suyo} y {la segunda}; más no podemos.» → «Una oveja y unos 40 kg de cebada; más no podemos.» | Contraoferta de la 912, 915 y 914 cuando no llega | Kilos siempre con «unos» (redondeo de la despensa) |
| P1680 (solo el tope) | «Más de {lo suyo} no podemos daros.» → «Más de una oveja no podemos daros.» | Lo mismo, sin segunda cosa | «daros», no «darte»: habla la casa a la casa. Nunca se dice como precio |
| P1684 (de oídas) | «Se dice que les sobran {a}, y que les falta {b}.»; con un solo lado: «Se dice que les sobran {a}.» / «Se dice que les falta {b}.» | Bajo la cabecera de `mesa <casa>` | Concordancia: «les sobra cebada», «les sobran ovejas y cabras»; «les falta» con singular, «les faltan» con plural. Lista con «y» entre las dos |
| P1684 (nada) | «De esa casa no se dice nada: ni que les sobre ni que les falte.» | Lo mismo, si nada sobra ni falta; antes del primer día de trueque: «De esa casa aún no se dice nada.» | |
| P1685 | «Ya os hemos dicho lo que tenemos.» | Tercer tanteo del día a la misma casa | Buena tal cual |
| P1681 | «{quien} se va lejos con los suyos. Aquí no le han dado sitio, y a su castro no puede volver.» (solo: «{quien} se va lejos. Aquí…») | Novedades, el día siguiente al «no» o al irse antes | Sustituye a F2 «sin destino» para la causa pleito. Sin nombrar destino |
| P1682 (alba) | «Esta noche duermen en tu casa {Aetura} y sus hijos, que vienen de {la otra ladera}. {Allí pasan hambre.}» | Alba de Una vida, primer día | La de Roi, buena. Causas en presente: «Allí pasan hambre.» / «Han roto con los suyos.» / «Se quedaron sin nada.» / sin causa, nada |
| P1682 (asamblea) | «La asamblea les da sitio: se quedan en tu casa.» / «La asamblea no les da sitio: mañana se van.» | Noche de la asamblea, si son de tu casa | Buenas tal cual |
| P1687 | «Come con ellos: {Aetura y sus dos hijos} (de fuera, desde {la primavera}).» | Ficha de la casa que acoge (`despensa <casa>`, `gente`) | Buena. Desde el año siguiente: «(de fuera, desde la primavera pasada)» |
| P1688 (1) | Ella: «Se quedó viuda y allí no tiene casa.»; él: «Se quedó viudo y allí ya no tiene casa propia.» | «Busca dónde quedarse» con motivo; ficha en pasado: «Llegó viuda: allí no tenía casa.» | [RECONSTRUCCIÓN]: que la viuda pierda su sitio supone residencia en la casa del marido; no hay dato castreño directo (analogía etnográfica y de la Hispania céltica, con la discutida matrilocalidad que lee Estrabón III 4,18 en el norte). Por eso no se dice por qué no tiene casa |
| P1688 (2) | Él: «Son muchos hermanos y allí no hay tierra para todos.»; ella: «Son muchas hermanas y allí no hay sitio para todas.» | Lo mismo; ficha: «Eran muchos hermanos y allí no había tierra para todos.» | [RECONSTRUCCIÓN] por analogía con sociedades campesinas con tierra escasa; «tierra» solo para hombres para no afirmar una herencia de la tierra por línea femenina o masculina que no consta |
| P1688 (3) | «Ya no le queda nadie allí.» | Lo mismo; ficha: «Allí ya no le quedaba nadie.» | 25 años es edad adulta de sobra con la demografía de la biblia (esperanza al nacer baja, adultez ~15–20): plausible [RECONSTRUCCIÓN] |
| P1686 | Cabecera «LO QUE SE DICE DE CADA CASA» y, por casa, «{casa}: les sobran {a}; les falta {b}.» o «{casa}: no se dice nada.» | `trueque`, El común y Una vida | Mismas palabras de estado que P1684; nada nuevo |
## Arreglos (Antía, 26-12)

Rama `claude/qa-mesa-fuera-arreglos` (sobre `claude/vigilant-euler-9wrezh` + esta QA + `claude/iria-frases-31`). Solo los fallos de código; M2, M3, M5, M6, F2, F4, F5, M8, F7, N1 y C4 quedan para la segunda vuelta. Cada arreglo tiene su caso «se ve» en `sim/tests/guiones/se_ve/`.

| # | Arreglo | Caso «se ve» |
|---|---|---|
| F1 | Quien llega al alba del día vivido solo existe aún en la copia: el mundo lo nombra al dar ese día. `TextGame::name_of` y `plain_name` toman el nombre de la copia (su `NamingSystem`, con la misma partida y las mismas órdenes, nombra igual que lo hará el mundo) y, para el número de repetido, la gente y las casas de la copia. Ya no sale «Sin nombre» en Una vida ni con `llevar`. | `llegada_copia_vida`, `llegada_copia_llevar` |
| M1 | En el núcleo (`FoodSystem::trade_order`): cada vuelta nueva (912 o 915) con una casa borra su contraoferta de hoy antes de contestar; si esa vuelta trae otra, se vuelve a poner. Tras «Lo dejamos aquí» no queda nada que aceptar («Hoy nadie te ha hecho una contraoferta.»). Las contraofertas son derivadas del día: ni partida ni huella cambian. Si la última vuelta fue con otra casa, `aceptar` dice «Le dices a {casa}: «Trato hecho.»» [→ IRIA]. | `mesa_superada`, `mesa_otra_casa` |
| M4 | `trueque` funciona en Una vida, solo de lectura (la misma pantalla que en El común), y sale en la ayuda del modo persona («lo que se suele dar en el castro» [→ IRIA]). | `mesa_trueque_vida` |
| M7 | `mesa` en Una vida antes de que se lleve la comida: «La mesa se abre mañana: hoy aún no se lleva la comida de cada casa.»; en El común: «La mesa es de «Una vida».» [→ IRIA]. | `mesa_trueque_vida`, `cambiar_al_reves` |
| C1 | `cambiar` mira también las 910 de mañana ya dadas: el mismo par, en cualquier orden, da «Esta semana ya les propusiste un trato a esas dos casas.» al escribir (P686). | `cambiar_al_reves` |
| C2 | La 940 se llama «Hablar en la asamblea por quien llega» (la 941, «Que otra casa acoja a quien llega»; la 942, «Tu palabra sobre quien llega») [→ IRIA]. La 910 aplicada no da «orden N (…): aplicada.»: basta la línea de su resultado. | `llegada_nombres`, `cambiar_al_reves` |
| C3 | Con más de lo que se puede escribir, o más de lo que tiene la casa B: «Es más de lo que tiene la casa de {B}.» [→ IRIA]. | `cambiar_al_reves` |
| F3 | Las líneas de la llegada, la 116 (víspera y asamblea), `llegadas`, la ficha y la orden 940 usan `name_of` (número si otro vivo del castro se llama igual). Cambian `texto_llegada` y `se_ve/llegada.esperado`: Aetura [152] y Clutamus [70] llevan ahora su número, porque viven otra Aetura y otro Clutamus. | `llegada_nombres` |
| F6 | `llegadas` no pone bajo «De fuera:» a quien aún espera la asamblea; sale solo bajo «Esperan…», con «Duerme en la casa de {A}». `se_ve/llegada.txt` dependía del fallo (la ficha de Tridia salía en el `llegadas` de antes de votar): ahora lleva un `llegadas` después de la asamblea. | `llegada_nombres`, `llegada` |
| N2 | «Tres casas cambian ganado por grano: las casas de A, B y C.» (hasta cuatro por nombre; con más, tres y «y N más», como las demás juntadas). | `trueque_tres` (semilla 10) |
| P1658 | Las frases de Iria (0091, «Iria, 26-12»): «… les da lo que puede, pero no les llega hasta la siega.» y «… no puede darles nada: empiezan con lo que les queda de lo que traían.». Y su línea de la simiente sin comida, aparte y antes: «La casa de {A} les da la simiente de su primer campo.» (en 30 partidas de 100 «seguir» no ha salido nunca). | `llegada_les_da` (semilla 8) |

Ninguna huella de oro cambia.

## Frases de Iria (26-12, tercera tanda: la primera vuelta de Antía)

| Frase de Antía | Veredicto | Frase que va |
|---|---|---|
| «La mesa se abre mañana: hoy aún no se sabe lo que tiene cada casa.» | Vale (ya era la mía) | La misma. |
| «La mesa es de «Una vida».» | Vale con cambios: «es de» suena a propiedad | «La mesa solo está en «Una vida».» |
| «Es más de lo que tiene la casa de {B}.» | Vale | La misma. |
| «Le dices a {casa}: «Trato hecho.»» | Vale con cambios: con {casa} = «la casa de X», «le dices a la casa» no se dice; y hay que dejar claro que vuelves a otra oferta | «Vuelves a lo que te ofrecía la casa de {B}: «Trato hecho.»» |
| «Hoy nadie te ha hecho una contraoferta.» | Vale con cambios: «contraoferta» es léxico de comercio moderno | «Hoy nadie te ha ofrecido otro trato.» |
| 940 «Hablar en la asamblea por quien llega» | Vale | La misma. |
| 941 «Que otra casa acoja a quien llega» | Vale con cambios: como las demás, con verbo | «Pedir a otra casa que acoja a quien llega» |
| 942 «Tu palabra sobre quien llega» | Vale con cambios: con verbo | «Dar tu palabra sobre quien llega» |
| Ayuda de Una vida, `trueque`: «lo que se suele dar en el castro» | Vale | La misma. |
| N2 «Tres casas cambian ganado por grano: las casas de A, B y C.» | Vale con cambios: no repetir «casas» | «Tres casas cambian ganado por grano: las de A, B y C.» (con más: «las de A, B, C y N más») |

## Arreglos, segunda vuelta (Antía, 26-12)

Rama `claude/qa-mesa-fuera-arreglos-2` (sobre `claude/vigilant-euler-9wrezh` con la primera vuelta y `claude/iria-frases-34`). Las seis frases de la tercera tanda de Iria ya están en el código y en los `.esperado`. Cada arreglo tiene su caso «se ve» en `sim/tests/guiones/se_ve/`.

| # | Arreglo | Caso «se ve» |
|---|---|---|
| M2 · P1680 | En el núcleo (`FoodSystem::trade_order`), el mínimo de tu casa (su aprecio, exigencia 1,00) entra siempre, también en la rama de cabezas por cabezas y en el tanteo. Si lo más que da la otra casa no llega, no hay punto medio: añaden una segunda cosa suya por encima de su suelo que cierre la diferencia («Una oveja y unos 40 kg de cebada; más no podemos.»), o dicen su tope («Más de una oveja no podemos daros.»). Las dos se pueden aceptar con 913. El tope es el bit 63 del suceso 102 (`Offer::cap`; con él, la segunda cosa es suya). Si para cerrar hiciera falta más de lo tuyo de lo que tu casa daría, ya no hay contraoferta («Por eso no os podemos dar nada.»). La 914 ya llevaba los dos lados (`evaluate`): no cambia. | `mesa_tope` |
| M3 | Una sola plantilla para la 912 y la 915: «Por {lo tuyo}, {lo suyo}; más no.» («Por dos cestos de escanda, una oveja; más no.»). | `mesa_tope` |
| M5 | Quien no encabeza: «{cabeza}: «Eso a la casa no le conviene. Déjalo.»», o «Se lo dices a {cabeza}, y {cabeza} lo lleva a la casa de {B}.» con su respuesta (la contraoferta en sus palabras y debajo «{cabeza} acepta / no lo acepta»). Lo mismo con `tantear`, que la cabeza ya pregunta por ella. `aceptar`: «Cerrar el trato le toca a {cabeza}; ya se lo has dicho.» o «Cerrar un trato le toca a {cabeza}.». | `mesa_no_encabeza` |
| M6 | Al pie de la mesa: «(Un cesto son unos 10 kg; una carga, unos 30.)». | `mesa_tope` |
| M7 | «La mesa se abre mañana: hoy aún no se sabe lo que tiene cada casa.» | `mesa_trueque_vida` |
| M8 | Por la noche: «{quien} se fue sin respuesta; probarán con otra casa.» (el suceso 102 `kUnanswered` de la oferta a tu casa). | `mesa_sin_respuesta` |
| P1684 · P1686 | `LarderSystem::heard` (una sola definición): los estados de la despensa de esa casa el último día de trueque, sacados de su historia diaria y sin sorteo. «Sobra» es la comida (dicha como el grano que más tiene) y cada especie. «Falta» es escasez o justo por ahora de la comida («grano»), de cada especie y de la simiente de un cultivo en su ventana, primero lo peor y como mucho dos por lado. En `mesa <casa>`: «Se dice que les sobran …, y que les falta …», «De esa casa no se dice nada: ni que les sobre ni que les falte.» o, antes del primer día de trueque, «De esa casa aún no se dice nada.». En `trueque`: «LO QUE SE DICE DE CADA CASA», sin las casas de las que no se dice nada (Roi). La línea de `sabes` no ha cambiado: sigue saliendo del suceso 102 `kHeard`. | `mesa_se_dice` |
| P1685 | El primer «no nos sobra» o «… tenemos» de un tanteo a una casa cada día no gasta vuelta; el segundo sí; desde el tercero, «Ya os hemos dicho lo que tenemos.» (el bit `cap` de esa respuesta), que gasta otra. Sin estado: se lee de los sucesos 102. | `mesa_tantear_tres` |
| C4 · P1683 | La columna dice «Va (desde la semana pasada)». `larder_rules::said_rate` es la única definición de la cifra que se dice (las palabras de `trueque` y la flecha). Si la cifra dicha cambió frente a la semana anterior con el mismo grano de referencia, la flecha va en su sentido. | `mesa_se_dice` |
| F2 · P1681 | Quien llega por un pleito y oye «no», o se va antes de la asamblea, sale del mundo (`leave_world`) también desde Alto do Castro, y entra en `away()`. «{quien} se va lejos (con los suyos). Aquí no le han dado sitio, y a su castro no puede volver.». | `llegada_pleito` |
| F4 | «La casa de {A} les da a {quienes} …», con {quienes} «Triteus y Deocena» o «Acca y los suyos», y «… y la simiente para su primer campo» si la lleva. Se quedan las palabras de P1658 («lo que puede, pero no les llega hasta la siega», «no puede darles nada: …»), porque son la revisión posterior de Iria. Sigue saliendo en su día, no debajo de la línea de la asamblea. | `llegada_les_da` |
| F5 · P1682 | En Una vida, al alba del día en que llegan a tu casa: «Esta noche duermen en tu casa {Aetura} y sus hijos, que vienen de la otra ladera. {causa}». Por la noche, el día de la asamblea: «La asamblea les da sitio: se quedan en tu casa.» o «La asamblea no les da sitio: mañana se van.». No cortan el tiempo. | `llegada_vida` |
| F7 | En `llegadas`, bajo «De fuera:», el primer año: «{nombre}, que llegó pequeña, ya es de aquí.». En su ficha: «Llegó pequeña con su madre, de la otra ladera (Xinzo).». | `llegada_ficha` |
| P1687 | En `despensa <casa>`, debajo de la comida: «Come con ellos: Aetura [152] y sus dos hijos (de fuera, desde la primavera).», mientras son huéspedes y el primer año después de que les den sitio en esa casa («la primavera pasada» desde el año siguiente). Aún no sale en `gente`. | `llegada_ficha` |
| P1688 | Hecho en el texto, con el motivo leído de la vida de quien llega (en la Novedad y, en pasado, en la ficha). **Cambio:** el motivo 3 («Ya no le queda nadie allí.») solo vale para quien viene de Alto do Castro. De un castro de registro no se sabe nada de sus padres, y la frase saldría en casi todas las personas solas de 25 años o más (lo vi en `llegada_no`, Toutona, de Castrovite). En 16 partidas largas, ninguna de las 9 «Busca dónde quedarse» tenía motivo: las de registro no tienen vida anterior. | (`llegada_no` sigue con «Busca dónde quedarse.») |
| N1 | `house_list`: quien lleva «el de …» va el último, con «de» repetido y «;» si son dos o más. `head_name_mid` cierra el inciso con coma y `tidy_commas` la quita delante de un punto. Va en los avisos de la despensa, la cabecera, la concordia, el trueque, los préstamos y los cortes. | `novedades_el_de` |

**Criterios** (release, `build/qamf2-rel`):
- `galsim_economy_criteria --e3c --comprobar` (1 min):
  - **TM1 = 0, CUMPLE.** De 19 926 ofertas salen 3 277 contraofertas; 3 075 llevan la frase del tope (146 con una segunda cosa suya). La primera medida dio 17: el redondeo a kilos dejaba el mínimo de tu casa por debajo, y ahora redondea hacia arriba.
  - **TM2 (sin juzgar):** 30,8 % del total y 8,0 % sin el tope (16 de 200). Se esperaba ≤ 5 %.
  - E-M5 cumple (−31,5 % de media): el jugador de E-M5 acepta todos los topes, y le salen caros.
- `galsim_economy_criteria --e3 --comprobar` (6 min):
  - **TQ1 = 0 de 452 476, CUMPLE.** La cifra dicha cambió en 33 885 de ellas.
  - E-M19b (24 % frente a ≥ 25) y E-M9 (93 ns, con la máquina cargada por otras dos compilaciones) no cumplen. Este cambio no toca el trueque de El común; solo la flecha, que es de solo lectura.
- `galsim_arrival_criteria --comprobar` (19 min):
  - **GF12 = 0 de 37, CUMPLE.**
  - **GF3: 89 / 39 = 2,28, AVISO.** El intervalo al 95 % va de 1,57 a 3,32 y llega a 2,5. No se hicieron 540 sorteos en años malos (90 meses) frente a 270 en normales (45 meses), porque ya había una petición esperando; el tope del año quitó 84 y 36.
  - GF5 (37 %, Wilson 31–43) y GF7 dan AVISO, como antes de esta vuelta. Los demás cumplen.

**Pruebas:** `ctest --test-dir build/qamf2 -E '^galsim_tests$' -j3` dio 165 de 165. `galsim_tests` dio 510 de 510, y después del último arreglo (el redondeo) volví a pasar las de la mesa, el trueque y el oro: 20 de 20, más 32 de ctest. `validar_datos.py`: válidos. Ninguna huella de oro cambia. No he pasado `sanitize`.

**Frases mías [→ IRIA]:**
- Los singulares de P1682: «Esta noche duerme en tu casa {A}, que viene …», «Ha roto con los suyos.», «Se quedó sin nada.», «La asamblea le da sitio: se queda en tu casa.» y «… no le da sitio: mañana se va.».
- «La asamblea les da sitio: tendrán casa propia.», para una pareja o una casa entera, que no se quedan en la tuya.
- «Se quedaron sin nada.», para las dos causas de casa arruinada.
- «simiente de {cultivo}» en lo que se dice que les falta.
- «Llegó pequeño/a con los suyos, de …», cuando no vino con su madre ni con su padre.

### Frases de Iria (26-12, cuarta tanda)

| Frase | Veredicto | Nota |
|---|---|---|
| «Esta noche duerme en tu casa {A}, que viene …» | Vale | |
| «Ha roto con los suyos.» | Vale | |
| «Se quedó sin nada.» / «Se quedaron sin nada.» | Vale | Sirve para las dos causas (robo y fuego): no dice cuál, y no hace falta |
| «La asamblea le da sitio: se queda en tu casa.» | Vale | |
| «La asamblea no le da sitio: mañana se va.» | Vale | |
| «La asamblea les da sitio: tendrán casa propia.» | Vale con cambios → «La asamblea les da sitio: harán su casa aquí.» | «Casa propia» suena a vivienda en propiedad; lo que pasa es que la levantan ellos, en el castro |
| «simiente de {cultivo}» en lo que les falta | Vale | |
| «Llegó pequeña/o con los suyos, de …» | Vale | |
| CF18: «Viene ella, porque él cuida de su madre.» | Vale | Escrita en `conflictos.md` §18.12, con sus variantes |

| P1743 (Roi): una línea al pie, «De {casas} no se dice nada.» / «De las demás casas no se dice nada.» | Vale | Mejor que lo que yo pedía. Con una sola casa, «De la casa de {A} no se dice nada.» |
| P1741, motivo 1: «Se quedó viuda y allí no tiene casa.» (o viudo) | Vale | [RECONSTRUCCIÓN] que da por hecho que la viuda vive en la casa del marido; no hay dato de residencia castreña, pero es plausible y no se afirma en el códice como regla |
| P1741, motivo 2: «Son muchos hermanos y allí no hay tierra para todos.» | Vale | Encaja con la presión sobre la tierra que se propone para la expansión castreña del Hierro II [DEBATIDO]; como razón de una persona, sin problema |
| P1741, motivo 3: «Ya no le queda nadie allí.» | Vale | Sobria, sin época |
| P1741, «Busca dónde quedarse.» | Vale | |

**`trueque`, casas de las que no se dice nada:** me pongo con Roi: que no salgan (zanjado en P1743, arriba). Una lista de «no se dice nada» es ruido y en un castro lo que circula es lo que falta o sobra, no el silencio. Pido solo que, si no se dice nada de ninguna, salga una línea («De ninguna casa se dice nada.») para que el bloque no quede vacío. Decide Roi.

## Arreglos, tercera vuelta (Antía, 26-12)

Rama `claude/qa-mesa-fuera-arreglos-3`, sobre `claude/vigilant-euler-9wrezh` con `claude/iria-frases-35`. Las respuestas de Roi son P1740–P1744.

| # | Arreglo | Dónde |
|---|---|---|
| GF3 · P1740 | El objetivo pasa a ≥ 2, con el mismo juicio por intervalo. Al lado salen las peticiones esperadas que se perdieron por la espera: la suma de `chance` de los sorteos que no se hicieron (`Stats::lost_waiting`, y `lost_cap` por el tope; solo contadores, no se sortea nada). Se juzgan con ≤ 5 % de las peticiones de los años malos. | `galsim_arrival_criteria` |
| P1741 | Quien llega de un castro de registro trae un motivo, sorteado entre los que encajan y «Busca dónde quedarse». Viuda o viudo: 25 años o más, sola o con sus hijos. Hermanos: de 16 a 35, sola. Nadie: 35 o más, sola. Pesos y edades en el dato nuevo `llegada_motivo_registro` (tipo `motivo_registro`, 1 cada uno), con su gemela en `validar_datos.py`. `ArrivalsSystem::motive` es la única definición, también la de Alto do Castro (P1688, que pasa del texto al núcleo sin cambiar). Es una función pura del flujo de la llegada (propósito 4, número y día): no toca otro azar, no añade estado y no cambia ninguna huella de oro, y tras cargar sale igual. La de Alto do Castro sigue leyéndose de su vida. | `arrivals.cpp`, `arrivals_text.cpp`, prueba «P1741» de `test_arrivals.cpp` |
| TM2 · P1742 | Se juzga solo sin el tope, con Wilson (≤ 5 %). | `--e3c` |
| TM3 · P1742 | Medida nueva. Un jugador sensato, en las mismas 100 partidas de 2 años, hace una 912 por semana. Da algo que de su casa se dice que sobra a una casa de la que se dice que le falta («grano» lo cubre cualquier grano o las habas). Pide lo que se dice que a la otra le sobra o, si no se dice nada, el grano de referencia u otra cosa que no se diga que le falta. El precio es lo que se suele dar ± 20 %. Se juzgan las respuestas, con Wilson. | `--e3c` |
| P1743 | Al pie del bloque de `trueque` va una línea: «De la casa de {A} no se dice nada.» con una casa, «De {A y B} no se dice nada.» con hasta tres (`house_list`, N1), «De las demás casas no se dice nada.» con más, y «De ninguna casa se dice nada.» si no se dice nada de ninguna (la de Iria, provisional, porque Roi no lo zanjó). Antes del primer día de trueque no sale el bloque. | `trade_text.cpp`; caso «se ve» `mesa_se_dice` (día 24: «las demás»; día 120: «De Vecius y Boutius no se dice nada.») |
| E-M19b · P1744 | b) se juzga con Wilson: AVISO si el intervalo llega al 25 %. | `--e3` |
| Arreglo de paso | Al juntar la E4a quedó una línea vieja en `main.cpp` de los criterios de la economía: `--e3c` volvía antes de TM1 y TM2, así que no se medían. La he quitado. | `economy_criteria/main.cpp` |

Las frases de la cuarta tanda de Iria ya estaban todas en el código, incluida «harán su casa aquí». No quedaba ninguna por poner.

**Criterios** (release, `build/qamf3-rel`):
- `galsim_arrival_criteria --comprobar` (19 min):
  - **GF3: 89 / 39 = 2,28, CUMPLE.** El intervalo va de 1,57 a 3,32. La espera quitó 540 sorteos en años malos, pero solo **1,83 peticiones esperadas, el 2,1 % de 89 (≤ 5 %): CUMPLE.** En años normales fueron 0,30; el tope del año quitó 0,13 y 0,04. La espera no muerde, como decía Roi.
  - **GF7 (P1741):**
    - Contradicciones: 0 motivos que contradigan su vida (de Alto do Castro) o que no encajen (de registro), y 0 que cambien después de llegar. **CUMPLE.**
    - «Busca dónde quedarse»: **52 de 84 sin causa = 61,9 % (Wilson 51,2–71,6 %), NO CUMPLE.** De las de registro son 44 de 64.
    - La causa: a una pareja no le encaja ningún motivo (los tres son de una persona sola o de una madre), así que sale siempre «Busca dónde quedarse». Son el 25 % de las llegadas sin causa.
    - He probado, sin dejarlo puesto, pesos 2 a los tres motivos y 1 a «busca», con la tanda larga sola. Da 42 de 84 = 50,0 %: cumple, pero en el borde. → @Roi.
  - GF5 (37 %) y los grupos de GF7 siguen en AVISO, como antes. Los demás cumplen (GF12 = 0 de 37).
- `galsim_economy_criteria --e3c --comprobar` (40 s):
  - TM1 = 0, CUMPLE (igual que antes).
  - **TM2: 16 de 200 = 8,0 % (Wilson 5,0–12,6 %), AVISO.**
  - **TM3: NO CUMPLE en las dos medidas.**
    - Hizo 1 033 ofertas. Se aceptaron a la primera 32 = 3,1 % (Wilson 2,2–4,3; objetivo 20–60 %).
    - Hubo 158 contraofertas, y 139 eran el tope = 88,0 % (Wilson 82,0–92,2; objetivo ≤ 60 %).
    - Las demás respuestas: 739 «no nos sobra», 85 de ofensa, 13 por un pleito y 6 «ya tenemos».
    - En 1 010 de las 1 033 ofertas no se dice que a la otra casa le sobre nada. Una casa de la que se dice que le falta algo casi nunca tiene nada por encima de su suelo, así que el jugador sensato casi no tiene qué pedir. → @Roi.
  - E-M5 cumple (−31,5 %).
- `galsim_economy_criteria --e3 --comprobar` (4 min, con `galsim_tests` en paralelo):
  - **E-M19b b): 12 de 50 = 24 % (Wilson 14–37 %), AVISO.** La herramienta lo da como cumple, porque solo falla si el intervalo entero queda por debajo.
  - TQ1 = 0 de 452 476, cumple.
  - E-M9 no cumple (40 ns frente a ≤ 30) con la máquina cargada; no lo toca esta vuelta.

**Huellas de oro:** no cambia ninguna. El dato nuevo cambia la huella de `llegadas.json` (`fingerprint`), que solo entra en las partidas con llegadas. El oro no las lleva. Una partida guardada con llegadas de antes de esta rama no carga, como con cualquier cambio de `llegadas.json`.

**«Se ve» que cambian a propósito:** `llegada` y `llegada_nombres`. Aetura (Xinzo, madre con dos hijos) saca ahora «Se quedó viuda y allí no tiene casa.» y, en la ficha, «Llegó viuda: allí no tenía casa.». `llegada_no` sigue con «Busca dónde quedarse.», así que las dos formas tienen caso.

**Frases mías [→ IRIA]:** ninguna nueva. «De ninguna casa se dice nada.» es suya.

## Arreglos, cuarta vuelta (Antía, 27-12)

Rama `claude/qa-mesa-fuera-arreglos-4`, sobre `claude/vigilant-euler-9wrezh` con la tercera vuelta de Roi (P1760–P1763). Es la última vuelta de esta QA.

| # | Arreglo | Dónde |
|---|---|---|
| P1761, el fallo | **Qué era:** la despensa decía «le falta simiente de X» con su propia cuenta. Contaba solo la simiente apartada y toda su ventana, de la siega a la siembra. El trueque, en cambio, cuenta la simiente y el grano de ese cultivo (lo que falta se siembra de ahí, E2s), y solo en los `pedir_simiente_dias` antes de la siembra. Por eso a esa casa le sobraba para contestar «Escanda tenemos.». **El arreglo:** una sola definición. `trade_rules::seed_short`, `seed_held` y `seed_keep_g` dan la raya y lo que se tiene. `FoodSystem::seed_ask_until` da la ventana, la misma para la ayuda entre parientes, el trueque y `in_seed_ask_window`. `detail::has_it` es el «… tenemos» de la 912 y la 915, y también lo da `table_worth`. `LarderSystem::heard(world, …)` solo dice la falta de simiente cuando el trueque la ve así ese día de trueque. La pantalla de la despensa de cada casa no cambia. | `trade.hpp`, `food_trade.cpp`, `food_trade_detail.hpp`, `food_orders.cpp`, `food_lending.cpp`, `larder.cpp`; caso «se ve» `mesa_simiente` |
| TM3 · P1760 | **El jugador nuevo** solo ofrece cuando se dice que a la otra casa le sobra lo que pide y le falta lo que da (la falta de simiente solo la cubre ese grano, y «grano», cualquier grano o las habas). Además, de su casa se tiene que decir que le sobra lo que da. Juega 100 partidas de 6 años. **Se juzga con Wilson:** TM3a (≥ 50 %), TM3b (≤ 10 %) y la falta de simiente de P1761. Esta se mide sin ofrecer, en cada casa y semana de la que se dice que le falta simiente: ¿contestaría «… tenemos» si se le ofreciera ese grano esa mañana? Lo dice `table_worth(…).has_it`, la cuenta de la 912 (≤ 5 %). **Se enseñan sin juzgar** «Hecho.» a la primera, los topes y las ocasiones por jugador y año. El objetivo de los topes se quita. `TM3_DETALLE=1` da los casos. | `economy_criteria/e3c.cpp` |
| GF7 · P1762 | Motivo 4, `kMotivePair`: «Allí no hay tierra para una casa más.»; en la ficha, «Allí no había tierra para una casa más.» [→ IRIA, provisional]. Encaja cuando la llegada trae dos adultos que son pareja (`Arrival::woman` y `man`, de 16 años o más). `ArrivalsSystem::motive` sigue siendo la única definición, con el mismo flujo y sin estado nuevo. Campo `pareja` en `llegada_motivo_registro`, con su gemela en `validar_datos.py`. Pesos: 2 a los cuatro motivos y 1 a «busca». | `arrivals.hpp`, `arrivals.cpp`, `arrivals_text.cpp`, `data/llegadas.json`; prueba «P1762» de `test_arrivals.cpp`; caso «se ve» `llegada_pareja` |
| P1763 | TM2 y E-M19b b) se quedan en AVISO. No he cambiado nada. | — |

**Criterios** (release, `build/qamf4-rel`):

| Criterio | Antes | Ahora | Objetivo | Veredicto |
|---|---|---|---|---|
| TM3a, trato que se puede cerrar | — | 155 de 193 = 80,3 % (Wilson 74,1–85,3) | ≥ 50 % | CUMPLE |
| TM3b, «no» contra lo que se dice | 40 de 225 = 17,8 % (con la falta de antes) | 12 de 193 = 6,2 % (Wilson 3,6–10,6) | ≤ 10 % | CUMPLE |
| TM3b de la simiente, «… tenemos» ante esa falta | 4 749 de 12 769 = 37,2 %; con oferta, 28 de 29 | 0 de 355 = 0,0 % (Wilson 0,0–1,1) | ≤ 5 % | CUMPLE |
| «Hecho.» a la primera (sin juzgar) | — | 42 = 21,8 % | — | — |
| Topes de las contraofertas (sin juzgar) | — | 78 de 113 = 69,0 % | (quitado) | — |
| Ocasiones (sin juzgar) | — | 195 semanas de 28 269; 0,36 por jugador y año | — | — |
| GF7, «Busca dónde quedarse» | 52 de 84 = 61,9 % | 30 de 84 = 35,7 % (Wilson 26,3–46,4; de registro, 22 de 64) | 25–50 % | CUMPLE |
| GF7, motivos que contradicen o cambian | 0 y 0 | 0 y 0 | 0 | CUMPLE |
| TM1 | 0 | 0 | 0 | CUMPLE |
| TM2 | 8,0 % | 8,0 % (Wilson 5,0–12,6) | ≤ 5 % | AVISO (P1763) |
| E-M5 | −31,5 % | −31,46 % | ≤ 5 % | CUMPLE |

En «antes» de la simiente está el mismo jugador, con la definición vieja de `heard` puesta a mano un momento. Los demás GF salen como en la tercera vuelta: GF3 = 2,28, que cumple; GF5 37 % y los grupos de GF7, en AVISO.

**Lo que se nota al jugar:** de una casa se dice mucho menos que le falta simiente. En el jugador de prueba bajó de 12 769 casos (casa y semana) a 355, y los que quedan son de verdad. Ahora solo se dice cuando ni su simiente ni su grano de ese cultivo llegan, y a días de la siembra. La despensa de cada casa sigue enseñando su simiente con su propia cuenta, la simiente apartada en toda su ventana. **Riesgo:** tu casa puede ver «simiente: justo por ahora» y que de ella no se diga nada. Es coherente, porque el grano de ese cultivo la cubre, pero son dos cifras. → @Roi, si quieres que la despensa diga lo mismo.

**Huellas de oro:** no cambia ninguna. Lo que cambia en el núcleo es la misma cuenta escrita una sola vez, y `heard` solo lo lee el texto. El campo `pareja` cambia la huella de `llegadas.json`, que solo entra en las partidas con llegadas: una partida guardada con llegadas de antes no carga, como con cualquier cambio de ese archivo.

**«Se ve»:** ninguno de los de antes ha cambiado (los sorteos de `llegada`, `llegada_no`, `llegada_nombres` y los demás salen con el mismo motivo). Hay dos nuevos: `mesa_simiente`, con la semilla 38 en Una vida, y `llegada_pareja`, con la semilla 371.

**Visto de paso, sin tocar:** el pie de `mesa` de una casa con nombre compuesto dice «ofrecer Reburrus, el de Caturo <cuánto> …», y eso no se puede escribir: hay que usar el número de un miembro (`mesa_simiente` usa `76`).

**Frases mías [→ IRIA]:** «Allí no hay tierra para una casa más.» es de Roi; el pasado de la ficha, «Allí no había tierra para una casa más.», es mío.
