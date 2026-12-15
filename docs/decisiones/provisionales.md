# Decisiones provisionales (de detalle)

Desde la decisión [0020](0020-ronda-8-rumbo-del-estudio.md) §2, en lo de detalle el estudio aplica su recomendación (★) sin esperar al director y la anota aquí. El director puede cambiar cualquiera cuando la vea en juego: basta con decir el número y la opción.

Cada entrada lleva:
- qué se eligió y qué otras opciones había;
- dónde se nota en el juego;
- cómo se cambia (normalmente, un dato de `data/`);
- la decisión o el documento de origen.

Las de rumbo no van aquí: van a `pendientes.md`, con 5 preguntas por ronda como máximo.

| N.º | Fecha | Decisión provisional (★) | Otras opciones | Dónde se nota | Cómo se cambia | Origen |
|---|---|---|---|---|---|---|
| P1 | 2026-12-15 | Las canciones y la música van sin letra inteligible | Letras en castellano | Fiestas y banquetes | Diseño de sonido | 0020 §4 |
| P2 | 2026-12-15 | Habla en castellano sobrio, sin modernismos ni giros de otras épocas o culturas, con guía de Iria | Castellano actual sin filtro | Diálogos y textos | Guía de habla | 0020 §5 |
| P3 | 2026-12-15 | Las multitudes y las voces lejanas van sin palabras inteligibles; las conversaciones cercanas, en castellano | Todo en castellano | Ambiente sonoro | Diseño de sonido | 0020 §5 |

### Clasificadas por Roi el 15-12-2026 (0020 §2)

Salen de `pendientes.md` («Para rondas siguientes») y de las «Preguntas para el director» de `docs/historia/`. Marcas:
- **«Datos · @Antía»:** al aplicarla hay que cambiar o crear un archivo de `data/`, con `"provisional": true` junto a la certeza.
- **«Revisa @Iria»:** toca una interpretación histórica o una fuente sin verificar, así que Iria la mira antes de que entre en `main`.

**Tiempo de cada año** (`docs/historia/04-hierro-castreno/tiempo-anual-y-cosechas.md`, preguntas 1–5):

| N.º | Fecha | Decisión provisional (★) | Otras opciones | Dónde se nota | Cómo se cambia | Origen |
|---|---|---|---|---|---|---|
| P4 | 2026-12-15 | El jugador no ve el tiempo que viene: ve señales de fiabilidad limitada (lo que ya ha pasado este año y lo que temen los mayores), en palabras en la vista de persona y como horquilla de riesgo en la de organizador. El saber de los mayores, como [RECONSTRUCCIÓN] | Nada hasta que ocurre; una previsión numérica (anacrónica) | Resumen de estación y asambleas; aviso del dilema de la siega | Textos y reglas de la señal de riesgo | `tiempo-anual-y-cosechas.md`, pregunta 1; aplica 0009 y 0017 §4 (estimaciones, no cifras) |
| P5 | 2026-12-15 | El mismo tiempo para toda la comarca, con diferencias locales: hondonadas con más heladas, granizo en unas parcelas y no en otras, distinta mezcla de cultivos | Tiempo independiente en cada castro; idéntico sin diferencias | Cosechas de Castrolandín y Alto do Castro; la ayuda entre castros vale menos en un año malo general | Parámetro del generador · Datos · @Antía (`data/clima.json`, nuevo) | Ídem, pregunta 2 |
| P6 | 2026-12-15 | Rachas de años malos con persistencia moderada: un año lluvioso se repite en un 43 % de los casos (rango 30–55 %) | Años independientes; ciclos de unos 8 años (sin verificar) | Secuencias de años malos; valor de las reservas de varios años | Datos · @Antía (`data/clima.json`) | Ídem, pregunta 3; 1708–1711 y 1768–69 |
| P7 | 2026-12-15 | Los años fríos con fecha conocida (por ejemplo, el 43–42 a. C., tras la erupción del Okmok) son sucesos del director de eventos con efecto moderado y la incertidumbre explicada en el códice. Se aplica cuando exista el director de eventos (Fase 7) y solo si se verifica la fuente | No: solo el tiempo sorteado | Partidas que lleguen a esos años | Datos del director de eventos · Revisa @Iria. La fecha del Okmok (comienzos del 43 a. C.) y el frío del 43–42 a. C. son de McConnell et al. 2020 (*PNAS* 117: 15443–15449), no de Sigl et al. 2015, que da la relación general entre erupciones y veranos fríos; las dos, hoy [SIN VERIFICAR] (solo extracto y Wikipedia), y su efecto en Galicia no está documentado | Ídem, pregunta 4; `paleoambiente.md` (fecha fija, ventana o desactivable). Revisada por Iria, 16-12: fuente corregida; vale si se verifica |
| P8 | 2026-12-15 | «Mala cosecha grave» es una cosecha por debajo del 60 % de la normal, solo en los informes y las pruebas automáticas; el hambre sale de la comida de cada casa (0016 §3) y dos años malos seguidos actúan a través de las reservas agotadas | La definición de `crisis-demograficas.md` (menos de la mitad o dos seguidas); sin clases | Informes y comprobaciones; el jugador no la ve como regla | Umbral en `tools/` y en las pruebas | Ídem, pregunta 5 |

**Ganado** (`docs/historia/04-hierro-castreno/ganado-rebanos-y-manejo.md`, preguntas 1–5 y ajustes del calendario):

| N.º | Fecha | Decisión provisional (★) | Otras opciones | Dónde se nota | Cómo se cambia | Origen |
|---|---|---|---|---|---|---|
| P9 | 2026-12-15 | Animal a animal en Castrolandín y Alto do Castro; rebaños por edad y sexo en los vecinos lejanos, que pasan a individuos al acercarse (el mismo nivel de detalle que las personas). En el prototipo «Un año en Castrolandín», recuentos por casa como paso intermedio | Animal a animal en todas partes; rebaños en todas partes con fichas solo para los notables | Fichas de animales y coste de cálculo | Nivel de detalle del núcleo | Pregunta 1; visión (simulación por niveles de detalle), 0008 §6 |
| P10 | 2026-12-15 | Lo que frena el rebaño es la comida (fertilidad según el forraje; mortalidad por invierno, lobo y enfermedad) y el sacrificio del excedente cada otoño | Un tope de animales por casa; que el jugador decida cada sacrificio | Tamaño de los rebaños; matanza y selección de otoño | Datos · @Antía (`ganado_ciclo.json`, `economia.json`) | Pregunta 2; 0016 (crisis por causas, no por sorteo) |
| P11 | 2026-12-15 | Cada casa decide qué sacrifica y para qué cría (carne, leche, trabajo o lana) según su situación y el carácter de su cabeza. El gestor lo propone en la asamblea o a una casa, e insiste con coste de opinión; en la vista de persona, decide con sus propios animales. Ajustada a 0018 §10: la ★ original decía «proponer o fijar», y «fijar» pasa a «proponer e insistir» | Cada casa sin intervención; el jugador animal a animal | Asamblea de otoño; selección y matanza | Reglas de la asamblea | Pregunta 3; 0018 §10 |
| P12 | 2026-12-15 | El organizador ve recuentos por casa (vacas, terneros, bueyes, ovejas…) y avisos (parto, enfermedad, pérdida). Al pinchar, ficha con la edad aproximada y la salud como la vería un pastor. Los animales importantes (bueyes, toros, la vaca de una dote) pueden tener nombre | Ficha completa de todo; solo totales por especie | Interfaz del organizador | Interfaz | Pregunta 4 |
| P13 | 2026-12-15 | El robo de ganado sale de incursiones del sistema de conflictos: el riesgo depende de dónde duerme el ganado, de los perros y la guarda, de la distancia y de la relación con el vecino. Los animales robados siguen existiendo en el otro castro y se pueden reconocer, recuperar o pactar | Un suceso al azar que resta animales; fuera hasta la fase de guerra | Conflictos con los vecinos (H1.6) | Diseño de conflictos | Pregunta 5; desarrolla 0016 §5 |
| P14 | 2026-12-15 | Partos de ovejas y cabras en marzo–abril (no en febrero) y partos del vacuno en marzo–mayo, según la ficha del ganado. Los de las yeguas, cuando haya datos del caballo | Dejar febrero; sin partos del vacuno en el calendario | Calendario del ganado; leche y crías en primavera | Datos · @Antía (`calendario.json`: `partos_ovicaprinos` y una tarea nueva) · Revisa @Iria | `pendientes.md` (ajustes del calendario); `ganado-rebanos-y-manejo.md`, tablas de partos. Revisada por Iria, 16-12 |
| P15 | 2026-12-15 | Quitar «heno» del nombre de `ganado_al_abrigo`, porque el heno prerromano no está documentado: el ganado al abrigo come paja, ramón y la hierba de `corte_de_hierba_y_ramon`, que sigue como [RECONSTRUCCIÓN] marcada | Heno como práctica normal; sin forraje cortado | Forraje de invierno | Datos · @Antía (`calendario.json`) · Revisa @Iria | `pendientes.md` (ajustes del calendario). Revisada por Iria, 16-12 |

**Caza y pesca** (`docs/historia/04-hierro-castreno/caza-pesca-metodos-y-poblaciones.md`, preguntas 3, 6, 8, 10, 11 y 12; el arco, pregunta 2, es de rumbo y sigue en `pendientes.md`):

| N.º | Fecha | Decisión provisional (★) | Otras opciones | Dónde se nota | Cómo se cambia | Origen |
|---|---|---|---|---|---|---|
| P16 | 2026-12-15 | Honda solo para pastores y caza menor (aves, liebre), como [RECONSTRUCCIÓN]: no se conserva, así que no encontrarla es lo esperable | Fuera; arma general de caza y guerra | Caza menor y pastoreo | Datos de métodos de caza · Datos · @Antía | Pregunta 3 |
| P17 | 2026-12-15 | El prestigio de cazador sale de lo que ve la comunidad (piezas grandes, batidas que dirige, carne que regala) y puede no coincidir con su habilidad | Prestigio igual a habilidad; la caza no da prestigio | Prestigio y opinión | Reglas de prestigio | Pregunta 6 (los hadza, Stibbard-Hawkes et al. 2018) |
| P18 | 2026-12-15 | Lo que cada cazador sabe de la fauna se comparte al hablar, con la duda y el sesgo de quien lo cuenta; un rumor puede equivocarse | Cada uno sabe lo suyo; todos lo saben todo al instante | Estimaciones de la fauna | Reglas de conocimiento | Pregunta 8; encaja con 0012 §6 (lo que le contaron) |
| P19 | 2026-12-15 | Heridas en todos los métodos de caza, leves y graves por separado, según la presa, el método y la maestría; el jabalí acorralado, el caso más peligroso | Solo en la caza mayor; sin heridas | Salud de los cazadores | Datos · @Antía (tabla de riesgos, equilibrio) | Pregunta 10 |
| P20 | 2026-12-15 | Sin pesqueiras de piedra en ninguna época del juego: la única datación es de poco después del 700 d. C. | Construibles como reconstrucción; normales | Construcción y pesca | Catálogo de construcción | Pregunta 11 |
| P21 | 2026-12-15 | El peso de la pesca de río en la dieta sale de las poblaciones y del trabajo de pesca, con un objetivo de calibración del 0,3–1 % de la energía | Bajarlo a un 0,5 % fijo; mantener el 1 % fijo | Dieta | Objetivo en las pruebas | Pregunta 12 |

**Crisis** (`docs/historia/04-hierro-castreno/crisis-demograficas.md`, «Para el director» 4 y 6, y la nota de los vecinos):

| N.º | Fecha | Decisión provisional (★) | Otras opciones | Dónde se nota | Cómo se cambia | Origen |
|---|---|---|---|---|---|---|
| P22 | 2026-12-15 | Ante una epidemia, cuidados y, además, evitar a los enfermos y a los visitantes, con coste social ([RECONSTRUCCIÓN]: es un comportamiento humano general, sin datos castreños). Convive con la «consulta en el camino» de Estrabón (P31). Se concreta tras la investigación de epidemias (0016 §4) | Solo cuidados; nada | Epidemias | Diseño de salud · Revisa @Iria | Pregunta 4. Revisada por Iria, 16-12 |
| P23 | 2026-12-15 | Todas las relaciones entre crisis, estaciones y natalidad (hambre de abril a julio, epidemias de verano, más riesgo de epidemia tras una mala cosecha grave, crisis de distinta fuerza en castros vecinos, menos concepciones y bodas durante la crisis y rebote después), como objetivos de calibración que deben salir de las causas, no como reglas sueltas | Solo las estacionales; ninguna | Demografía en años malos | Objetivos en el informe de simulación | Pregunta 6; 0016 |
| P24 | 2026-12-15 | Los vecinos simplificados también sufren crisis, en versión agregada: el mismo tiempo de la comarca (P5) y epidemias que llegan por los contactos (0016 §4), para que pidan o presten ayuda | Sin crisis en los vecinos simplificados | Ayuda entre castros; contagios | Diseño de vecinos | Nota final de «Lagunas» |

**Otras de la cola de `pendientes.md`:**

| N.º | Fecha | Decisión provisional (★) | Otras opciones | Dónde se nota | Cómo se cambia | Origen |
|---|---|---|---|---|---|---|
| P25 | 2026-12-15 | El destino de Alto do Castro depende de la partida (presión, crisis, atractivo de Castrolandín), con el abandono real hacia el cambio de era como desenlace probable y explicado en el códice. Se aplica con el director de eventos (Fase 7) | Que ocurra siempre hacia esa fecha; que no se abandone nunca | Partidas largas | Director de eventos | `castros/alto-do-castro.md` §7; sigue la visión (la partida diverge y los sucesos llegan cuando son coherentes) |
| P26 | 2026-12-15 | Los sacrificios y ritos violentos que citan las fuentes clásicas van solo al códice, con su grado de certeza, como ya se hizo con la pena de muerte | Como suceso raro sin mostrarlo; omitirlos | Códice | Códice | `guerra-creencias-y-comercio.md`, pregunta 1; precedente 0018 §7; `CLAUDE.md` (contenido) |
| P27 | 2026-12-15 | El calendario de la escanda asturiana (siembra en noviembre–diciembre, siega en agosto) se aplica en cuanto Iria lo verifique, sin volver a preguntar; hasta entonces sigue el calendario actual | Mantener siempre el actual | Fechas de siembra y siega del cereal principal | Datos · @Antía (`calendario.json`) · Revisa @Iria | `economia-dieta-y-calendario.md` (propuesta c). Revisada por Iria, 16-12 |
| P28 | 2026-12-15 | Sin doble cosecha en el interior (Castrolandín): sobreexplotaría la tierra (Teira-Brión 2022: 270). En los castros de la costa, opción arriesgada de la casa (mijo en junio en el campo recién segado), marcada [DEBATIDO] en el códice | Permitirla en todas partes; prohibirla en todas partes | Agricultura de la costa (con el mapa) | Datos · @Antía (`calendario.json` o `cultivos.json`, por zona) · Revisa @Iria | `economia-dieta-y-calendario.md` (propuesta b). Revisada por Iria, 16-12 |

**Salud y oficios** (`docs/historia/04-hierro-castreno/salud-medicina-y-curacion.md`, implicaciones 1, 6 y 7; `oficios-y-artesania.md`, implicación 1):

| N.º | Fecha | Decisión provisional (★) | Otras opciones | Dónde se nota | Cómo se cambia | Origen |
|---|---|---|---|---|---|---|
| P29 | 2026-12-15 | El oficio se llama «curandera» o «curandero». Nunca «druida» ni «chamán» | Términos de la etnografía gallega (*menciñeira*, *compoñedor*), como anacronismo evocador | Textos y fichas | Textos | Salud, implicación 1 |
| P30 | 2026-12-15 | Sin sauna en Castrolandín, porque no se conoce ninguna en la zona; la sauna, solo en las zonas y fases con base (grupo cantábrico del norte y Duero–Miño del sur, Hierro II y fase final) | Sauna en todos los castros | Construcción y salud | Catálogo de construcción | Salud, implicación 7 |
| P31 | 2026-12-15 | La «consulta en el camino» de Estrabón (III 3, 7): llevar a un enfermo a un camino da el consejo de quien pasó lo mismo, con riesgo de contagio solo en las dolencias infecciosas | Fuera; sin riesgo de contagio | Salud y epidemias | Diseño de salud · Revisa @Iria | Salud, implicación 6. Revisada por Iria, 16-12: en el códice, [CONSENSO sobre el texto] / [DEBATIDO su valor], porque es un tópico etnográfico (Estrabón XVI 1, 20 cuenta lo mismo de los babilonios; `salud-medicina-y-curacion.md` §2.1) |
| P32 | 2026-12-15 | Quien cura no tiene tendencia por sexo, salvo en la asistencia a los partos (tendencia femenina), como tendencia y no como regla (0008) | Sin ninguna tendencia; tendencia femenina en todo | Reparto del oficio | Datos · @Antía (tendencias de oficios) · Revisa @Iria | `pendientes.md` (salud). Revisada por Iria, 16-12 |
| P33 | 2026-12-15 | Oficios del prototipo: con aprendizaje, metalurgia, alfarería a mano, construcción y la persona que cura; tareas domésticas con habilidad, hilado y tejido (solo lana), cestería y cordelería, curtido, molienda y conservas; de fuera, un orfebre que visita muy de vez en cuando, la sal por intercambio y el torno rápido solo en la fase final. Se enseña con el mapa de habilidades | Otra lista | Oficios y habilidades | Datos · @Antía (`oficios.json`, futuro) | Oficios, implicación 1 |

**«Un año en Castrolandín»** (`docs/diseno/un-ano-en-castrolandin.md`; todo se ve en la demo del prototipo):

| N.º | Fecha | Decisión provisional (★) | Otras opciones | Dónde se nota | Cómo se cambia | Origen |
|---|---|---|---|---|---|---|
| P34 | 2026-12-15 | El año se para en cuatro asambleas (el día siguiente a la llegada y en el solsticio de verano, el equinoccio de otoño y el solsticio de invierno), en los dilemas (como mucho cinco paradas al año, nunca el mismo dilema para la misma casa en 60 días) y en el balance | Asamblea mensual; solo dilemas; parar cuando quiera el jugador | Ritmo del prototipo | Datos · @Antía (`asamblea.json`, nuevo) | Diseño §2.1 y §3.4; 0020 §1 |
| P35 | 2026-12-15 | Hasta tres propuestas por asamblea, elegidas de un catálogo por estación, cada una con tres o cuatro opciones cerradas y siempre con «lo que harían sin ti» a la vista | Propuestas abiertas con cifras; sin límite | Asambleas | Datos · @Antía (`asamblea.json`) | Diseño §2.3 y §3.3 |
| P36 | 2026-12-15 | Peso de cada casa de 1 a 2,5 (edad del cabeza, prestigio y parientes; ninguna baja de 1). Voz del jugador según la confianza media, hasta 0,4 veces la suma de los pesos. Insistir una vez por propuesta: la voz ×1,5, y cada casa en contra pierde de 5 a 15 puntos de confianza. La confianza de cada casa en el jugador es visible en palabras | Un solo indicador de opinión del castro; voz del jugador fija; confianza oculta | Asambleas y dilemas | Datos · @Antía (`asamblea.json`) | Diseño §3.2; concreta 0018 §4 y §10 |
| P37 | 2026-12-15 | La salida se preparó el invierno anterior: el 60–80 % del cereal de invierno ya sembrado cerca del nuevo castro, los campos de primavera labrados, las cabañas a medio hacer, comida para 16–20 semanas de media (±30 % entre casas), el 70 % del ganado medio por casa y una yunta cada 2–3 casas, como [RECONSTRUCCIÓN] | Llegar sin nada; seguir labrando el primer año los campos de Alto do Castro | Dificultad del primer año | Datos · @Antía (`partida_fundacion.json`, nuevo) · Revisa @Iria | Diseño §3.1. Revisada por Iria, 16-12: plausible como [RECONSTRUCCIÓN] si los campos son la parte de las tierras que cada familia ya trabajaba (a 750 m todo es el mismo término); falta explicar por qué duermen sin techo pudiendo dormir en Alto do Castro (petición a Roi). **Resuelto por Roi, 16-12** (diseño §3.1): los campos son la parte de las tierras que cada familia ya trabajaba, y las casas sin techo duermen en el castro viejo y suben cada día, con su coste (camino, apretura, paciencia del castro viejo y turnos de guarda del ganado en el cerro). Pendiente del visto bueno final de Iria |
| P38 | 2026-12-15 | Agenda de 3 franjas (mañana y tarde, que se reparten la jornada del mes, y una velada de 2–3 h junto al hogar), 12 actividades más «descansar», con códigos fijos, y 6 lugares más «fuera». Hilar se combina con pastorear, con cuidar o en la velada al 50 % de rendimiento, hasta que exista la maestría | Franjas por horas; más actividades; sin combinar | Lo que se ve y se oye en Unreal; horas de trabajo | Datos · @Antía (`actividades.json`, nuevo) | Diseño §3.5; 0015 §4 |
| P39 | 2026-12-15 | El organizador ve la comida de cada casa en semanas y como horquilla («unas 11–13 semanas»), según lo que dice la casa, no la cifra exacta | Cifra exacta; solo «bien» o «mal» | Resumen de estación | Interfaz | Diseño §2.2; aplica 0009 y 0017 §4 |
| P40 | 2026-12-15 | Cada casa tiene un carácter de dos ejes (prudente o atrevida; generosa o celosa de lo suyo), que hace de personalidad del cabeza hasta que exista el sistema de personas (0009 §2) | Sin carácter (todas iguales); la personalidad completa ya | Posturas en la asamblea y en los dilemas | Datos · @Antía (`asamblea.json`) | Diseño §3.2 |

**Habla y códice** (propuestas de Iria al escribir la guía de habla y el códice v0, 15-12; 0020 §5):

| N.º | Fecha | Decisión provisional (★) | Otras opciones | Dónde se nota | Cómo se cambia | Origen |
|---|---|---|---|---|---|---|
| P41 | 2026-12-15 | La guía de habla solo se aplica a lo que dicen las personas. La interfaz, la crónica y los informes son la voz del juego y siguen con «300 a. C.», meses romanos y metros | Aplicarla también a la interfaz | Diálogos frente a textos de interfaz | `docs/historia/guia-de-habla.md` | Iria, guía de habla |
| P42 | 2026-12-15 | En boca de la gente, los pueblos y lugares van en su forma documentada, sin castellanizar | Formas castellanas («ártabros», «Reburro, hijo de Camalo») | Diálogos | Guía de habla | Iria; corrige `pueblos-y-onomastica.md` |
| P43 | 2026-12-15 | La gente dice «el castro» y «el castro viejo», no Castrolandín ni Alto do Castro, porque esos nombres son de hoy y el antiguo no se conoce | Usar los nombres de hoy también en los diálogos | Diálogos | Guía de habla | Iria |
| P44 | 2026-12-15 | El códice está escrito en primera persona del plural («sabemos», «no sabemos») | Impersonal; en boca de un personaje | Todo el códice | `docs/codice/README.md` | Iria, códice v0 |

