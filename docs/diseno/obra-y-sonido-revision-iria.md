# Revisión de Iria: la obra en primera persona, el colmo, la fiesta y las fechas de los instrumentos (16-12-2026)

_Informe de Iria, copiado tal cual. Roi aplica §1 en `construccion.md`; Uxía, las líneas de `sonido.md`; Antía, lo del calendario._

## Veredicto: apta con cambios, sin veto

No hay anacronismos que bloqueen. Lo que falla son huecos sin base y alguna incoherencia. No he tocado los documentos de Roi ni `sonido.md`, y no he hecho commit (veo que tu copia de seguridad 1c0cb71 ya recogió `guia-de-habla.md`).

### 1. `docs/diseno/construccion.md` §7 (cambios para Roi)

**Media**
- **Tarea 13 (puerta y umbral, l. 382):** no he encontrado restos ni descripciones publicadas de puertas de casas castreñas.
  - Pon en la columna de base: «Puerta de tablas o de varas tejidas, girando sobre un eje de madera en un hueco del umbral o en una piedra con agujero: [RECONSTRUCCIÓN] por lógica constructiva; forma y herrajes [SIN VERIFICAR] (`arquitectura-…` §3.1 bis)».
  - Sin herrajes de hierro en la puerta.
  - La sección §3.1 bis de la biblia es nueva y la he escrito yo.
- **Tarea 11 (revoco, l. 380):** la biblia no tiene ninguna base para el revoco.
  - Propongo: «Revoco de barro en las paredes de entramado (parte del manteado) y, si se quiere, por dentro en la casa de piedra: [RECONSTRUCCIÓN] sin base propia. Que la casa de piedra llevara revoco por fuera está [SIN VERIFICAR]: no es obligatorio».
  - En §4.2 o §7.2, que la casa de piedra pueda acabarse sin revoco.
- **Tarea 8 (manteado, l. 377):** ya tiene base. Añade: «Restos de manteado de barro en niveles antiguos de varios poblados [CONSENSO]; la "petrificación" progresiva y sus fechas, [DEBATIDO] (De la Peña Santos 1992: 379, en `arquitectura-…` §3.1)».
- **Tarea 6 (paja picada, l. 375):** que la paja vaya en el **manteado** (tarea 8) y en el revoco, no en el barro de asentar la piedra. Se queda como [RECONSTRUCCIÓN]: no he comprobado improntas de paja en castros gallegos.

**Baja**
- **Tarea 7, plomada (l. 376):** vale como «[RECONSTRUCCIÓN] por analogía general (herramienta muy sencilla, conocida en el Mediterráneo antiguo [SIN VERIFICAR la cita]); sin base local». Que sea una piedra atada a una cuerda, nunca de plomo. El códice debe decir que no sabemos si la usaban.
- **Tarea 9, uniones (l. 378):** está bien. Escoplos y clavos figuran en la tabla de herramientas de la biblia (`economia-…` §9, l. 344, [RECONSTRUCCIÓN]). Se mantiene «atadas o ensambladas antes que clavadas».
- **Tarea 10, escalera de tronco (l. 379):** pon «escalera de un tronco con muescas o de varas atadas: [RECONSTRUCCIÓN] sin base local».
- **Reparto por sexo y edad:** coherente con la biblia (`oficios-…` tabla 1: «varón adulto, tendencia débil; todo el castro en las obras comunales», [RECONSTRUCCIÓN]). Pero las tareas 2, 3 y 6 ponen a niños de 6–7 años en la obra, y `data/actividades.json` tiene `construir` con `edad_min` 12. Hay que alinearlos: o una variante ligera para niños (acarrear cestos pequeños y pisar barro) o quitarlo de la tabla.
- **§8, l. 449:** dice «hachas y azadas». Cámbialo por «hachas y layas»; las azadas de hierro no tienen base.
- **Jornadas (P141):** 150 para la casa de piedra es la cifra de la biblia ([RECONSTRUCCIÓN]/[SIN VERIFICAR], equilibrio). 90 para la cabaña vale como propuesta. Un aviso: 24 jornadas de acarreo para 700–1700 viajes son 30–70 viajes por jornada, lo que solo cuadra con la cantera a menos de unos 100 m. Que §7.3 lo diga o que el acarreo crezca con la distancia.
- **`primera-persona.md` §8 y §9 bis:** el resumen es fiel a §7; nada histórico que corregir.

### 2. El «colmo»

El cambio está bien. Para Castrolandín, lo completo es: «paja de trigo (escanda o trigo desnudo) o de cebada, junco, retama (*xesta*) o brezo». Escanda sola no basta, porque en Castrolandín solo consta «trigo», y eso solo por el resumen de un póster. La retama tiene apoyo local en los carbones del castro. La paja de mijo y de panizo no sirve: es corta.

He corregido la biblia (`arquitectura-…` §5): el colmo solo cuando el centeno sea cultivo, hacia los ss. III–IV d. C., no «en época romana» sin más. El cambio de 0032 vale tal cual.

### 3. Fiesta de los primeros pastos y el calendario

§3.6 bis cuadra con mi ficha. He ajustado una frase de la ficha para que no dependa del mes en que sale el ganado.

**Para Antía:** `pastos_bajos` puede empezar el 20-3. La historia no lo impide: los dos casos son equilibrio, sin fuente. Si se hace, `ganado_al_abrigo` tiene que acabar el 19-3. Si el calendario no admite días, basta con que el texto de la fiesta marque la salida del ganado.

Hay otra incoherencia de datos, que no es histórica: la matanza va el 11-11 en `actividades.json` y el 20-11 en `comida.json`.

### 4. `habilidades.md`

Los 15 cambios están aplicados y dicen lo que pedí en `habilidades-revision-iria.md`. Lo he comprobado uno por uno, con el texto y las bases. Lo que sigue en §11 (l. 444–446) es el registro de la lista original, que está bien que se quede.

### Encargo añadido: Carpintero Arias cotejado

Ha funcionado `consellodacultura.gal`, no `www.consellodacultura.org`. He leído 15 páginas.
- **`guia-de-habla.md` §8.4:** la tabla de pistas ahora es una tabla cotejada, con la certeza de cada instrumento.
- **Códice de la gaita:** fechas comprobadas y fuente pasada a «leídas».
- **«Cómo la acotamos»:** ya dice que la gaita entra por decisión del director aunque sea torneada, y que el bombo se queda en la banda sonora, como pediste.
- **Campañó:** no sale en Carpintero, porque su obra es anterior a la datación de 2022. Sigue [SIN VERIFICAR].

**Líneas de `sonido.md` que tiene que cambiar Uxía (numeración de 73bc0bc):**
- **l. 246:** ya no está todo [SIN VERIFICAR]: lo de Carpintero está cotejado (guía §8.4).
- **l. 264 (gaita):** añadir Santa Mariña de Esposende (ss. XII–XIII, un solo bordón). Gaita y tambor juntos, probablemente desde el s. XVIII. Campañó sigue [SIN VERIFICAR].
- **l. 266 (pandeiro):** San Miguel do Monte es del **s. XIII**, no del XII. Según la mayoría de los autores, el cuadrado (*adufe*) llega con los árabes. **Recomiendo** que dentro del mundo vaya el **pandero redondo sin sonajas**, que tiene antecedente en el *tympanum* grecorromano. Con eso cambian también l. 278 y l. 353 («pandeiro cuadrado» pasa a «pandeiro redondo»).
- **l. 267 (pandeireta):** cotejado; en los diccionarios gallegos, desde Valladares (1884).
- **l. 268:** tambor con flauta en Meiraos (1614); gaita con tambor en Rosende (1816). El bombo, primera imagen con la gaita en 1883 y en diccionarios desde 1913–1928.
- **l. 269 (ferreñas): error.** No son «hierro golpeado, como un triángulo» (ese es el *ferriño*). Son un aro de madera con discos de metal, «unha pandeireta sen pel». Siglos XVI–XVII; Lugo 1624 y Pinario 1647. Motivo para dejarlas fuera del mundo: «lleva metal».
- **l. 270–272:** quitar [SIN VERIFICAR].
  - Requinta: desarrollo propio del Ulla a mediados del s. XIX (García de Riobó), según Carpintero.
  - Birimbao: Carpintero «no la supone castreña».
- **l. 338–339, 342, 344–347 y 360:** pasar a cotejado.
  - En l. 346, «pandeiro cuadrado (s. XII)» pasa a «s. XIII».
  - En l. 347, el bombo pasa a «finales del s. XIX».
  - En l. 360, los resúmenes del buscador se sustituyen por la obra de Carpintero, leída.
- **l. 363:** lo pendiente para Iria ya está hecho.

### Archivos que he tocado
- /home/user/JUEGO-CELTA/docs/historia/04-hierro-castreno/arquitectura-y-yacimientos.md (§3.1 manteado; §3.1 bis puertas, nueva; §5 cubierta y colmo)
- /home/user/JUEGO-CELTA/docs/historia/guia-de-habla.md (§8.4)
- /home/user/JUEGO-CELTA/docs/codice/la-gaita-y-los-instrumentos-gallegos.md
- /home/user/JUEGO-CELTA/docs/codice/fiesta-de-los-primeros-pastos.md (una frase)
- /home/user/JUEGO-CELTA/docs/tablon.md (mensaje para Roi, Antía y Uxía)
- /home/user/JUEGO-CELTA/.claude/agent-memory/iria-historia/MEMORY.md

### Fuentes de esta revisión
- [De la Peña Santos 1992, Complutum 2–3](https://revistas.ucm.es/index.php/CMPL/article/download/CMPL9292120373A/30049/31210): leído, p. 379.
- [Alberro 2008, Anuario Brigantino 31 (Dialnet 3133661)](https://dialnet.unirioja.es/descarga/articulo/3133661.pdf): leído, pp. 35–37. González Ruibal 2006, citado a través de él, está [SIN VERIFICAR].
- [Carpintero Arias, Os instrumentos musicais na tradición galega](https://consellodacultura.gal/asg/instrumentos/): leído.

`3d-repository.hs-mainz.de`, donde está la síntesis de Ayán, Pope y Alberro sobre la casa circular, está bloqueado. Habría que abrirlo en la configuración de red de la sesión para comprobar la puerta y el umbral.
