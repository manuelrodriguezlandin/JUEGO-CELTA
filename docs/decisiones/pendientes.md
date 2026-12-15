# Decisiones pendientes del director

Preguntas de diseño abiertas. Cada una tiene contexto, opciones con pros y contras y la recomendación del estudio (★). El director puede responder rápido, por ejemplo: "1a, 2a, 3a, 4a, 5a". Cuando responda, la decisión pasa a `docs/decisiones/` y se borra de aquí.

_Ronda 1 respondida el 2026-12-08 → [0004](0004-ronda-1-pilares-realismo-idiomas-multijugador.md). Ronda 2 y directrices, el 2026-12-09 → [0008](0008-ronda-2-prototipo-y-directrices.md). Rondas 3 y 4, el 2026-12-10 → [0009](0009-rondas-3-y-4-personas-castrolandin-y-alimentos.md). Residencia y herencia, el 2026-12-14 → [0012](0012-residencia-casa-herencia-y-viudez.md). Las 33 de `docs/informes/preguntas.html` (rondas 5, 6 y 7, nombres, roca, trabajo diario, parejas, cooperación y huérfanos), respondidas a la vez → [0014](0014-ronda-7-produccion-graficos-y-ampliacion-de-la-vision.md), [0015](0015-nombres-roca-y-trabajo-diario.md), [0016](0016-ronda-5-alto-do-castro-y-crisis.md), [0017](0017-ronda-6-caza-y-maestria.md) y [0018](0018-relaciones-parejas-cooperacion-y-huerfanos.md); la página `preguntas.html` enseña ahora cómo se ha entendido cada respuesta._

---

## Ronda 8 · Rumbo del estudio (planteada el 2026-12-15, primera reunión del estudio)

Salen de la primera reunión de los departamentos (`docs/tablon.md`, acta en `docs/diario.md`). Están también en la oficina, en el panel «Para el director».

### 1. ¿Qué hacemos primero en la nube?
Lo proponen Roi y Antía, y los cinco departamentos lo ponen como prioridad. Hoy la simulación corre sola y el jugador no decide nada: «un acuario que se mira» (Roi).
- **a) «Un año en Castrolandín» ★.**
  - Es un prototipo jugable en texto que se detiene en cada estación para que, como gestor, influyas en la asamblea (0018 §10): qué sembrar, cuánto guardar, qué obra hacer, si se pide un esfuerzo extra.
  - Entre medias aparecen 2 o 3 dilemas que salen de la propia simulación.
  - Se apoya en la agenda de cada persona (qué hace y dónde) y en una cola de órdenes que se guarda en la partida, que Unreal también necesitará.
  - Unas 4–6 sesiones, en una rama aparte para enseñártelo antes de integrarlo. Xoán sigue con los gráficos en paralelo (0014: mecánicas y gráficos a la vez).
- b) Seguir el orden actual de `ESTADO.md` (reglas de pareja, mapa de habilidades, trabajo diario en los datos) y dejar lo jugable para cuando estén la comida y el trabajo.
- c) Volcarse primero en los gráficos de referencia (kit de piedra de castro y renders corregidos).

### 2. ¿Cómo quieres que te preguntemos lo de detalle?
Lo propone Roi, y los demás están de acuerdo. El 15-12 respondiste 33 preguntas de golpe; quedan unas 35 anotadas abajo, ninguna planteada.
- a) Como hasta ahora: todas, en rondas, antes de aplicarlas.
- **b) Solo lo que bloquea o cambia el rumbo, con 5 preguntas por ronda como máximo ★.**
  - En lo de detalle aplicamos la recomendada como provisional, marcada en los datos y en el códice.
  - La cambias cuando la veas en juego: es tocar un dato, no código (Antía).
  - Lo que cueste mucho rehacer (modelos, animaciones) espera a tu respuesta firme (Xoán).
- c) El estudio decide el detalle sin preguntarte. Cambiaría una regla de `CLAUDE.md`.

### 3. ¿Permites más webs en la red de la nube?
La piden Uxía y Xoán: sirven para leer las licencias de sonidos y de recursos gráficos (Megascans en Fab, MetaHuman) y para bajar sonidos con licencia libre.
- **a) Sí: freesound.org, xeno-canto.org, sonniss.com, fab.com y dev.epicgames.com ★.** Las descargas de Freesound piden cuenta: si la quieres, la creas tú, porque el estudio no crea cuentas.
- b) Solo las de licencias (fab.com y dev.epicgames.com); los sonidos se bajan desde el PC.
- c) Ninguna por ahora: el sonido sale de síntesis propia.

### 4. ¿Qué música tiene el juego?
La plantea Uxía, con el visto bueno de Iria. La «música celta» de hoy (gaita, bodhrán) es anacrónica. Lo único con fuente es la flauta y la trompeta de los banquetes (Estrabón III 3, 7).
- a) Banda sonora moderna, orquestal o ambiental, sin pretensión histórica.
- **b) Música «arqueológica» ★.**
  - Solo lo que tiene base o una analogía clara: flauta, trompeta o cuerno, golpes en escudos, palmas y voces sin palabras.
  - Suena sobre todo en las fiestas y va marcada como reconstrucción en el códice; el resto del tiempo manda el ambiente.
- c) Folk gallego actual (gaita, pandeireta) como licencia creativa. Suena «a Galicia», pero son instrumentos medievales y modernos.

### 5. ¿Cómo hablan las personas?
La plantea Uxía. De la lengua de los galaicos solo quedan nombres, teónimos y algunas palabras en inscripciones; se discute si era celta, lusitana o una mezcla.
- **a) Sin palabras inteligibles ★.** Se oyen murmullos, risas, llamadas, llanto y cantos con vocales; solo se entienden los nombres documentados.
- b) Una lengua reconstruida con un lingüista. Es más inmersiva, pero cara y discutible.
- c) Castellano hablado, como licencia creativa.

---

## Para rondas siguientes (anotado, aún sin plantear)

- **Mapa de habilidades** (lo prepara el estudio; 0017 §3). El director pidió maestría por experiencia en diez niveles, cada vez más difíciles, con ventajas a elegir en cada nivel, y que el estudio le proponga el mapa para comprobarlo. La propuesta irá en `docs/diseno/` con:
  - la curva de experiencia;
  - las ventajas de cada oficio, empezando por la caza;
  - quién elige las ventajas de las personas que no lleva el jugador.
  - Con ella se le preguntará si el sistema vale para todos los oficios y habilidades.
- **Tiempo de cada año** (listo para plantear: la ronda 5, pregunta 2, salió la c, el tiempo de cada año más «años terribles» raros, 0016 §2). Base: `docs/historia/04-hierro-castreno/tiempo-anual-y-cosechas.md`, revisado. Modelo propuesto: cada año agrícola es normal o lluvioso, con rachas, y siete sucesos por ventana del calendario (otoño de siembra lluvioso, ola de frío, helada tardía, mayo–junio lluvioso, siega lluviosa, verano muy seco, septiembre lluvioso), con su efecto en cada cultivo. Comprobado con un guion: 1 año de escasez de cada 6 y 1 de mala cosecha grave de cada 16, con el doble de riesgo tras otro año grave. Lo que más estropea la cosecha es la lluvia, no la sequía. Cinco preguntas:
  1. ¿Cuánto sabe el jugador del tiempo que viene? ★ señales con fiabilidad limitada (lo que ya ha pasado este año y el saber de los mayores), en palabras en la vista de persona y como horquilla de riesgo en la de organizador; otras: nada hasta que ocurre, o una previsión numérica (anacrónica).
  2. ¿Comparten el tiempo los castros vecinos? ★ el mismo para la comarca, con diferencias locales (hondonadas con más heladas, granizo en unas parcelas, distinta mezcla de cultivos); otras: independiente en cada castro, o idéntico sin diferencias.
  3. ¿Puede haber rachas de años malos? ★ persistencia moderada (un año lluvioso se repite en un 43 % de los casos), como 1708–1711 y 1768–69; otras: años independientes, o ciclos marcados de unos 8 años (sin verificar).
  4. ¿Años fríos de origen volcánico con fecha, como el 43–42 a. C.? Los «años terribles» al azar ya existen (0016 §2); queda si, además, los fechados son sucesos del director de eventos. ★ sí, con efecto moderado y la incertidumbre en el códice; otra: no, solo los del azar.
  5. ¿Qué es una «mala cosecha grave», que dispara la mortalidad por hambre? ★ por debajo del 60 % de una cosecha normal, y «dos malas seguidas» actúa a través de las reservas agotadas; otras: la definición de `crisis-demograficas.md` (menos de la mitad o dos seguidas, sale 1 de cada 11 años), o sin clases, solo con la comida de cada casa.

- **Ganado** (plantear con la ronda de trabajo, alimentación y animales, H1.5). Base: `docs/historia/04-hierro-castreno/ganado-rebanos-y-manejo.md`, revisado el 12-12-2026; las cinco preguntas, con su contexto, están en su apartado «Preguntas para el director». Con los parámetros propuestos y sin sacrificios, las vacas apenas crecen (un 3 % al año), las ovejas un 6 % y las cabras un 20 %, y una piara de cerdos aguanta perder un 63 % de sus hembras al año sin menguar (página `docs/informes/ganado.html`).
  1. Escala: ★ animal a animal en Castrolandín y Alto do Castro y rebaños por edad y sexo en los vecinos lejanos (el mismo esquema de niveles de detalle); otras: animal a animal en todas partes, o rebaños en todas partes con fichas solo para los animales notables.
  2. Qué frena el rebaño: ★ la comida (fertilidad según el forraje, mortalidad por invierno, lobo y enfermedad) y el sacrificio del excedente cada otoño; otras: un tope de animales por casa, o que el jugador decida cada sacrificio.
  3. Quién decide qué se sacrifica: ★ cada casa con una estrategia (carne, leche, trabajo o lana) según su situación y su personalidad, que el organizador puede proponer o fijar con coste de opinión; otras: cada casa sin intervención, o siempre el jugador animal a animal.
  4. Qué ve el jugador de cada animal: ★ recuentos por casa y avisos, con ficha al pinchar (edad aproximada y salud como la vería un pastor) y nombre para los animales importantes; otras: ficha completa de todo, o solo totales por especie.
  5. Robo de ganado: ★ incursiones del sistema de conflictos (riesgo según dónde duerme el ganado, perros, guarda, distancia y relación con el vecino), con animales que siguen existiendo en el otro castro; otras: un suceso al azar que resta animales, o fuera hasta la fase de guerra. Va con la pregunta 5 de la ronda 5.

  Y dos ajustes del calendario, también de diseño: adelantar `partos_ovicaprinos` de febrero a marzo–abril (encaja con un celo de otoño y cinco meses de gestación) y añadir los partos del vacuno y de las yeguas. El nombre de la tarea `ganado_al_abrigo` habla de «heno cortado con hoz», pero el heno prerromano no está documentado: si se corta hierba para el invierno es otra decisión de diseño.

- **Caza y pesca, siete preguntas más** (preparadas con su contexto en `docs/historia/04-hierro-castreno/caza-pesca-metodos-y-poblaciones.md`, «Preguntas para el director», 2, 3, 6, 8, 10, 11 y 12):
  - Arco en la caza indígena del Hierro: ★ fuera (no hay puntas de flecha prerromanas en castros), disponible en el Neolítico y el Calcolítico.
  - Honda: ★ solo para pastores y caza menor, como reconstrucción (no se conserva, así que no encontrarla es lo esperable).
  - Prestigio de cazador: ★ sale de lo que ve la comunidad (piezas grandes, batidas, carne regalada) y puede no coincidir con la habilidad.
  - Lo que sabe cada cazador sobre la caza: ★ se comparte al hablar, con la duda y el sesgo de quien lo cuenta.
  - Heridas: ★ en todos los métodos, leves y graves por separado, menos con más maestría.
  - Pesqueiras de piedra: ★ fuera en todas las épocas (la única datación es de c. 700 d. C.).
  - Peso de la pesca de río en la dieta: ★ que salga de la simulación, con objetivo de calibración del 0,3–1 %.

- **Crisis, dos preguntas más** (preparadas en `docs/historia/04-hierro-castreno/crisis-demograficas.md`, «Para el director», 4 y 6; plantear con la investigación de epidemias que pide 0016 §4 y el diseño de salud):
  - Qué hace la gente ante una epidemia: solo cuidados; ★ además, evitar a enfermos y visitantes con coste social (reconstrucción, en choque con el tópico de Estrabón III 3, 7 de sacar a los enfermos al camino); o nada.
  - Relaciones entre crisis, estaciones y natalidad: ★ todas (hambre de abril a julio, epidemias de verano, más riesgo de epidemia tras una mala cosecha grave, crisis de distinta fuerza en castros vecinos, menos concepciones y bodas durante la crisis y rebote después); solo las estacionales; o ninguna.
  - Y si los **demás vecinos simplificados** (no Alto do Castro, que ya tiene sus crisis) sufren también crisis propias, para pedir o prestar ayuda y traer epidemias.

- **Destino de Alto do Castro** (plantear con la fase de eras y sucesos). En la realidad se abandona hacia el cambio de era y sus excavadores ven la ocupación de Castrolandín como "claramente sucesiva" (`docs/historia/castros/alto-do-castro.md` §7). Opciones: ★ que dependa de la partida (presión, crisis, atractivo de Castrolandín), con el abandono real como desenlace probable y explicado en el códice; que ocurra siempre hacia esa fecha; o que no se abandone nunca.
- Cómo llama el juego a la cultura del Hierro ("castreños", "galaicos", etnónimos de cada zona…) y cómo trata el debate "celta" (recomendación del estudio: no usar "celtas" como nombre de la cultura; explicar el debate en el códice).
- Sacrificios y ritos violentos que citan las fuentes clásicas: recomendación del estudio, solo en el códice, con su grado de certeza.
- **Calendario agrario** (plantear en la ronda de trabajo y alimentación, H1.5). La investigación del 9-12-2026 (`economia-dieta-y-calendario.md`, «Respaldo documental de cada tarea») no encontró meses para la Edad del Hierro; solo etnografía de los ss. XVI–XX como analogía. Ya decidido: el mijo se siembra en mayo–junio (0008). Quedan dos propuestas:
  - b) Permitir la doble cosecha en el mismo campo (cereal de invierno y, en junio, mijo), documentada en la Galicia moderna; es una mecánica, así que va con el diseño de trabajo y alimentación.
  - c) Usar el calendario de la escanda asturiana (siembra en noviembre–diciembre, siega en agosto) cuando se verifique, porque la escanda es el cereal principal del castro atlántico.
- Resistencia frente a Roma: históricamente ninguna comunidad del Noroeste conservó la independencia armada después del 19 a. C.; sobrevivir sería posible (pactos, sumisión, integración), pero una independencia duradera sería licencia creativa documentada en el códice.
- Orden de las fases posteriores a la 1.
- **Salud y persona que cura** (plantear con el diseño de salud, H1.1/H1.3). Cuatro preguntas preparadas en `docs/historia/04-hierro-castreno/salud-medicina-y-curacion.md` (Implicaciones, punto 10): nombre del oficio (★ «curandera o curandero»); sauna en Castrolandín (★ no, porque no se conoce ninguna en la zona); la «consulta en el camino» de Estrabón con riesgo de contagio (★ sí, solo para dolencias infecciosas); y tendencias por sexo (★ tendencia femenina solo en los partos).
- **Oficios del prototipo** (plantear con el diseño de oficios, H1.3). Propuesta en `docs/historia/04-hierro-castreno/oficios-y-artesania.md`: oficios con aprendizaje (metalurgia, alfarería a mano, carpintería, construcción y la persona que cura), tareas domésticas con habilidad (tejido de lana, cestería, curtido, molienda y conservas) y lo que llega de fuera (orfebre que visita muy de vez en cuando, sal de la costa; el torno rápido solo en la fase final). Lo que se construye parte de la fundación del castro (0009).
- **Mitología y especialistas religiosos** (el director quiere desarrollarlo más adelante, "una parte más mitológica y de chamanes"). Aviso para entonces: "chamán" es un término de otras culturas; el papel de los especialistas religiosos en los castros es discutido y hay que investigarlo antes (Estrabón, teónimos, saunas, ofrendas; `guerra-creencias-y-comercio.md` §3). Recomendación previa: tratarlo como creencias y ritos de la comunidad con su certeza en el códice, y lo mítico como capa narrativa marcada.
- Hoja de ruta (H0.5): visto bueno del director a la hoja de ruta de `docs/ESTADO.md`, ya ajustada con la respuesta del 9-12.
