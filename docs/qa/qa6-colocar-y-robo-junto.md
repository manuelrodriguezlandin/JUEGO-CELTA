# QA 6 · colocar cabañas, la historia de un robo en Novedades y guardar y cargar

_Uxía (QA), 26-12-2026. `galsim_texto` de `main` + `claude/vigilant-euler-9wrezh`, sin `--pruebas` salvo donde se dice. Guiones en `docs/qa/` (fuera de ctest): `qa6-sitios-ano1.txt` (semilla 23), `qa6-sitios-malos.txt` (semilla 23 `--sin-vecinos`, tres casas a sitios malos), `qa6-robos-largo.txt` (`seguir` ×100; semillas 23, 41, 5 y 9)._

**Resumen.** Colocar se entiende en la ficha, pero la tarjeta del año 1 no enseña el reparto (todas las casas quieren el mismo sitio y solo se avisa de una pareja), y la consecuencia no se nota en el juego. La historia junta del robo se lee bien cuando empieza por el robo. Falla cuando la historia viene de un parte anterior o la casa va sola a por su ganado: entonces empieza por una herida, y la pelea de la reclamación sale en cuatro entradas sueltas. Guardar y cargar ya da lo mismo que jugar de corrido; he rehecho `du12.partida`.

## 1. Colocar cabañas

### Fallos

| # | Qué pasa | Cómo verlo | A quién |
|---|---|---|---|
| C1 | **«Querían el mismo» se queda corto.** Las 8 casas «prefiere el del abrigo», y las tres primeras que marca la ayuda son las mismas para todas (23, 19 y 27), pero la tarjeta solo dice «(Cilenus y Nicer querían el mismo.)». Si das el 23 a Nicer, las otras siete pasan a «prefiere el llano (el suyo ya es de Nicer)», todas al 19, y sigue saliendo la misma nota de una pareja. La línea que tendría que enseñar el reparto lo esconde | semilla 23, `sitios`, `sitio Nicer 23`, `sitios` | Antía |
| C2 | **La lista es igual para todas las casas.** `sitios Cilenus`, `sitios Nicer` y `sitios Apana` dan los mismos 27 sitios, con el mismo estado y en el mismo orden (Apana vive sola y Clutosus son cinco). Solo cambia algún «agua» en la ficha. No hay nada que repartir (es lo que mide CL5; con 13 sitios puede que se arregle, compruébalo) | semilla 23, día 0 | Antía, Roi |
| C3 | **La palabra «parapeto»** sale en la ficha: «[abrigo] Al abrigo del parapeto: menos leña en invierno.» Iria §5.8.2 lo prohíbe: «La muralla es "la muralla" (el parapeto es palabra de arqueólogo)» | `sitios Clutosus 23` | Antía (frase de Iria) |
| C4 | **Número de orden en Novedades sin `--pruebas`:** «orden 1 («El sitio de la cabaña de una casa»): aplicada.» (año 1) y «orden 15 (…): aplicada.» (año 10). Además no dice qué casa ni qué sitio. Debería ser algo como «La casa de Clutosus levanta su cabaña en el sitio 3.» | `sitio Clutosus 3`, `dia` | Antía |
| C5 | **Al día siguiente no se cuenta dónde fue cada casa.** Ni las Novedades ni `sitios` lo dicen («Ninguna casa va a levantar su cabaña ahora.»). `sitios Clutosus` sigue enseñando la lista con sus «*», como si aún tuviera que elegir, y sin su sitio. Falta una primera línea: «Su cabaña: sitio 3 (malo).» | `sitio Clutosus 3`, `dia`, `sitios Clutosus` | Antía |
| C6 | **«Aquí ya se va a levantar otra.» con una casa ya en pie.** En el año 10, el 23 lleva diez años ocupado por una cabaña acabada. Debería decir «Aquí ya hay una casa.» | `--cargar` en el 1-IX-290 de la semilla 23 (`qa6-robos-largo.txt` con `seguir hasta aviso`), `sitio Cilenus 23` | Antía (frase de Iria) |
| C7 | **Varias casas a la vez después del año 1, tarjetas sueltas.** El 1-IX-290 (semilla 23) se pudren los postes de seis cabañas y salen seis tarjetas, una debajo de otra. Cuatro «Prefieren el de junto al agua» (el 7, el mismo para todas), pero no hay «querían el mismo» ni la cabecera del reparto. Con dos o más casas a la vez debería salir la tarjeta del año 1 | `qa6-robos-largo.txt` cambiando `seguir` por `seguir hasta aviso` (69 veces) | Antía |
| C8 | **Nombres que no casan en la misma tarjeta:** «La casa de Cilenus va a levantar su cabaña» y, debajo, «Praenia y Vecius van a levantar su cabaña». En el 285: la tarjeta dice «La casa de Vecius [108]» y la novedad del mismo día, «la casa de Vecius empieza la cabaña de Vecius (obra 40)», sin número, con otra casa de Vecius en el castro | semilla 23, 1-IX-290 y 28-I-285 | Antía |
| C9 | **La obra «empieza» antes de elegir.** El 1-IX-289: «la casa de Reburra empieza la cabaña de Reburra (obra 35).» en Novedades y, debajo, «La casa de Reburra va a levantar su cabaña: ¿dónde?». ¿Ha empezado o no? Que la novedad diga «va a empezar» o que salga al día siguiente, con el sitio | semilla 23 | Antía |

### Lo que se entiende mal

- **La consecuencia no se nota.** Clutosus en el sitio 3 (malo: «En cuesta: hay que allanar» y «En el borde, de cara a la lluvia: más leña en invierno»; con `--pruebas`, 4,3 jornadas de allanar y 3 de acarreo) contra su sitio bueno. `obras`: 72 % el día 60 en las dos partidas, 94 % el día 92 en las dos. Leña del castro en octubre: «unos 120 días» contra «unos 130». Siete jornadas en una cabaña que ya iba por la mitad se pierden en el ruido. Ningún sitio del juego dice «por el sitio»: ni la obra («Va por desbroce» al 42 %, que suena a retroceso), ni la casa, ni la leña. CL3 pide que se vea en la ficha de la casa, y hoy no se ve. A Roi: o la diferencia se hace más grande, o se cuenta (en `obras`, «allanar el sitio» como tarea, y en el invierno, «la casa de Clutosus gasta más leña: está en el borde»).
- **«Cabaña a medias (56 % para entrar)»** en la tabla de casas del día 0 y **44 %** en `obras` al día siguiente, para la misma cabaña de Clutosus (sin mover). Dos cifras para lo mismo. Esto no es de colocar, pero salta a la vista justo aquí.
- **«prefiere el llano (el suyo ya es de Nicer)»** se lee como si el sitio llano fuera suyo y lo tuviera Nicer. Mejor: «el suyo lo tiene Nicer; ahora prefiere el llano».
- **«(* lo que marca la ayuda …)» con sitios malos.** En el año 10, a Nicer le marca «* 1 malo · lo que queda» y «* 9 malo · agua». Que la ayuda marque un sitio malo confunde: o no se marca, o se dice «no queda nada mejor».
- **La ayuda habla de estacas en el texto:** «Sobre cada estaca, lo mejor de ese sitio. El remate dice cómo es: ramo, bueno; madeja, sirve; aspa, malo.» En `galsim_texto` no hay estacas. Es la frase de Unreal; en el texto sobra o necesita un «(en el terreno)».
- **El orden de la lista** (23, 19, 27, 11…) no es por número ni se dice que vaya de mejor a peor. Basta con una línea: «de mejor a peor para esta casa».
- **La ficha** se entiende muy bien: «Cerca del agua, y son muchos en casa: menos camino con los cántaros.» y «La casa: «Aquí lo pasaremos mal. Preferiríamos el del abrigo.»». Es lo mejor de colocar.

### Ideas

- **Rehacer en su sitio** (a Roi y a Iria). Cuando una cabaña se pudre, la casa no puede volver a levantar donde estaba: su sitio sale ocupado y en el año 10 casi todo lo libre es «malo» (Nicer: un bueno y catorce malos). En los castros es corriente levantar encima o al lado de la casa vieja (Iria tendrá la fuente). Propongo que el sitio viejo sea la primera opción («Donde estaba: ya allanado»).
- En `--pruebas`, las jornadas con coma: «jornadas de allanar 4.3» lleva punto.

## 2. La historia de un robo en Novedades (P1607)

**Lo bueno.** Cuando el robo y lo que sigue caen en el mismo parte, la entrada se lee de corrido y no hace falta recortarla. Un ejemplo (semilla 9, 24-V-288):
```
  - 24 de mayo de 288 a. C.: Triteus salió tras ellos con Vecius y Burnus. Llegaron tarde: …
    25 de mayo de 288 a. C.: Alguien vio pasar ganado al alba después del robo de la casa de Triteus: …
    12 de junio de 288 a. C.: Dicen que en casa de uno de los del otro lado del río hay una vaca que antes no tenían.
    13 de junio de 288 a. C.: En la casa de Triteus lo dicen claro: «Esa vaca es nuestra.» …
```
La más larga que he visto tiene 6 líneas (semilla 9, 8-IV-287, con la ida a su castro). Se lee bien.

### Fallos

| # | Qué pasa | Cómo verlo | A quién |
|---|---|---|---|
| R1 | **La herida va antes que lo que la causó.** Cuando la casa va sola a por su ganado, la entrada empieza por los heridos y lo que pasó va al final. «- 14 de julio de 282 a. C.: Reburrus volvió con un golpe; … / Cilenus tiene una herida honda y guarda cama. / Pintamus volvió con un golpe; … / Los de la casa de Medamus [33] y sus parientes fueron a por ellas y trajeron una de dos.» Igual en la semilla 41, 31-VII-297: la entrada empieza por «Uno de los de la costa quedó malherido.» Es el orden de la historia de P1465, que aquí no se cumple | `qa6-robos-largo.txt`, semilla 5 (14-VII-282) y 41 (31-VII-297) | Antía |
| R2 | **La historia que viene de otro parte empieza sin contexto.** Semilla 41, parte del 20-VI-297: «- 18 de abril de 297 a. C.: Toutonus [56] ya está bien de la herida.» es la cabecera de la entrada. Debajo, «Nicer ya está bien…» y «Toutonus [56] trae un corte» (antes de «fueron a por ella», R1). No se sabe de qué robo se trata. Cuando el primer paso de la historia no está en este parte, la cabecera tendría que recordar cuál es: «Lo de la vaca de la casa de Toutonus [56]:» | semilla 41 | Antía |
| R3 | **La pelea de la reclamación no se junta y sale al revés.** Semilla 41, 14-VI-297, cuatro entradas sueltas: «Toutonus [56] trae un corte…», «Uno de los de la costa quedó malherido.», «Hubo golpes entre la casa de Toutonus [56] y los de la costa: la reclamación acabó en pelea.» y después «- 27 de abril de 297 a. C.: Los de la costa reclaman a la casa de Toutonus [56] por los golpes…» (la causa, la última y con fecha anterior). Igual en la semilla 5: «Los del sur reclaman a la casa de Medamus [33] por los golpes…» va suelta, dos entradas por debajo de su historia | semilla 41 y 5 | Antía |
| R4 | **«Vuelve a dormir tranquilo» el mismo día de una pelea.** Semilla 41: «- 31 de julio de 297 a. C.: El castro vuelve a dormir tranquilo.» y, en la entrada de debajo, el mismo 31-VII, un malherido y la ida a por el ganado. Al día siguiente: «Después de lo de la casa de Nicer, el castro se pone atento». Quien lo lee entiende que se durmieron tranquilos con el robo en marcha | semilla 41 | Antía |
| R5 | **«Desde que los acusasteis…» contra «les pedisteis que sacaran su ganado».** Semilla 42 (`robo_por_que_postura`): `robos` da como causa la acusación y `postura`, el haberles pedido ver el ganado. Hicimos las dos cosas, pero cada pantalla cuenta una distinta | caso `robo_por_que_postura` | Antía (frases de Iria) |

### ¿Hay que recortar?

No hace falta recortar la entrada por largo. Lo que sobra son pasos que no cuentan nada nuevo:
- **Las curas** («ya está bien de la herida»): en las historias largas, la mitad de las líneas. Propongo sacarlas de la historia (al bloque de salud) o juntarlas: «Nicer y Toutonus [56] ya están bien de sus heridas.»
- **El rumor repetido** (semilla 41, 22-III-300): «Dicen que en casa de uno de los del otro lado del río hay una vaca que antes no tenían.», «Corre otra voz: en casa de uno de los del otro lado del río hay una vaca…» y otra vez el 3-V, el mismo texto tres veces. Mejor una sola línea: «(y otras dos voces lo mismo, hasta el 3 de mayo)».
- **«(por qué: postura)»** en `robos` parece una etiqueta. Se entendería mejor así: «(«postura» dice por qué)».

## 3. Guardar y cargar (DU12a)

He jugado `du12-cinco-cosas-raras.txt` hasta el día 359 y lo he comparado con `--cargar du12`. Después de cargar he dado `parte`, `novedades`, `obras`, `zonas`, `dia`, `parte` y `obras`: las 158 líneas son **idénticas** a las de la partida jugada de corrido. Al cargar salen las Novedades del día, «Concordia: tensa (a los de Vecius no les llega hasta la siega y los de Deocena van sobrados)» y «falta gente: Deocena está con el ganado.». `--cargar du12` sin «.partida» también funciona. Los cuatro fallos de DU12a están arreglados.

- La huella pasa a `7030329c3abe65fb` (antes `4a3422e16e366414`, por colocar). Las cinco cosas raras siguen saliendo igual (obra 6 al 90 %, Camalus [72] con calentura, Vecius «JUSTO POR AHORA · … se acaba a primeros de julio», zona 5 «(parada: sobra)», prestigio 50).
- **Rehecha `docs/qa/du12.partida`**, y actualizadas las instrucciones de `du12-cinco-cosas-raras.md` y `.txt`.
- **Fallo nuevo (G1):** `parte` nada más cargar, y también de corrido después de otros comandos, da un parte nuevo con «Sin novedades.». Desde ese momento `novedades` dice «El último parte no trajo novedades.» y las de verdad se pierden. Para DU12 es grave: mis instrucciones decían «empezar con un `parte`», y eso borraba las causas 2 y 5. Ya están cambiadas. A Antía: `parte` debería repetir el último parte, o al menos no vaciar `novedades`.
