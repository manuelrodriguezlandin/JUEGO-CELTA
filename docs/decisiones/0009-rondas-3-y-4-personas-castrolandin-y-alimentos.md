# 0009 · Rondas 3 y 4: personas, oficios, fundación, Castrolandín y Alto do Castro, caza y alimentos

- **Fecha:** 2026-12-10
- **Estado:** aceptada (respuestas del director en el chat)
- **Tipo:** diseño

Respuesta del director a las rondas 3 y 4 de `pendientes.md`, con indicaciones nuevas. Las frases entre comillas son suyas.

> "Necesidades: la opción c) con opción de ampliación. Emociones c) igualmente con ampliación futura. Parejas b). Oficios a). Fundar asentamiento a). […] Población a). Especies y frutos b). Caza b). Pesca a y b."

## Ronda 3 · Personas, oficios y crecimiento

1. **Necesidades: c, ampliable.** Las 4 básicas (comida, descanso, abrigo y salud) y 3 sociales de su época: pertenencia (familia y castro), prestigio (honor, regalos, banquetes) y lo sagrado (ritos y ofrendas). **Nuevo:** el sistema debe poder ampliarse con más necesidades sin rehacerlo. Consecuencia técnica: las necesidades se definen en `data/`, no fijas en el código.
2. **Emociones y personalidad: c, ampliable.** Ánimo para el día a día; emociones fuertes que nacen de sucesos (duelo, miedo tras un ataque, ira por una ofensa) y explican decisiones; personalidad con 5 ejes internos y 2–3 rasgos visibles derivados. También pensado para crecer más adelante.
3. **Parejas y residencia: b.** Las familias pesan mucho (parentesco, prestigio, alianzas con otros castros) y la afinidad también cuenta. El jugador puede proponer o favorecer uniones, pero no imponerlas sin coste. La pareja vive donde convenga, con una tendencia que el códice explica como reconstrucción.
4. **Oficios: a.** El castro los reparte solo (aptitud, necesidad, familia y costumbre). El jugador, como organizador, puede proponer cambios; ir contra la familia o la costumbre tiene un coste de opinión.
5. **Fundar otro asentamiento: a.** La idea nace de la comunidad cuando hay presión (falta tierra o comida, tensiones, parejas jóvenes sin casa). El jugador puede animarla, frenarla o elegir el lugar, y decide con qué grupo se queda. El nuevo asentamiento pasa a ser un vecino, al principio aliado.

### Nuevo: maestría en los oficios

> "Los oficios tienen que tener un nivel de maestría: cuanta más experiencia, más eficaces y mejor lo hacen."

- Cada oficio tiene **niveles de maestría** que suben con la experiencia. Más maestría significa más rendimiento y mejor calidad.
- Encaja con lo ya decidido en 0008 §4 (aprendizaje con maestro, saberes que pueden perderse) y con la visión de las herramientas, cuya calidad depende de quién las hace.

## Ronda 4 · Castrolandín, Alto do Castro y alimentos silvestres

1. **La partida empieza con la fundación: b.** Un grupo sale de Alto do Castro, sube al cerro y funda Castrolandín. El códice explica que la fecha de fundación está en revisión (s. IV o II a. C.; `docs/historia/castros/castrolandin.md`).
2. **Población inicial: a.** Unas 40 personas (25–60). Una crisis puede acabar con la aldea.
3. **Especies y frutos sin restos: b.** Dentro, como reconstrucción marcada en el códice: liebre, aves, uva, endrina, manzana y cereza silvestres, serbal, fresa, madroño, setas y miel, entre otros. Tienen poco peso en la dieta.
4. **Caza: b.** Normalmente poca (≈ 3 % de la carne), con un máximo moderado (≈ 10 %) en malos años o zonas muy boscosas. Además, indicaciones nuevas (ver abajo).
5. **Pesca: "a y b".** Se interpreta así: en el río de casa, trucha y anguila (lo común a las dos opciones); el salmón, la lamprea y el sábalo, solo con salidas al curso bajo en su temporada, con su coste y su riesgo (lo que añade la b).

### Nuevo: Alto do Castro existe y se simula entero

> "Castro [Alto] tiene que existir, estar asentado y ser el principal socio de Castrolandín al comienzo; ya se conocen. Aunque no se vaya a jugar inicialmente con Castro Alto, su sociedad y todo tiene que funcionar paralelamente como la de Castrolandín."

- Al empezar, **Alto do Castro** existe, está asentado y es el **principal socio** de Castrolandín. Las dos comunidades se conocen: el grupo fundador sale de allí y conserva parientes y lazos.
- Su sociedad funciona **en paralelo y con las mismas reglas** que Castrolandín: personas, familias, oficios, comida, crisis y demás. No es un vecino simplificado, aunque al principio el jugador no lo dirija.
- Esto cambia en parte 0008 §1. Alto do Castro deja de ser un vecino simplificado; los **demás vecinos** siguen simplificados.
- Consecuencias técnicas:
  - El mundo pasa a tener **varios asentamientos** con personas propias.
  - Hay parentesco entre asentamientos, intercambio de parejas y visitas.
  - El grupo fundador se crea a partir de familias de Alto do Castro.
  - Es la primera prueba del **nivel de detalle** de la simulación: lo que el jugador no mira sigue las mismas reglas.
- **Queda por decidir** el tamaño de Alto do Castro antes y después de la salida del grupo. Parcero (2000: 92) lo estima en "tal vez no más de 60 ó 70" personas. Va en la ronda 5.

### Nuevo: la caza y los demás recursos, con métodos, maestría y poblaciones que se pueden estudiar

> "Aunque no haya yacimientos de caza, está claro que cazaban, así que incluye la caza. […] En el caso de la caza, más cazan y animales más grandes; tiene que haber diferentes métodos de caza y animales diferentes. La caza tiene que tener un efecto en la población de animales que se tiene que poder estudiar en el juego; o sea, se tiene que poder estimar dependiendo de la exploración de los individuos, la experiencia que tengan y lo que cacen. Lo mismo con otros recursos."

- **La caza está dentro**, aunque no haya restos de fauna en los yacimientos de la zona. La certeza de cada detalle se explica en el códice.
- **Maestría:** quien más experiencia tiene caza más y piezas mayores.
- **Varios métodos de caza y varias presas.** Los métodos concretos se documentan antes de proponerlos: trampas, lazos, fosos, batidas con perros, lanza o jabalina, y el arco, cuyo uso en el Noroeste del Hierro hay que verificar.
- **Las poblaciones de animales salvajes cambian con la caza.** El juego lleva su dinámica: nacimientos, muertes, migración y presión de caza.
- **El conocimiento es estimado, no omnisciente.** El jugador no ve las cifras reales. Ve una **estimación** que depende de:
  - lo que han **explorado** las personas;
  - su **experiencia**;
  - lo que **cazan** (capturas, rastros, avistamientos).
  
  Con más exploración y experiencia, la estimación es más precisa.
- **Lo mismo con los demás recursos:** pesca, recolección, leña, pastos y piedra, cada uno con su dinámica y su estimación.

## Consecuencias

- **Pendientes.** Las rondas 3 y 4 salen de `pendientes.md`. Se plantea la **ronda 5**: tamaño de Alto do Castro y las preguntas de diseño de las crisis (`docs/historia/04-hierro-castreno/crisis-demograficas.md`).
- **Diseño (H1.1).** Ya se puede escribir el documento de diseño de personas: necesidades, emociones y personalidad, parejas, oficios con maestría, fundación de asentamientos y conocimiento estimado de los recursos.
- **Datos (H1.2).** Fauna salvaje con sus poblaciones, métodos de caza, alimentos silvestres (con las especies sin restos marcadas), legumbres, pesca (río de casa y curso bajo) y oficios con niveles de maestría.
- **Investigación inmediata:**
  - métodos de caza y pesca del Hierro en el Noroeste;
  - dinámica de poblaciones de las presas principales (ciervo, corzo, jabalí) para calibrar la presión de caza;
  - ficha de Alto do Castro.
- **Técnica.** Mundo con varios asentamientos; ADR técnico propio cuando se implemente.
- **Hoja de ruta.**
  - H1.2, H1.3, H1.5 y H1.6 incorporan la maestría, los métodos de caza, las poblaciones salvajes con conocimiento estimado y Alto do Castro simulado en paralelo.
  - La situación de partida pasa a ser la llegada del grupo a Castrolandín, con Alto do Castro ya asentado.
- **Maqueta.** El director pidió ver "cómo se vería el castro". Se han hecho tres capturas de una **maqueta técnica** sobre el relieve real (`docs/capturas/maqueta/`, `tools/maqueta/`), avisando de que no es el aspecto final del juego, que se hará en Unreal.
