# Personas, ciclo de vida, oficios y asentamientos · Documento de diseño (H1.1)

_Estado: **borrador para el visto bueno del director** (criterio de H1.1). Reúne lo decidido en [0004](../decisiones/0004-ronda-1-pilares-realismo-idiomas-multijugador.md), [0008](../decisiones/0008-ronda-2-prototipo-y-directrices.md) y [0009](../decisiones/0009-rondas-3-y-4-personas-castrolandin-y-alimentos.md), y concreta los detalles que el estudio propone. Cada apartado separa:_
- **Decidido:** lo que ya aprobó el director, con su ADR.
- **Propuesta:** lo que el estudio concreta para poder construirlo. Va marcado y necesita su visto bueno.
- **Pendiente:** lo que espera a otra ronda (`../decisiones/pendientes.md`).

_Puesta al día del 15-12-2026 (Roi):_
- _Después se decidieron [0012](../decisiones/0012-residencia-casa-herencia-y-viudez.md), [0015](../decisiones/0015-nombres-roca-y-trabajo-diario.md), [0016](../decisiones/0016-ronda-5-alto-do-castro-y-crisis.md), [0017](../decisiones/0017-ronda-6-caza-y-maestria.md) y [0018](../decisiones/0018-relaciones-parejas-cooperacion-y-huerfanos.md)._
- _Desde [0020](../decisiones/0020-ronda-8-rumbo-del-estudio.md) §2, las preguntas de detalle se aplican como [provisionales](../decisiones/provisionales.md) (P1, P2…)._
- _En cada apartado se indica lo que ya no está abierto; lo sustituido se conserva marcado como tal._

_Base: las opciones y su justificación histórica en [`personas-opciones.md`](personas-opciones.md), y la biblia (`../historia/`). Trabajo, alimentación y animales tendrán su propio documento (H1.5), cuando se integre la investigación de caza y pesca._

---

## 1. Qué es una persona

Cada persona del mundo es un individuo con vida propia, no un número. El núcleo guarda de cada una:

| Bloque | Contenido | Estado |
|---|---|---|
| Identidad | Nombre (lista documentada, `data/nombres.json`), sexo, fecha de nacimiento, asentamiento y casa | Ya en el núcleo (nombre sorteado; homónimos con el nombre del padre, 0015 §1) |
| Familia | Madre, padre, pareja, hijos e hijas; la red de parentesco se deduce de ahí | Ya en el núcleo (madre, padre y pareja) |
| Cuerpo | Salud, dolencias, heridas, embarazo, fuerza según la edad | §9 |
| Necesidades | 4 básicas + 3 sociales, ampliables | §3 |
| Ánimo y emociones | Ánimo del día a día y emociones fuertes ligadas a sucesos | §4 |
| Personalidad | 5 ejes internos y 2–3 rasgos visibles | §4 |
| Habilidades y oficios | Habilidades amplias con niveles de maestría; oficios que reparte el castro | §5 |
| Relaciones | Opinión de cada persona conocida, con los recuerdos que la explican | §7 |
| Conocimiento | Lo que la persona sabe del entorno (lugares explorados, abundancia estimada de animales y recursos) | §11 |

**Principio:** todo lo que hace una persona debe poder explicarse desde el registro de sucesos ("se fue del castro porque…"), criterio de H1.6.

## 2. Ciclo de vida

**Decidido (0007, 0008 §2):**
- Nacimientos, parejas, envejecimiento, enfermedad y muerte.
- La biblia da la media de referencia. Las tasas de cada castro varían con sus recursos, sus conflictos y sus cuidados.
- La aldea puede extinguirse, menguar, crecer o dividirse.
- La demografía de fondo se recalibra (unos 5,5 hijos y una esperanza de vida al nacer de 27–28 años) a la vez que entran las crisis.

**Propuesta: etapas de la vida.** Son tendencias, no cortes rígidos. Las edades son una reconstrucción a partir de la biblia (`sociedad-y-demografia.md`) y de la etnografía de sociedades campesinas.

| Etapa | Edad orientativa | Qué cambia |
|---|---|---|
| Crianza | 0–2 | Lactancia de 2–3 años; depende por completo de su madre y su casa. Es la edad de más riesgo |
| Infancia | 3–6 | Juega y acompaña; empieza a ayudar en tareas sencillas (recoger, vigilar aves) |
| Niñez | 7–13 | Aprende tareas junto a familiares (pastoreo, huerta, recolección); sus habilidades suben deprisa |
| Juventud | 14–17 | Trabajo casi adulto; aprendizaje de oficio con maestro; primeras alianzas y cortejos |
| Adultez | 18–49 | Parejas (mujeres hacia los 18, hombres hacia los 22), hijos, plena capacidad de trabajo |
| Madurez | 50–64 | Baja la fuerza, sube el peso del saber y del consejo; enseña oficios |
| Vejez | 65+ | Trabajo ligero, memoria y consejo; más dependencia y riesgo de enfermedad |

- **Intimidad.** El cortejo, la pareja y el embarazo se entienden, pero el acto nunca se muestra (`CLAUDE.md`, contenido).
- **Solo adultos.** Las parejas y la reproducción son solo entre adultos.
- **Muertes de niños.** Existen como hecho demográfico y se tratan con respeto, sin mostrarse de forma gráfica.

## 3. Necesidades

**Decidido (0009 §1):** 4 necesidades básicas y 3 sociales de su época. El sistema debe poder **ampliarse**, así que las necesidades se definen en `data/`, no fijas en el código.

**Propuesta: cómo funciona cada una.** Cada necesidad tiene un nivel de 0 a 100. Baja con el tiempo y con los sucesos, y sube al satisfacerla.

| Necesidad | Se satisface con | Si falta | Certeza de la base |
|---|---|---|---|
| Comida | Comidas de la casa (reservas, cosecha, ganado, caza, pesca, recolección) | Hambre: peor ánimo, menos rendimiento, más enfermedad; en niños, más mortalidad | [CONSENSO] biología |
| Descanso | Horas de sueño, días de menos trabajo, estación | Cansancio: menos rendimiento, más accidentes | [CONSENSO] biología |
| Abrigo | Casa, ropa, fuego en invierno | Frío: más enfermedad respiratoria, peor ánimo | [CONSENSO] biología |
| Salud | Cuidados de la familia y de la persona que cura | Dolor y limitaciones; ver §9 | [CONSENSO] biología |
| Pertenencia | Estar con su familia y su castro, trabajo en común, fiestas | Soledad: tristeza, tensiones, ganas de marcharse | [RECONSTRUCCIÓN] (sociedad de parentesco) |
| Prestigio | Habilidad reconocida, regalos, banquetes, hazañas, buen nombre | Vergüenza; rivalidad y conflictos | [RECONSTRUCCIÓN] (torques, banquetes; Estrabón III 3, 7) |
| Lo sagrado | Ritos, ofrendas, lugares sagrados, el cuidado de los muertos | Inquietud y miedo, sobre todo en las crisis | [RECONSTRUCCIÓN] (lo mitológico se diseñará más adelante, 0008 §5) |

- **Cuánto pesa cada necesidad** depende de la persona: de su personalidad, su edad y su situación.
- **Un hecho puede tocar varias a la vez.** Por ejemplo, un banquete da comida, pertenencia y prestigio.

## 4. Ánimo, emociones y personalidad

**Decidido (0009 §2):** ánimo para el día a día, emociones fuertes que nacen de sucesos y explican decisiones, y personalidad con 5 ejes internos y 2–3 rasgos visibles. También pensado para ampliarse.

**Propuesta:**
- **Ánimo.** Va de −100 a +100 y resume las necesidades y los sucesos recientes. Afecta al rendimiento, a la paciencia en los conflictos y a las ganas de quedarse.
- **Emociones fuertes.** Duelo, miedo, ira, vergüenza y alegría. Cada una nace de un suceso concreto (la muerte de un hijo, un ataque, una ofensa, una humillación, una boda), tiene intensidad y se apaga poco a poco, cada una a su ritmo.
  - Mientras duran, cambian las decisiones: la ira pide reparación y el miedo, refugio o marcharse.
  - Quedan en los recuerdos de la persona (§7).
- **Personalidad interna (5 ejes).** Apertura, responsabilidad, sociabilidad, amabilidad y estabilidad emocional.
  - Se heredan en parte de los padres y en parte vienen del azar.
  - Cambian poco con la edad y con lo vivido.
  - Es una reconstrucción por definición: la psicología humana básica es universal y lo que es de su época son los motivos.
- **Rasgos visibles.** Cada persona muestra 2–3 rasgos que salen de los ejes (por ejemplo, trabajadora, generosa, rencorosa, valiente, tímida, curiosa), para que el jugador la entienda de un vistazo.

## 5. Habilidades, oficios y maestría

**Decidido (0008 §4, 0009 §4 y «maestría»):**
- **Habilidades.** Son amplias, suben con la práctica y se aprenden mucho más rápido junto a un maestro. Los saberes raros pueden perderse.
- **Oficios.**
  - El castro los reparte solo, según la aptitud, la necesidad, la familia y la costumbre.
  - El jugador, como organizador, puede proponer cambios; ir contra la familia o la costumbre cuesta opinión.
  - El saber se transmite a un hijo o una hija, a un pariente o a quien sea más apto.
- **Maestría.** Cada oficio tiene niveles: cuanta más experiencia, más eficacia y mejor calidad. En la caza, quien más sabe caza más y piezas mayores.
- **Quien cura.** Cada castro tiene al menos una persona especialista en curar.

**Propuesta: habilidades.** Doce habilidades amplias, ampliables en `data/`: labranza, ganadería, caza, pesca, recolección, construcción, carpintería, metalurgia, alfarería, tejido y cestería, curar, y trato social. La guerra y el ritual se añaden en sus fases. La lista de oficios concreta sale de `../historia/04-hierro-castreno/oficios-y-artesania.md`; la del prototipo se aplica como provisional P33.

**Sustituido por 0017 §3.** El director decidió **diez niveles**, cada uno más difícil que el anterior, con **ventajas a elegir en cada nivel**, como un mapa de habilidades.
- El mapa lo propone el estudio y lo comprueba el director (pendientes, pregunta de rumbo 4).
- Con la edad cambia el cuerpo, no la maestría.

La propuesta anterior de cinco niveles se conserva solo como referencia para calibrar los rendimientos:

_Propuesta anterior (cinco niveles con nombres llanos, ya no vigente):_

| Nivel | Experiencia orientativa | Rendimiento | Calidad |
|---|---|---|---|
| Novato | primeras semanas | 40 % del de un experto | baja; más errores, roturas y accidentes |
| Aprendiz | meses | 60 % | irregular |
| Competente | 2–5 años de práctica | 85 % | buena |
| Experto | 10 años o más | 100 % | muy buena |
| Maestro | experto con muchos años y aprendices | 110 % | excelente; enseña más rápido |

- **Experiencia y aprendizaje.**
  - La experiencia sube al practicar, y sube más con un maestro.
  - Baja despacio si no se usa.
  - La edad cambia el rendimiento de los oficios de fuerza, pero no el saber.
- **Calidad.** La calidad de lo que se hace (herramientas, casas, cerámica, telas) depende del nivel de quien lo hace. Encaja con la visión de las herramientas.
- **Caza y pesca.** La maestría sube las capturas por salida y permite presas mayores o más difíciles. También mejora la estimación de cuántos animales hay (§11).

**Propuesta: cómo reparte el castro los oficios.** Cada estación, el castro mira qué falta (comida, casas, herramientas, cuidados) y asigna a cada tarea a quien mejor encaja, teniendo en cuenta:
1. la necesidad del castro;
2. la habilidad y la aptitud de cada persona;
3. la familia (el oficio de su padre o de su madre);
4. la costumbre por sexo y edad, como tendencia y no como regla (0008, ronda 2: salirse cuesta opinión, no está prohibido);
5. sus preferencias, según su personalidad.

Siempre debe haber alguien que sepa curar o que esté aprendiendo; si falta, el castro lo nota y busca a alguien apto.

## 6. Tareas por sexo y edad

**Decidido (0008, ronda 2):** son tendencias, no reglas.
- Cada tarea tiene una tendencia por sexo y edad según las fuentes, con su certeza en el códice.
- Cualquiera puede hacerla; salirse de la costumbre cuesta opinión social, no está prohibido.

La tabla concreta de tendencias saldrá de la biblia y se presentará con los oficios.

## 7. Relaciones

**Propuesta ★ por defecto (`personas-opciones.md` §7; el director no la cambió en la ronda 3):**
- **Opinión.** Cada persona tiene una opinión de cada persona que conoce, de muy mala a muy buena, y unos **recuerdos** que la explican ("le ayudó en la siega", "le robó una oveja").
- **Tipos de relación.** Sobre la opinión se construyen la amistad, la rivalidad, la enemistad y el amor.
- **Parentesco.** Es una red aparte que pesa en la opinión y en las obligaciones: ayudar en la cosecha, prestar comida, vengar una ofensa.
- **Conflictos trazables.** Cada conflicto se puede seguir en el registro de sucesos (H1.6).

**Decidido (0012 §6):** cada persona guarda memoria de lo que hizo, de lo que le pasó y de lo que pasó entre otras personas (lo que vio o le contaron), y esos recuerdos pesan en su opinión y en sus decisiones (por ejemplo, a quién deja la casa). Actúa con autonomía y lo más parecido posible a alguien de su época.

## 8. Parejas y residencia

**Decidido (0009 §3):**
- **Quién decide.** Las familias pesan mucho (parentesco, prestigio, alianzas con otros castros) y la afinidad también cuenta.
- **El papel del jugador.** Puede proponer o favorecer uniones, pero no imponerlas sin coste.
- **Dónde viven.** La pareja vive donde convenga (casa libre, tierras, brazos que falten), con una tendencia que el códice explica como reconstrucción.

**Decidido (0012):**
- **Tendencia.** Cuando nada práctico decide, 60 % con la familia del hombre y 40 % con la de la mujer.
- **Casa.** La pareja empieza en casa de unos padres si hacen falta brazos o cuidados y hace la suya cuando hay sitio; uno de los hijos suele quedarse con los padres mayores.
- **Cabeza de casa.** El hombre de la generación mayor hasta su muerte; después, su viuda, con voto en la asamblea.
- **Herencia.** La decide cada familia según sus circunstancias, sus relaciones y sus recuerdos, salvo que una autoridad o un consenso del castro fije una costumbre, que entonces se cumple.
- **Viudas.** Conservan su casa y sus bienes. Si vuelven a emparejarse, lo bien visto es irse a la casa del nuevo marido. Si él se muda a la de ella, está mal visto y no manda más que ella ni que un pariente cercano de sangre. Las dos familias pueden juntar sus bienes si quieren.

**Propuesta:**
- **Cuándo.** Mujeres hacia los 18 años y hombres hacia los 22 (biblia).
- **Dentro de la familia.** Sustituido por lo decidido en 0018 §1–3 y aplicado en la demografía (15-12):
  - **Siempre impedido:** línea directa, hermanos y medio hermanos, y tío o tía con sobrina o sobrino.
  - **Solo como último recurso:** primos hermanos y el mismo grado de sangre.
  - **Impedido también con parientes políticos:** padrastro o madrastra y suegros, aunque haya muerto quien los unía.
  - **Diferencia de edad:** límite blando, con el que se espera un año o se busca en otro castro.
- **Con otros castros.** Las uniones con Alto do Castro son frecuentes al principio: el grupo fundador sale de allí y comparte parientes. Sirven para mantener la alianza y evitan que una aldea de 30–40 personas se quede sin parejas.
- **Viudez.** Se puede volver a formar pareja, como ya hace la demografía de fondo.

## 9. Salud, envejecimiento y muerte

**Propuesta ★ por defecto (`personas-opciones.md` §6):**
- **Dolencias.** Unas pocas categorías con efectos visibles: infección, herida, desgaste por la edad o el trabajo, dolencia crónica, y embarazo y parto.
- **Cuidados.** Los de la familia y los de la persona que cura influyen en la curación.
- **Muerte.** Llega por la tabla de fondo, por estas causas o por las crisis, sin mostrarse de forma gráfica.
- **Crisis: decidido (0016 §2–5).**
  - Malas cosechas por el tiempo de cada año, más unos años terribles raros.
  - Hambre según lo que come cada persona.
  - Epidemias con causas y vías de contagio reales.
  - Violencia que sale de los conflictos.
- **Salud: provisionales P29–P32.**
  - El oficio se llama «curandera» o «curandero».
  - Sin sauna en Castrolandín.
  - La consulta en el camino, con contagio solo en las enfermedades infecciosas.
  - Sin tendencia por sexo, salvo en la asistencia a los partos.

## 10. Asentamientos: Castrolandín, Alto do Castro y la fundación de otros

**Decidido (0009):**
- **Situación de partida.** La partida empieza con la llegada a Castrolandín del grupo que sale de **Alto do Castro**, en la primavera del 300 a. C.
- **Alto do Castro.** Está asentado, es el principal socio y se simula entero, con las mismas reglas, aunque el jugador no lo dirija.
- **Otros vecinos.** Los demás vecinos están simplificados (0008 §1).
- **Fundar otro asentamiento** nace de la comunidad cuando hay presión: falta tierra o comida, hay tensiones o parejas jóvenes sin casa.
  - Un grupo propone marcharse.
  - El jugador puede animarlo, frenarlo o elegir el lugar, y decide con qué grupo se queda.
  - El nuevo asentamiento empieza como vecino aliado.

**Propuesta:**
- **Presión.** Se mide con indicadores visibles: comida por persona en el último año, tierra cultivable por casa, casas libres, parejas jóvenes sin casa y tensiones entre familias, que salen de las opiniones medias entre casas.
- **Quién se va.** El grupo que se marcha se forma por familias, no por personas sueltas. Es lo que ocurrió con la fundación de Castrolandín: familias enteras de Alto do Castro.
- **Población: decidido (0016 §1).** Unas 70 personas en total: unas 28 fundan Castrolandín y unas 42 quedan en Alto do Castro.
- **El destino de Alto do Castro** depende de la partida (provisional P25).

## 11. Conocimiento del entorno: el jugador estima, no lo sabe todo

**Decidido (0009):**
- **Lo que cambia con la caza.** Las poblaciones de animales cambian con la caza.
- **Lo que ve el jugador.** No ve las cifras reales, sino una **estimación** que depende de lo que han explorado las personas, de su experiencia y de lo que cazan.
- **Otros recursos.** Igual con la pesca, la recolección, la leña, los pastos y la piedra.

**Propuesta: cómo funciona.**
- **Lo que sabe cada persona.** Sabe qué zonas ha recorrido y cuándo. Por cada recurso guarda una estimación de abundancia y lo segura que está de ella, que sale de:
  - las **observaciones** de rastros y avistamientos al pasar por una zona;
  - las **capturas por esfuerzo**: cuántas piezas por salida, el indicador clásico de la ecología pesquera y cinegética.
- **La experiencia afina.** Un cazador experto interpreta mejor los rastros, así que su estimación se acerca más a la realidad.
- **Lo que sabe el castro.** Junta lo que saben sus miembros, porque se cuentan las cosas. Es lo que ve el jugador como organizador, con una **horquilla** ("ciervos en el monte de Cequeril: entre 15 y 40") que se estrecha con más exploración.
- **Si cazan de más.** Las capturas por salida bajan y los rastros escasean, de modo que el castro lo nota antes de que la presa desaparezca. Pero si nadie explora, nadie lo sabe.

## 12. Qué ve y qué hace el jugador

**Decidido (visión, 0004):** el jugador alterna en cualquier momento entre **organizador** (vista de gestión) y una **persona concreta**, que sigue sujeta a las mismas reglas que el resto.

**Propuesta: como organizador, el jugador**
- ve el estado del castro: población, comida, oficios, salud, presiones y estimaciones de recursos;
- consulta a cada persona: ficha con familia, necesidades, ánimo, rasgos, habilidades, relaciones y recuerdos;
- propone sin imponer, y cada propuesta tiene su coste de opinión:
  - quién aprende un oficio;
  - favorecer una unión;
  - animar o frenar a un grupo que quiere marcharse;
  - dónde explorar, cazar o roturar;
- lee el registro de sucesos y las biografías, que explican lo que pasa.

**La interfaz concreta se consulta aparte.** Las capturas de `../capturas/maqueta/` son una maqueta técnica, no un diseño de interfaz.

## 13. Pendiente y siguiente

**Ya decidido o aplicado (15-12):**
- tamaño de Alto do Castro y crisis (0016);
- costumbre de los nombres (0015 §1);
- oficios del prototipo (P33);
- salud (P29–P32);
- calendario de la escanda y doble cosecha (P27 y P28).

**Sigue abierto, de rumbo (`../decisiones/pendientes.md`):**
- nombre de la cultura (pregunta 2);
- mapa de habilidades (pregunta 4);
- mitología y especialistas religiosos (pregunta 9).

**Trabajo, alimentación y animales (H1.5).** Su primera versión mínima, lo justo para un año jugable, está en [`un-ano-en-castrolandin.md`](un-ano-en-castrolandin.md) §3.6–3.8 y §4.4. El documento completo de H1.5 sigue pendiente.

## 14. Plan técnico (para el estudio; el director no necesita leerlo)

| Pieza | Qué hace | Datos |
|---|---|---|
| Asentamientos | Varios asentamientos con sus personas; parentesco y parejas entre ellos; fundación por fisión | `data/` de la situación de partida (Castrolandín y Alto do Castro) |
| Necesidades | Niveles diarios por persona y efectos | `data/necesidades.json` (ampliable) |
| Ánimo y emociones | Ánimo, emociones con intensidad y olvido, recuerdos | `data/emociones.json` |
| Personalidad | 5 ejes heredados en parte; rasgos visibles derivados | `data/rasgos.json` |
| Habilidades y oficios | Experiencia, niveles, aprendizaje con maestro, reparto por estación | `data/habilidades.json`, `data/oficios.json` |
| Relaciones | Opinión y recuerdos entre personas que se conocen | — |
| Conocimiento | Zonas exploradas y estimaciones por recurso con su incertidumbre | — |

Cada pieza sigue las reglas de `.claude/rules/tecnico.md`:
- determinismo, guardar y cargar, robustez y prueba de oro;
- lógica con enteros y coma fija;
- azar por flujos.

El criterio de H1.3 (pruebas de cada regla y de determinismo) se comprueba con el informe de simulación, que mostrará además necesidades, ánimo, oficios y maestría.
