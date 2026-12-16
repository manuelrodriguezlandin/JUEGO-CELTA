# Glosario

Términos técnicos e históricos que aparecen en la documentación y en los mensajes del estudio. Orden alfabético dentro de cada bloque. Se amplía en cada sesión.

## Términos técnicos

- **ADR / registro de decisiones:** documento corto en `docs/decisiones/` que explica una decisión importante, sus alternativas y su motivo.
- **API / interfaz C:** conjunto de funciones con las que un programa usa a otro. La nuestra (`c_api.h`) es la "puerta" por la que Unreal habla con el núcleo de simulación.
- **Biblioteca estática:** código ya compilado que se mete dentro de otro programa al construirlo (así el núcleo se mete dentro del juego de Unreal).
- **Blueprint:** sistema visual de programación de Unreal (cajas y cables). Lo usaremos poco: la lógica va en C++.
- **CI (integración continua):** servicio de GitHub que, cada vez que subimos cambios, compila y ejecuta las pruebas en Linux y Windows y avisa si algo se rompe.
- **CMake:** herramienta que describe cómo compilar el proyecto en cualquier sistema (Linux, Windows…).
- **DLL (biblioteca dinámica):** código compilado que va en un archivo aparte y el programa carga al arrancar. Es la alternativa a la biblioteca estática para meter el núcleo en Unreal (ADR 0045).
- **Hilo (de ejecución):** una tarea que el ordenador hace en paralelo con las demás. El núcleo corre en su propio hilo para que un día lento de simulación nunca congele la imagen (ADR 0041, 0045).
- **Plugin y módulo (Unreal):** un módulo es un trozo de código de Unreal con su propia receta de compilación (`.Build.cs`); un plugin agrupa módulos que se pueden activar o llevar a otro proyecto. El núcleo entra en Unreal por el plugin `GalSim`.
- **Subsistema (Unreal):** objeto que Unreal crea solo y vive mientras dura la partida. `UGalSimSubsystem` guarda la simulación y le da al resto del juego la fecha, la gente y las obras.
- **Commit / push:** guardar un conjunto de cambios en el historial (*commit*) y subirlo a GitHub (*push*).
- **Compilar:** traducir el código fuente a un programa ejecutable.
- **Determinista:** que con la misma semilla y las mismas órdenes produce exactamente el mismo resultado. Permite repetir una partida para encontrar un fallo.
- **Huella de estado (hash):** número que resume todo el estado del mundo; si dos simulaciones dan la misma huella, han llegado al mismo estado.
- **JSON:** formato de texto para datos (listas y campos con nombre), legible por personas y programas.
- **Lumen / Nanite:** tecnologías de Unreal 5 para iluminación global en tiempo real (Lumen) y geometría con millones de polígonos (Nanite).
- **MCP (Model Context Protocol):** protocolo para que un asistente de IA maneje herramientas externas; Unreal 5.8 trae un plugin experimental para conectarlo al editor.
- **Registro de sucesos:** diario interno de la simulación donde queda apuntado, con fecha, cada hecho notable (un nacimiento, una muerte, una disputa). Sirve para explicar por qué pasó algo y para escribir biografías e informes.
- **Tasa neta de reproducción:** número medio de hijas que deja cada mujer recién nacida, contando las que mueren antes de tener hijos. Si vale 1, la población se mantiene; por encima de 1 crece.
- **Motor (de juego):** programa base que dibuja, reproduce sonido y gestiona la interacción (aquí, Unreal Engine).
- **MSVC:** el compilador de C++ de Microsoft, el que usa Unreal en Windows.
- **Núcleo de simulación:** el "cerebro" del juego (personas, economía, política, historia), independiente de los gráficos; se puede ejecutar sin pantalla.
- **Niveles de detalle (LOD):** simular o dibujar con más precisión lo que está cerca de la atención del jugador y de forma resumida lo lejano.
- **Prueba automática:** pequeño programa que comprueba que una parte del código hace lo que debe; se ejecutan todas en cada cambio.
- **Rama (branch):** línea de trabajo paralela en git; `main` es la principal y siempre debe funcionar.
- **Demografía de fondo:** nacimientos y muertes «normales» de una población, sin crisis (hambres, epidemias, guerras). Las crisis se suman aparte.
- **Esperanza de vida al nacer (e0):** años que vive de media un recién nacido. En la Edad del Hierro rondaría los 25, sobre todo por la altísima mortalidad infantil: quien llegaba a adulto solía vivir hasta los 45–50.
- **Semilla:** número que inicializa el azar de una partida; la misma semilla repite el mismo azar.
- **Sanitizers (detectores):** modos de compilación que vigilan errores de memoria y operaciones indefinidas mientras corren las pruebas.
- **Flujo de azar:** serie de números al azar reservada a una cosa concreta (por ejemplo, el nombre de una persona). Como cada cosa tiene su flujo, añadir un sistema nuevo no cambia el azar de los demás: con nombres o sin ellos nacen y mueren las mismas personas.
- **Prueba de oro:** prueba que guarda la huella exacta de una partida de referencia; si cambia sin querer en algún ordenador, la prueba avisa.
- **Asentamiento (en el núcleo):** cada poblado que existe en la simulación (por ahora, Alto do Castro y Castrolandín). Cada persona vive en uno y puede mudarse a otro, por ejemplo al formar pareja; la mudanza queda en el registro de sucesos.
- **Situación de partida:** cómo está el mundo el primer día de la partida. En *Lethes* se simulan antes unas décadas de Alto do Castro para que las familias, edades y parentescos sean creíbles, y después sale el grupo que funda Castrolandín.
- **Cargador y validador de datos:** el cargador es la parte del núcleo que lee un archivo de `data/` y rechaza lo que no tenga sentido; el validador (`tools/validar_datos.py`) comprueba lo mismo, y además las fuentes y la certeza, en cada cambio.
- **Matriz de Leslie (modelo por edades):** forma de calcular cómo crece una población contando cuántas hembras hay de cada edad, cuántas crías tiene cada edad y cuántas sobreviven de un año al siguiente. Con ella sale el crecimiento anual de cada rebaño en `docs/informes/ganado.html`.
- **Ciclo de vida (del ganado):** los datos biológicos de cada especie: gestación, edad del primer parto, partos al año, crías por parto, hasta qué edad cría, edad máxima y mortalidad. Están en `data/ganado_ciclo.json`.
- **Porción vertical (*vertical slice*):** un trozo pequeño del juego terminado de punta a punta, con gráficos, sonido y mecánicas finales (aquí, Castrolandín y su entorno con el grupo fundador durante un año), para comprobar que todo encaja antes de crecer.
- **Fotogrametría:** técnica que convierte cientos de fotos de un objeto real (una piedra, un muro) en un modelo 3D con su textura; así se "escanea" la piedra de un castro.
- **Función pura:** cálculo que da siempre el mismo resultado con los mismos datos y no guarda nada; el tiempo de cada día (lluvia, helada, calor) se calcula así y no hace falta guardarlo en la partida (ADR 0049).
- **MetaHuman:** herramienta de Epic Games para crear personas digitales muy realistas (cara, cuerpo, pelo y animación) dentro de Unreal.
- **PCG (generación procedural de Unreal):** herramienta de Unreal que reparte plantas, piedras y objetos por el terreno siguiendo reglas (pendiente, altura, distancia al río), en vez de colocarlos uno a uno.
- **Quixel Megascans / Poly Haven:** bibliotecas de rocas, suelos, plantas y objetos escaneados de la realidad con fotografía. Megascans se distribuye en Fab, la tienda de Epic; Poly Haven es CC0, libre del todo.
- **Mapa (o árbol) de habilidades:** esquema de las ventajas que una persona puede ir eligiendo a medida que sube de nivel en un oficio o habilidad; cada elección abre unas y cierra otras.
- **Modelo epidemiológico SEIR:** forma clásica de simular una epidemia contando a cada persona como susceptible (puede enfermar), expuesta (contagiada, aún sin síntomas), infectada (enferma y contagiosa) o recuperada (curada, con o sin inmunidad). En *Lethes* se aplicará persona a persona, con los contactos reales de la simulación.

## Términos del estudio y de diseño

- **Agenda por franjas:** lo que hace cada persona en cada parte del día (mañana, tarde, noche): una actividad en un lugar. Es la base para que el juego sepa dónde está cada cual y qué se ve y se oye.
- **Artefacto (página privada):** página web que Claude publica en la cuenta del director, visible solo para él salvo que la comparta. Así se publica la oficina del estudio.
- **Bucle de juego:** lo que el jugador hace una y otra vez (mirar, decidir, ver la consecuencia, volver a decidir). Sin él, la simulación es «un acuario que se mira».
- **Sondeo:** consulta de solo lectura que dice qué votaría cada casa de una propuesta y qué saldría, sin cambiar nada; coincide con la votación del día siguiente.
- **Norma aprobada:** propuesta que la asamblea aprobó (entera o con rebaja). En la etapa 2 del prototipo se guarda y se enseña, pero aún no se cumple.
- **Cola de órdenes:** lista de lo que el jugador pide al mundo (por ejemplo, proponer en la asamblea sembrar más mijo), que el núcleo atiende en orden y de forma reproducible.
- **Departamento / subagente:** cada miembro del estudio (Antía, Xoán, Uxía, Roi e Iria) es un asistente de IA con su ficha en `.claude/agents/`, que Breogán convoca para una tarea concreta.
- **Línea directa:** forma de que el director hable con un departamento concreto escribiendo su nombre en el chat («Iria: …»); Breogán le pasa el mensaje literal y devuelve la respuesta sin filtrar.
- **LUFS:** unidad de volumen percibido del sonido; sirve para que todos los sonidos del juego suenen a un nivel parecido.
- **CC0 y CC BY:** licencias libres de Creative Commons. CC0 es dominio público (se puede usar sin citar); CC BY obliga a citar al autor. Las NC (no comercial), ND (sin obras derivadas) y Sampling+ no valen para el juego.
- **Walla:** murmullo de gente grabado para que no se entiendan las palabras; es como sonarán las voces lejanas del castro.
- **Memoria del agente:** archivo `MEMORY.md` de cada departamento en `.claude/agent-memory/`, que se carga solo al convocarlo; ahí recuerda lo que el director le dijo y lo que aprendió en otras sesiones.
- **Nivel de esfuerzo:** cuánto «piensa» un agente de IA antes de responder (bajo, medio, alto…). Más esfuerzo da más calidad en lo difícil, pero gasta más créditos; por eso se ajusta a cada tarea.
- **Oficina:** página en pixel art con el estado de cada departamento, el tablón y las preguntas para el director (`oficina/`).
- **Productor:** Breogán, el papel de la sesión principal: reparte el trabajo, modera, integra y es el único que habla con el director.
- **Tablón:** `docs/tablon.md`, donde los departamentos publican lo que hacen, lo que ven bien y mal, y lo que piden a los demás.
- **Tarea programada:** orden que se lanza sola a una hora fija. La del estudio («Estudio: continuar Lethes») retoma el trabajo cada 2 horas, también cuando se renueva el uso.
- **Veto histórico:** derecho de Iria a frenar cualquier cosa con un anacronismo hasta que se corrija o el director la apruebe como licencia creativa.

## Términos históricos y arqueológicos

- **a. C. / d. C.:** antes / después de Cristo. En el código se usa numeración astronómica (0 = 1 a. C.).
- **Antecastro:** recinto adosado a un castro, fuera de su recinto principal.
- **Aquae Celenae (*Aquis Celenis*):** «las aguas de los cilenos», parada de una vía romana del Noroeste que suele situarse en Caldas de Reis, a unos 8 km de Castrolandín.
- **Arracada:** pendiente de oro castreño. A veces el nombre se reserva para los que llevan una pieza que se sujeta por encima de la oreja.
- **Bronce Final atlántico:** última fase de la Edad del Bronce en la fachada atlántica europea (aprox. s. XII–VIII/VII a. C.), con intensos intercambios de objetos metálicos por mar.
- **Calcolítico:** "Edad del Cobre", transición entre el Neolítico y el Bronce, con la primera metalurgia (aprox. III milenio a. C. en el Noroeste; fechas por afinar en la biblia histórica).
- **Capori:** pueblo del Noroeste que citan Plinio y Ptolomeo, al norte de los *Cileni*, hacia la zona de Lugo.
- **Castellum / castella:** término latino con el que las inscripciones de época romana designan comunidades castreñas; en el Noroeste se abrevia con el signo "Ↄ".
- **Castro:** poblado fortificado de la Edad del Hierro del Noroeste, normalmente en un alto, con murallas, fosos y parapetos.
- **Cazoleta (de petroglifo):** hoyuelo redondo grabado en la roca, el motivo más común de los petroglifos gallegos.
- **Celtici (célticos):** pueblos que los autores romanos (Mela, Plinio, Estrabón) llaman «célticos» en la costa del Noroeste. No es el nombre de toda la cultura castreña (0024 §2).
- **Cileni (cilenos):** pueblo del Noroeste que citan Plinio y Ptolomeo (ss. I–II d. C.) en la comarca de Caldas. Castrolandín estaría «en tierra de los *Cileni*» en época romana; antes de Roma es reconstrucción.
- **Civitas / civitates:** unidad político-territorial romana que agrupaba a varias comunidades.
- **Conchero:** acumulación de restos de conchas y otros desechos de alimentación, muy útil para estudiar la dieta.
- **Conventus:** circunscripción administrativa y judicial romana; en Galicia, el *Lucensis* (Lugo) y el *Bracarensis* (Braga).
- **Cuenta «de ojos»:** cuenta de vidrio de colores con círculos que parecen ojos, llegada por el comercio mediterráneo (ss. V–III a. C.).
- **Epigrafía:** estudio de las inscripciones antiguas (lápidas, aras, tésseras).
- **Escanda (trigo vestido):** trigo antiguo cuyo grano sale de la espiga con su cascarilla y hay que descascarillarlo; su paja larga sirve para techar.
- **Etnónimo:** nombre de un pueblo (por ejemplo, ártabros, grovios, célticos).
- **Fíbula:** broche de metal, con resorte y aguja, para sujetar la ropa.
- **Fusayola:** pieza de barro o piedra con un agujero que da peso y giro al huso para hilar.
- **Glasto (*Isatis tinctoria*):** planta de la que se saca tinte azul; en Galicia, sin verificar para la Edad del Hierro.
- **Gualda (*Reseda luteola*):** planta de la que se saca tinte amarillo; en Galicia, sin verificar para la Edad del Hierro.
- **Hierro I, Hierro II y fase final:** las tres etapas de la cultura castreña: c. ss. IX–V a. C., ss. V–II a. C. y ss. II a. C. – I d. C. (con matices según la zona).
- **Hórreo:** granero elevado sobre pies típico de Galicia. Hay un texto romano que habla de graneros elevados (Varrón), pero en los castros no está documentado: no aparece en el juego del Hierro.
- **Itinerario de Antonino:** lista romana de rutas con sus paradas y las millas entre ellas (s. III d. C.). Es la fuente de *Aquis Celenis*.
- **Mámoa:** túmulo funerario megalítico del Neolítico gallego, a menudo con un dolmen (*anta*) dentro.
- **Mansión (*mansio*):** parada de una vía romana, con alojamiento y cambio de caballos.
- **Manteado:** capa de barro que se echa sobre un entramado de varas para hacer paredes o tapar huecos.
- **Oppidum / oppida:** gran asentamiento fortificado de carácter protourbano; en el Noroeste, los grandes castros del sur (Santa Trega, San Cibrao de Las, Briteiros, Sanfins).
- **Onomástica:** estudio de los nombres propios de persona (antroponimia) y de lugar (toponimia).
- **Paleoambiente:** clima, vegetación, fauna y paisaje del pasado, reconstruidos con polen, sedimentos, turberas, restos animales, etc.
- **Palloza:** casa redonda tradicional de piedra con techo de paja de la montaña de Lugo y León; su relación con la casa castreña es discutida.
- **Pesa de telar:** pieza de barro que cuelga de los hilos del telar vertical para tensarlos.
- **Petroglifo:** grabado al aire libre sobre roca; en Galicia, sobre todo de la Edad del Bronce (combinaciones circulares, ciervos, armas).
- **Puñal de antenas:** puñal de hierro del Hierro II cuya empuñadura acaba en dos remates curvados, como antenas.
- **Reciprocidad (generalizada, equilibrada y negativa):** formas de dar y devolver que describe el antropólogo Marshall Sahlins: entre los más cercanos se da sin llevar la cuenta; con los vecinos, se devuelve lo mismo en un plazo; con los extraños, cada uno intenta sacar ventaja. El juego la usa como analogía para pedir ayuda en primera persona.
- **Rubia silvestre (*Rubia peregrina*):** planta autóctona del Atlántico cuyas raíces dan tinte rojo; distinta de la rubia cultivada, que no se usa en el juego.
- **Sarga:** tejido en el que los hilos forman diagonales (como la tela vaquera); junto con el tafetán, el más común en los textiles de la Edad del Hierro europea.
- **Sayo (*sagum*):** capa grande de lana gruesa, prendida al hombro, que según Estrabón llevaban los hombres del norte y que de noche servía de manta.
- **Sogueado:** motivo decorativo en piedra que imita una cuerda retorcida, propio de la fase final y del sur.
- **Telar vertical de pesas:** telar apoyado en la pared en el que los hilos verticales (la urdimbre) se tensan con pesas de barro colgadas.
- **Teónimo:** nombre de una divinidad (por ejemplo, Bandua, Cosus, Nabia, Reve).
- **Torques:** collar rígido de oro u otro metal, característico de la orfebrería castreña.
- **Arqueobotánica:** estudio de los restos de plantas (semillas, frutos, carbones) de los yacimientos; dice qué se cultivaba y recogía. Por ejemplo, los contenedores de As Laias (Ourense) guardaban bellota, haba y guisante.
- **Filiación:** forma de indicar de quién es hijo alguien en una inscripción (*Nicer, hijo de Clutosus*). Muestra que padres e hijos podían llamarse igual o distinto.
- **Licencia creativa:** algo del juego que se aparta a sabiendas de lo que se sabe de la historia, por una decisión del director o por una regla del proyecto, y que el códice explica al jugador. Por ejemplo, que nadie forme pareja antes de los 18 años.
- **Croa:** recinto principal de un castro, en lo alto, rodeado por las defensas; fuera pueden quedar terrazas y antecastros.
- **Datación por carbono 14 (C-14):** método que fecha restos orgánicos (carbón, madera, hueso) por la desintegración del carbono 14. Da una edad "convencional" en años BP (antes de 1950) que hay que **calibrar** para pasarla a años de calendario; el resultado es un intervalo (por ejemplo, 410–370 a. C. con un 95 % de probabilidad, "2 sigma").
- **Fase de ocupación:** periodo en que un yacimiento estuvo habitado, separado de otros por abandonos, reformas o cambios en los materiales. Alto do Castro tiene tres.
- **Memoria de excavación:** informe completo de una excavación arqueológica, con lo encontrado capa a capa, los materiales y las fechas.
- **Molino de vaivén (o barquiforme):** piedra plana sobre la que se muele el grano moviendo otra piedra adelante y atrás; el **molino circular** (rotatorio), que gira, llega más tarde y es raro antes de los ss. I a. C.–I d. C.
- **Umbo:** pieza de metal abombada en el centro de un escudo, que protege la mano.
- **UTM y datum:** las coordenadas UTM dan la posición en metros hacia el este (x) y hacia el norte (y) dentro de un huso (Galicia está en el 29 y, por el este, en el 30). El datum es el modelo de la Tierra que se usa; entre el antiguo ED50 y el actual ETRS89 hay unos 200 m de diferencia.
- **Casa y compañía:** fórmula de las escrituras gallegas de los ss. XVII–XIX: el hijo o la hija que se queda a vivir con los padres y los cuida recibe a cambio una parte mayor de la herencia. Es una analogía moderna, no un dato del Hierro.
- **Familia troncal:** casa en la que conviven los padres con un solo hijo o hija casado, que heredará la casa; los demás hermanos se van. Frente a ella, la familia nuclear (padres e hijos solteros).
- **Matrilocalidad / patrilocalidad:** costumbre de que la pareja, al unirse, vaya a vivir con la familia de la mujer (matrilocalidad) o con la del hombre (patrilocalidad). Se estudia con el ADN antiguo y los isótopos, que muestran quién nació lejos del lugar donde está enterrado.
- **Mejora (del tercio y el quinto):** parte de la herencia que el derecho castellano permitía dar de más a un hijo o hija; en la Galicia moderna servía para que uno heredara la casa casi entera. Se generaliza en los ss. XVII–XIX, así que no es una costumbre antigua.
- **Petrucio:** en la Galicia tradicional, el cabeza de la casa (el hombre de la generación mayor), que la dirige mientras vive.
- **Viriae:** brazaletes de los guerreros del norte peninsular; según Plinio, la palabra sería celtibérica (sin cotejar).
- **Zoonosis:** enfermedad que pasa de los animales a las personas (por ejemplo, la brucelosis, por la leche o el contacto con el ganado).
- **Regla de Chayanov:** observación del economista ruso A. Chayanov sobre las familias campesinas: cuantas más bocas hay por cada persona que trabaja, más trabaja cada una. El juego la usa para decidir cuánto trabaja cada casa.
- **Homónimos:** personas con el mismo nombre. En el juego se distinguen con el nombre del padre («Camalus, el de Reburrus»), como en las inscripciones del Noroeste.
- **Aulós:** instrumento de viento griego de lengüeta, que las traducciones suelen llamar «flauta». Es la palabra que usa Estrabón para la música de los banquetes de los pueblos del norte; qué instrumento tocaban en realidad no se sabe.
- **Caetra:** escudo pequeño y redondo de los guerreros del Noroeste y de Lusitania. Lo llevan las estatuas de guerreros galaicos y, según el poeta Silio Itálico, se hacía sonar al bailar.
- **Códice:** parte del juego que se puede consultar y que explica, con fuentes, qué se sabe, qué se discute, qué se ha reconstruido y qué licencias se toma el juego (`docs/codice/`).
- **DCECH:** el *Diccionario crítico etimológico castellano e hispánico* de Corominas y Pascual, la obra de referencia sobre el origen de las palabras castellanas. De ahí salen las etimologías de la guía de habla.
- **Lusitano (lengua):** lengua indígena del oeste de la península, conocida por unas pocas inscripciones con letras latinas (Cabeço das Fráguas, Lamas de Moledo, Arroyo de la Luz). Se discute si es celta y cuánto se parecía a la de los galaicos.

- **Unidad de consumo:** lo que come una persona comparado con un hombre adulto (1); un niño pequeño cuenta 0,5 y una mujer embarazada o que da el pecho suma 0,15. Sirve para repartir la comida de una casa.
- **Semanas de reserva:** comida de una casa (sin la simiente) dividida por lo que come en una semana a ración plena. Es como el juego enseña la comida: en horquillas («para unas 6–8 semanas»), nunca en kilos.
- **Hambre larga:** 42 días o más comiendo por debajo del 80 % de lo necesario; multiplica el riesgo de morir de los menores de 5 años y de los mayores de 60.
- **Xabre:** en gallego, el granito descompuesto en arena gruesa y arcillosa que cubre muchos cerros de Galicia. Mezclado con agua y paja o hierba da el barro con que se manteaban las paredes de las cabañas de postes (`data/construccion.json`, material `barro`).

## Etiquetas de certeza (biblia histórica y datos)

- **[CONSENSO]:** hay acuerdo académico.
- **[DEBATIDO]:** hay posturas enfrentadas; se explican cuáles y quién las defiende.
- **[RECONSTRUCCIÓN]:** hueco rellenado con analogías justificadas; no es un hecho comprobado.
- **[SIN VERIFICAR]:** dato que el estudio no ha podido comprobar en una fuente; no se usa en el juego hasta verificarlo.
